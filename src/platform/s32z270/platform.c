/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */
#include <platform.h>
#include <plat/plat_regs.h>
#include <cpu.h>
#include <drivers/linflexd_uart.h>
#include <arch/sysregs.h>
#include <clock_control_nxp_s32.h>
#include <arch/fences.h>

/* HACTLR: Enable EL1 access to IMP DEF registers */
#define HACTLR_PERIPHPREGIONR        (1 << 8)
#define HACTLR_QOSR                  (1 << 9)
#define HACTLR_ERR                   (1 << 13)

#define MC_CGM_0_BASE               (0x40030000UL)
#define MC_CGM_0_MUX_4_CSC_SAFE     (1UL << 3UL)
#define MC_CGM_0_MUX_4_CSS_SWIP     (1UL << 16UL)
#define MC_CGM_0_MUX_4_DC_0_DE      (1UL << 31UL)


/* IMP_PERIPHREGIONR (LLPP) */
#define PERIPHREGIONR_EL1_EL0_ENABLE (1 << 0)
#define PERIPHREGIONR_EL2_ENABLE     (1 << 1)

/* FLASHIFREGIONR */
#define FLASHIFREGIONR_ENABLE        (1 << 0)

/* ACTLR_EL2, Auxiliary Control Register */
#define ACTLR_PERIPHPREGIONR          (1UL << 8)

/* IMP_PERIPHPREGIONR, Peripheral Port Region Register */
#define IMP_PERIPHPREGIONR_ENABLEEL10 (1UL << 0)
#define IMP_PERIPHPREGIONR_ENABLEEL2  (1UL << 1)

static void cortex_r52_enable_hactlr(void)
{
    unsigned long val = sysreg_hactlr_read();
    val |= (HACTLR_PERIPHPREGIONR | HACTLR_QOSR | HACTLR_ERR);
    sysreg_hactlr_write(val);
}

static void cortex_r52_enable_llpp(void)
{
    unsigned long val = sysreg_imp_periphregionr_read();
    val |= (PERIPHREGIONR_EL2_ENABLE | PERIPHREGIONR_EL1_EL0_ENABLE);
    sysreg_imp_periphregionr_write(val);
}

static void plat_core_r52_imp_def(void)
{
    uint64_t actlr = sysreg_actlr_el2_read();
    actlr |= ACTLR_PERIPHPREGIONR;
    sysreg_actlr_el2_write(actlr);

    uint32_t reg = sysreg_imp_periphregionr_read();
    reg |= IMP_PERIPHPREGIONR_ENABLEEL10 | IMP_PERIPHPREGIONR_ENABLEEL2;
    sysreg_imp_periphregionr_write(reg);

    ISB();
}


volatile struct mc_me_hw* mc_me = (struct mc_me_hw*)MC_ME_BASE;
volatile struct mc_rgm_hw* mc_rgm = (struct mc_rgm_hw*)MC_RGM_BASE;
volatile struct siul2_hw* siul2_5 = (struct siul2_hw*)SIUL2_5_BASE;
volatile struct mc_cgm_hw* mc_cgm_5 = (struct mc_cgm_hw*)MC_CGM_5_BASE;

extern void bsp_entrypoint(void);

void plat_cpu_init(cpuid_t cpuid, paddr_t load_addr)
{
    uint32_t reg_val;

    // Set start addr
    mc_me->PRTN1_COREX[cpuid].ADDR = load_addr;

    // Reset the core
    mc_rgm->PRST1_0 &= MC_RGM_PRST1_0_VAL(cpuid);

    if (!(mc_me->PRTN1_COREX[cpuid].STAT & MC_ME_PRTN1_COREX_STAT_CCS)) {
        // Enable the core clock
        mc_me->PRTN1_COREX[cpuid].PCONF |= MC_ME_PRTN1_COREX_PCONF_CCE;

        // Trigger the hardware process to enable the core clock
        mc_me->PRTN1_COREX[cpuid].PUPD |= MC_ME_PRTN1_COREX_PUPD_CCUPD;

        // Write the key to enable the core
        mc_me->CTL_KEY = MC_ME_CTL_KEY_KEY0;

        // Wait for the key to be written. Reads return bit inverted value corresponding to last
        // write.
        do {
            reg_val = mc_me->CTL_KEY;
        } while (reg_val != MC_ME_CTL_KEY_KEY1);

        // Invert key to initiate process
        mc_me->CTL_KEY = MC_ME_CTL_KEY_KEY1;

        // Poll the core status until it is ready
        while (!(mc_me->PRTN1_COREX[cpuid].STAT & MC_ME_PRTN1_COREX_STAT_CCS))
            ;
    }

    // Poll reset lift
    while (mc_rgm->PSTAT1_0 != (mc_rgm->PSTAT1_0 & MC_RGM_PRST1_0_VAL(cpuid)))
        ;
}

static void plat_iomux(void)
{
    /* Configure IOMUX settings for console (UART TX Pin) */
    /* Map SIUL2_5 region */
    mem_alloc_map_dev(&cpu()->as, SEC_HYP_GLOBAL, (uint32_t)INVALID_VA, (uint32_t)SIUL2_5_BASE,
        NUM_PAGES(sizeof(struct siul2_hw)));

    /* Configure SIUL2 settings for console (UART TX Pin) */
    siul2_5->MSCR[UART_TX_PIN] = SIUL2_MSCR_TX;
    /* Configure SIUL2 settings for console (UART RX Pin) */
    siul2_5->MSCR[UART_RX_PIN] = SIUL2_MSCR_RX;
    siul2_5->IMCR[SIUL2_IMCR_UART9_RX_OFF] = SIUL2_IMCR_RX;

    /* Unmap SIUL2_5 region */
    mem_unmap(&cpu()->as, SIUL2_5_BASE, NUM_PAGES(sizeof(struct siul2_hw)), false);
}

static void plat_clock(void)
{
    /* Configure clock settings for console */
    /* Map MC_CGM_5 region */
    mem_alloc_map_dev(&cpu()->as, SEC_HYP_GLOBAL, (uint32_t)INVALID_VA, (uint32_t)MC_CGM_5_BASE,
        NUM_PAGES(sizeof(struct mc_cgm_hw)));

    /* Configure clock source for console (FIRC_CLK)*/
    mc_cgm_5->MUX_2_CSC = MC_CGM_5_MUX_2_CSC_SAFE;

    while ((mc_cgm_5->MUX_2_CSC & MC_CGM_5_MUX_2_CSS_SWIP) != 0)
        ;

    /* Enable divider */
    mc_cgm_5->MUX_2_DC_0 = MC_CGM_5_MUX_2_DC_0_DE;

    /* Unmap MC_CGM_5 region */
    mem_unmap(&cpu()->as, MC_CGM_5_BASE, NUM_PAGES(sizeof(struct mc_cgm_hw)), false);
}

void platform_default_init(void)
{
    cortex_r52_enable_hactlr();
    cortex_r52_enable_llpp();
    plat_core_r52_imp_def();
    ISB();
    
    if (cpu_is_master()) {
        // unsigned long *timer_div = (unsigned long*)0x76120010;  // configures generic timer at 40MHz
        // *timer_div = 0;
        plat_iomux();

        plat_clock();
	__asm__ volatile("mrc p15, 0, r0, c15, c0, 0\n");
	__asm__ volatile("orr r0, #1\n");
	__asm__ volatile("mcr p15, 0, r0, c15, c0, 0\n");
	ISB();
    DSB();
        mem_alloc_map_dev(&cpu()->as, SEC_HYP_GLOBAL, INVALID_VA, 0x40000000,
            NUM_PAGES(0x77000000 - 0x40000000));
        bsp_entrypoint();
        mem_unmap(&cpu()->as, 0x40000000, NUM_PAGES(0x77000000 - 0x40000000), false);
    }
}