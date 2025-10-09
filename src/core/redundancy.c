/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */

#include <redundancy.h>
#include <fault_inj.h>

#define GET_RESULT(val) ((val & (1 << cpu()->id))>>cpu()->id)
#define IS_CPU_SHEPPERD(val) (val == cpu()->id)
#define IS_REG_A_PTR(val) 

#define SHARED_CPU_STATE_POOL_SIZE_DEFAULT (1024)
#ifndef SHARED_CPU_STATE_POOL_SIZE
#define SHARED_CPU_STATE_POOL_SIZE SHARED_CPU_STATE_POOL_SIZE_DEFAULT
#endif
OBJPOOL_ALLOC(shared_cpu_state_pool, struct checkpoint, SHARED_CPU_STATE_POOL_SIZE);

#define SHARED_DEVICE_POOL_SIZE_DEFAULT (128)
#ifndef SHARED_DEVICE_POOL_SIZE
#define SHARED_DEVICE_POOL_SIZE SHARED_DEVICE_POOL_SIZE_DEFAULT
#endif
OBJPOOL_ALLOC(share_device, struct emul_mem, SHARED_DEVICE_POOL_SIZE);

#define CPU_FAULT   0x1
#define MEM_FAULT   0x2

extern struct fault_report redundancy_report;
extern struct shared_voting election;

unsigned long active_voters;
spinlock_t active_voters_lock = SPINLOCK_INITVAL;
unsigned long total_voters_bm;      // Total voter bitmap
long shepperd_cpu;

unsigned long redundancy_entry;     // Bitmap of cores on the redundancy routine
spinlock_t redundancy_entry_lock = SPINLOCK_INITVAL;

#define DEVICE_READ_BUFFER_SIZE     (20)
unsigned long device_master;
unsigned long device_entry;     // Bitmap of cores on the device handler
spinlock_t device_entry_lock = SPINLOCK_INITVAL;
struct device_driver{
    unsigned long address;                      // Address of the device
    unsigned long device_access;                // Number of accesses of the system to the device
    unsigned long core_access[PLAT_CPU_NUM];    // Individual core access to device
    unsigned long read_buffer[DEVICE_READ_BUFFER_SIZE]; //
    size_t read_index;
    unsigned long write_buffer[PLAT_CPU_NUM];
} uart;

struct memory_checkpoint{
    // unsigned long checkpoint_mem[(0x270FF)/sizeof(unsigned long)];//0x270F4];//4 * 1024 / sizeof(unsigned long)];       qsort_small
    // unsigned long checkpoint_mem[(0x927C6/*0x124F84*/)/sizeof(unsigned long)];  //qsort_large  0x124F84
    unsigned long checkpoint_mem[(0x1C48/*0x124F84*/)/sizeof(unsigned long)];
    spinlock_t mem_lock;
    unsigned long recovering_guests;
    paddr_t mem_base;
    bool already_updated;
} safe_mem;

struct voting_watchdog{
    unsigned long long present_counter;
    unsigned long long next_counter;
} watchdog;


struct roll_forward_data{
    unsigned long rec_elr_hyp;
    unsigned long rec_spsr_hyp;
    unsigned long core_reg[sizeof(cpu()->vcpu->regs.x)/sizeof(cpu()->vcpu->regs.x[0])];
    unsigned long reg_has_addr;
    unsigned long core_stack[STACK_CHECKPOINT_SIZE];
    paddr_t mem_base_addr;
    unsigned long stack_size;
    unsigned long stack_has_addr;
};

long find_majority(unsigned long *dev_values, unsigned long size)
{
    long maj_val = dev_values[0], count = 1;
    // Find the potential candidate for the majority
    for (size_t i = 1; i < size; i++) {
        count += (dev_values[i] == maj_val) ? 1 : -1;
    }
    // Verify if the candidate is the majority
    count = 0;
    for (size_t i = 0; i < size; i++) {
        if (dev_values[i] == maj_val) {
            count++;
        }
    }
    if (count <= size / 2) {
        maj_val = -1; // No majority value
    }

    return maj_val;
}

bool generic_device_driver(struct vcpu *vcpu, struct emul_access *access)
{
    if(access->write){  // Write
// redundancy_routine(NULL, true);
        if(cpu()->id == device_master){     
            spin_lock(&device_entry_lock);
            device_entry |= (1 << cpu()->id);
            spin_unlock(&device_entry_lock);

            uart.write_buffer[cpu()->id] = cpu()->vcpu->regs.x[access->reg];

            while(device_entry != active_voters);
            long majority_value = find_majority(uart.write_buffer, PLAT_CPU_NUM);
            vaddr_t *write = (vaddr_t*) access->addr;
            *write = majority_value;
            
            uart.core_access[cpu()->id]++;
            uart.device_access++;

        } else {
            uart.write_buffer[cpu()->id] = cpu()->vcpu->regs.x[access->reg];
            uart.core_access[cpu()->id]++;

            spin_lock(&device_entry_lock);
            device_entry |= (1 << cpu()->id);
            spin_unlock(&device_entry_lock);

                // check if device_master has updated the device
            while(uart.core_access[cpu()->id] > uart.device_access)
            {
                // Check if the core handling the device is offline
                if ((active_voters & (1<<device_master)) == 0)
                {
                    if((device_master+1) == cpu()->id)
                    {
                        spin_lock(&device_entry_lock);
                        device_master = cpu()->id;
                        spin_unlock(&device_entry_lock);
                    }
                }   
            }
        }
    } else {            // Read
        if(cpu()->id == device_master)
        {
            spin_lock(&device_entry_lock);
            device_entry |= (1 << cpu()->id);
            spin_unlock(&device_entry_lock);

            while(device_entry != active_voters);
            uart.read_index = (uart.read_index+1) % DEVICE_READ_BUFFER_SIZE;
            // vaddr_t* read_device = (vaddr_t*) access->addr;
            // uart.read_buffer[uart.read_index] = *read_device;
            uart.read_buffer[uart.read_index] = *(vaddr_t*)access->addr;
            cpu()->vcpu->regs.x[access->reg] = uart.read_buffer[uart.read_index];
            uart.device_access++;
            uart.core_access[cpu()->id]++;
        } else{
            spin_lock(&device_entry_lock);
            device_entry |= (1 << cpu()->id);
            spin_unlock(&device_entry_lock);

            uart.core_access[cpu()->id]++;
            while(uart.core_access[cpu()->id] > uart.device_access);
            cpu()->vcpu->regs.x[access->reg] = uart.read_buffer[uart.read_index];
        }

    }
    cpu_sync_barrier(&cpu_glb_sync);
    device_entry = 0;
PMU_COUNTER_WRITE(SCHED_PMU_COUNTER, SCHED_RESET_CNT_VALUE);
    return true;
}

void redundancy_set_device(struct vm* vm, struct vm_dev_region* dev)
{
    struct emul_mem* device = objpool_alloc(&share_device);
    device->va_base = dev->pa;
    device->size = dev->size;
    device->handler = generic_device_driver;

    vm_emul_add_mem(vm, device);
}

static void data_hashing(struct vcpu* vcpu, size_t count, unsigned long* hash, bool is_register){

/*******************************************/
/****************** DEBUG ******************/
/*******************************************/
static size_t counter = 0, non_master_cnt = 0;
if(cpu_is_master()) {counter++;}
    else {non_master_cnt++;}
/*******************************************/
/*******************************************/
/*******************************************/

/*
    unsigned long sum1 = 0;
    unsigned long sum2 = 0;
    unsigned long size = ((long)-1);
    size = size >> (sizeof(long)*4);

    for(size_t index = 0; index < count; index++)
    {
        unsigned long adjusted_value = vcpu->regs.x[index];
        if(adjusted_value != 0){
            sum1 = (sum1 + adjusted_value) % (unsigned long) size;
            sum2 = (sum2 + sum1) % (unsigned long) size;
        }
    }
    sum2 = (sum2 << sizeof(cpu()->vcpu->regs.x)/sizeof(long));
    *hash = (sum2 | sum1); 
*/

    /*unsigned long mod = 0;
    unsigned long sum = 0;
    for(size_t index = 0; index < (count-1); index++)
    {
        mod = (vcpu->regs.x[index+1] + vcpu->regs.x[index]);
        sum = sum + mod;
    }
    *hash = sum;*/

    /**/

    static unsigned long addr_off = 0;//~(config.vmlist[vcpu->vm->id].entry);
    if (addr_off == 0){
        for(size_t i = 0; i < config.vmlist_size; i++){
            addr_off |= config.vmlist[i].entry;
        }
        addr_off = ~addr_off;
    }
    unsigned long base_mem = vcpu->vm->config->platform.regions[0].base;
    unsigned long size_mem = vcpu->vm->config->platform.regions[0].size;
    unsigned long regs = 0;

    if(is_register){
        unsigned long *actual_vcpu = (unsigned long*)&cpu()->vcpu->regs;
        unsigned long *check_vcpu  = (unsigned long*)&cpu()->vcpu->check.regs;
        unsigned long check_value = 0;
        unsigned long actual_value = 0;
        size_t core_regs = (sizeof(vcpu->regs.x)/sizeof(vcpu->regs.x[0]))-1;    // LR is checked later with the LR_SVC
        // size_t banked_regs = 2; // ELR_HYP and SPSR_HYP (Guest's PC and CPSR, respectively)
        
        for (size_t i = 0; i < (core_regs /*+ banked_regs*/); i++){
            check_value = (unsigned long)*check_vcpu;
            actual_value = (unsigned long)*actual_vcpu;
            
            if(in_range(check_value, base_mem, size_mem)){
                check_value = (check_value & addr_off);
            }

            // The value in the register is likely to be a pointer
            if(in_range(actual_value, base_mem, size_mem)){
                regs += (actual_value & addr_off) - check_value;
            } else {
                regs += (actual_value) - check_value;
            }
            actual_vcpu++; check_vcpu++;

        }
            // Check LR
//        check_vcpu = (unsigned long*)&vcpu->check.regs.x[((sizeof(cpu()->vcpu->regs.x)/sizeof(long))-1)];
//        check_value = (*check_vcpu & addr_off);
//        unsigned int lr_svc;
//        __asm__ volatile ("mrs %0, LR_svc \n":"=r" (lr_svc));
//        regs += (lr_svc & addr_off) - check_value;

    } else {
      unsigned long *data = (unsigned long*) vcpu->vm->config->platform.safe_mem_addr;
     /******************************** CRC32 ********************************
       uint32_t crc = 0xFFFFFFFF;
       unsigned long check_value = 0;

       for (size_t i = 0; i < count; i++) {
       check_value = (unsigned long)*data;
            // if(in_range(check_value, base_mem, size_mem)){
            //     check_value = (check_value & addr_off);
            // }

            crc ^= check_value;
            for (int j = 0; j < 8; j++) {
                if (crc & 1)
                    crc = (crc >> 1) ^ 0xEDB88320;  // Standard polynomial      Other options: 0x1EDC6F41; 0x04C11DB7;
                else
                    crc >>= 1;
            }
            data++;
        }
        regs = ~crc;
    *************************************************************************/
    /****************************** Flecther-32 ******************************/
        unsigned long sum1 = 0;
        unsigned long sum2 = 0;
        unsigned long size = ((unsigned long)-1);
        size = size >> (sizeof(long)*4);

        for(size_t index = 0; index < count; index++)
        {
            unsigned long adjusted_value = *data;
            data++;
            if(adjusted_value != 0){
                sum1 = (sum1 + adjusted_value) % (unsigned long) size;
                sum2 = (sum2 + sum1) % (unsigned long) size;
            }
        }
        sum2 = (sum2 << sizeof(data)/sizeof(long));
        regs = (sum2 | sum1);
    /**********************************************************************/
    /****************************** Adler-32 *****************************
        #define MOD_ADLER 65521
        uint32_t a = 1, b = 0;
    
        for (size_t i = 0; i < count; i++) {
            a = (a + data[i]) % MOD_ADLER;
            b = (b + a) % MOD_ADLER;
        }

        regs = ((b << 16) | a);
    **********************************************************************/
    /****************************** FLETCHER-16 *****************************
        uint16_t sum1 = 0;
        uint16_t sum2 = 0;

        for (size_t i = 0; i < count; i++) {
            // Split each 'unsigned long' into bytes and process each byte
            for (size_t j = 0; j < sizeof(unsigned long); j++) {
                uint8_t byte = (data[i] >> (j * 8)) & 0xFF;  // Extract byte
                sum1 = (sum1 + byte) % 255;
                sum2 = (sum2 + sum1) % 255;
            }
        }

        regs = (sum2 << 8) | sum1;
    **********************************************************************/
    }

    *hash = regs;
}

void redundancy_voter_init()
{
    if(cpu_is_master()){
        device_master = cpu()->id;
        active_voters = 0;
        redundancy_entry = 0;
// console_printk("Sizeof(struct roll_forward_data): %d\n", sizeof(struct roll_forward_data));
// console_printk("\nCPU 0 if_list 0x%x\n", cpu_if(0));
// console_printk("CPU 0 if_list->event_list 0x%x\n", &cpu_if(0)->event_list);
// console_printk("\nCPU 1 if_list 0x%x\n", cpu_if(1));
// console_printk("CPU 1 if_list->event_list 0x%x\n", &cpu_if(1)->event_list);
// console_printk("\nCPU 2 if_list 0x%x\n", cpu_if(2));
// console_printk("CPU 2 if_list->event_list 0x%x\n\n", &cpu_if(2)->event_list);
    } 
    safe_mem.mem_lock = SPINLOCK_INITVAL;
    safe_mem.recovering_guests = 0;
    shepperd_cpu = -1;
    /*** FI Logging ***/
    redundancy_report.system_resets = 0;
    /******************/
    bitmap_set_consecutive(&active_voters, 0, PLAT_CPU_NUM);
    bitmap_set_consecutive(&total_voters_bm, 0, PLAT_CPU_NUM);
}

static void redundancy_create_delta(struct roll_forward_data *delta, struct vcpu* vcpu)
{
    unsigned long base_mem = cpu()->vcpu->vm->config->platform.regions[0].base;
    unsigned long size_mem = cpu()->vcpu->vm->config->platform.regions[0].size;

 /*   unsigned long *actual_vcpu = (unsigned long*)&cpu()->vcpu->regs;
    unsigned long *check_vcpu  = (unsigned long*)&cpu()->vcpu->check.regs;
    unsigned long *calc_delta  = (unsigned long*)&delta->regs;

    for (size_t i = 0; i < (sizeof(struct vcpu_arch)/sizeof(unsigned long)); i++){
        *calc_delta = *actual_vcpu - *check_vcpu;
        calc_delta++; actual_vcpu++; check_vcpu++;
    }

    unsigned long *actual_vcpu = (unsigned long*)&cpu()->vcpu->arch;
    unsigned long *check_vcpu  = (unsigned long*)&cpu()->vcpu->check.arch;
    unsigned long *calc_delta  = (unsigned long*)&delta->arch;*/

    unsigned long *actual_vcpu = (unsigned long*)&cpu()->vcpu->regs.x;
    unsigned long addr_off = cpu()->vcpu->vm->config->entry;
    unsigned long reg_is_ptr = 0;
   
    delta->rec_elr_hyp = (vcpu->regs.elr_hyp - addr_off);
    delta->rec_spsr_hyp = vcpu->regs.spsr_hyp;
    for (size_t i = 0; i < (sizeof(vcpu->regs.x)/sizeof(vcpu->regs.x[0])); i++){
        if(in_range(*actual_vcpu, base_mem, size_mem)){
            delta->core_reg[i] = ((*actual_vcpu) - addr_off);
            reg_is_ptr |= (1<<i);    
        } else{
            delta->core_reg[i]  = *actual_vcpu;
        }
        actual_vcpu++;
    }
        // Delta for LR
    unsigned int delta_lr_svc;
    __asm__ volatile ("mrs %0, LR_svc \n":"=r" (delta_lr_svc));
    delta->core_reg[((sizeof(vcpu->regs.x)/sizeof(long))-1)] = (delta_lr_svc - addr_off);

    delta->reg_has_addr = reg_is_ptr;

        /* STACK - R13 */
        /* Mudar para copiar desde a stack_base 
            Core 0:	SP 0x3240D1E0 		324111E0	Size 0x4000
            Core 1:	SP 0x3230D1E0		323111E0	Size 0x4000
            Core 2:	SP 0x3250D1E0		325111E0	Size 0x4000
        */
    
// void* memcpy(void* dst, const void* src, size_t count)
    delta->stack_size = (vcpu->vm->config->platform.stack_base - vcpu->regs.x[SP_OFFSET_REG]);
    delta->core_reg[SP_OFFSET_REG] = vcpu->vm->config->platform.stack_base - vcpu->regs.x[SP_OFFSET_REG];   
    memcpy((void *)&delta->core_stack, (void *)vcpu->regs.x[SP_OFFSET_REG], delta->stack_size);
    /******************** OLD VERSION ***********************************
    reg_is_ptr = 0;
    unsigned long *vcpu_stack = (unsigned long*)vcpu->regs.x[SP_OFFSET_REG];
    for (size_t i = 0; i < STACK_CHECKPOINT_SIZE; i++){
        if(in_range(*vcpu_stack, base_mem, size_mem)){
            delta->core_stack[i] = ((*vcpu_stack) - addr_off);
            reg_is_ptr |= (1<<i);    
        } else{
            delta->core_stack[i]  = *vcpu_stack;
        }
        vcpu_stack++;
    } 
    delta->stack_has_addr = reg_is_ptr;
    *******************************************************************/
    delta->mem_base_addr = cpu()->vcpu->vm->config->entry;
}

static void redundancy_reset_checkpoint(struct vcpu* vcpu)
{
    memcpy(&vcpu->check.regs, &vcpu->regs, sizeof(struct arch_regs));
    memcpy(&vcpu->check.arch, &vcpu->arch, sizeof(struct vcpu_arch));
    vcpu->check.rollback = false;
}

static void redundancy_reset(struct vcpu* vcpu)
{
    if(cpu_is_master()){
        redundancy_report.system_resets++;
        device_master = cpu()->id;
    }
    vcpu_arch_init(vcpu, vcpu->vm);
    vcpu_arch_reset(vcpu, config.vmlist[vcpu->vm->id].entry);
        //In case of reset, core master creates the memory checkpoint
    redundancy_reset_checkpoint(vcpu);

    if(cpu_is_master()){
        memset(&safe_mem.checkpoint_mem, 0, 
                        vcpu->vm->config->platform.safe_mem_size);
    }
    memset((void*)vcpu->vm->config->platform.safe_mem_addr, 0, 
                        vcpu->vm->config->platform.safe_mem_size);
    spin_lock(&active_voters_lock);
    active_voters = active_voters | (1 << cpu()->id);
    spin_unlock(&active_voters_lock);
}

void redundancy_init_checkpoint(struct vcpu* vcpu, unsigned long shepperd_cpu)
{
    memcpy(&vcpu->check.regs, &vcpu->regs, sizeof(struct arch_regs));
    vcpu->check.regs.elr_hyp = vcpu->vm->config->entry;
    memcpy(&vcpu->check.arch, &vcpu->arch, sizeof(struct vcpu_arch));
    memset(&vcpu->check.stack, 0, (STACK_CHECKPOINT_SIZE*sizeof(unsigned long)));
    if (cpu()->id == shepperd_cpu){
        // while(safe_mem.recovering_guests!=0);
        // spin_lock(&safe_mem.mem_lock);
        memset(safe_mem.checkpoint_mem, 0, vcpu->vm->config->platform.safe_mem_size);
        safe_mem.mem_base = vcpu->vm->config->entry;
        // spin_unlock(&safe_mem.mem_lock);
        safe_mem.already_updated = false;
    }
    vcpu->check.rollback = false;
}

static void redundancy_checkpoint(struct vcpu* vcpu, unsigned long shepperd_cpu)
{
    memcpy(&vcpu->check.regs, &vcpu->regs, sizeof(struct arch_regs));
    size_t lr_index = ((sizeof(cpu()->vcpu->regs.x)/sizeof(long))-1);
    __asm__ volatile ("mrs %0, LR_svc \n":"=r" (vcpu->check.regs.x[lr_index]));
    vcpu->check.regs.elr_hyp = cpu()->vcpu->regs.elr_hyp;
    memcpy(&vcpu->check.arch, &vcpu->arch, sizeof(struct vcpu_arch));

    // memcpy(&vcpu->check.stack, (void *)vcpu->regs.x[SP_OFFSET_REG], 
    //             (STACK_CHECKPOINT_SIZE*sizeof(unsigned long)));
    memcpy((void *)vcpu->check.stack,//vcpu->check.regs.x[SP_OFFSET_REG],
            (void *)vcpu->vm->config->platform.stack_base, 
    (((vcpu->vm->config->platform.stack_base - vcpu->regs.x[SP_OFFSET_REG])/sizeof(unsigned long))));

    if (cpu()->id == shepperd_cpu){
        if(!safe_mem.already_updated){
            // while(safe_mem.recovering_guests!=0);
            // spin_lock(&safe_mem.mem_lock);
            memcpy((void*)safe_mem.checkpoint_mem, (void*)vcpu->vm->config->platform.safe_mem_addr, 
                    vcpu->vm->config->platform.safe_mem_size);
            safe_mem.mem_base = vcpu->vm->config->entry;
            // spin_unlock(&safe_mem.mem_lock);
        }
        safe_mem.already_updated = false;
    }
    vcpu->check.rollback = false;
}

static void redundancy_rollback(struct vcpu* vcpu)
{
    spin_lock(&active_voters_lock);
    active_voters = active_voters & ~(1 << cpu()->id);
    spin_unlock(&active_voters_lock);

    if(vcpu->check.rollback == true){
        redundancy_reset(vcpu);
        return;
    }

    /*
        Update fault report
    */
    redundancy_report.rollback_triggered[cpu()->id]++;

/**** STACK RECOVERY ****/
    // memcpy((void *)vcpu->regs.x[SP_OFFSET_REG], &vcpu->check.stack, 
    //         (STACK_CHECKPOINT_SIZE*sizeof(unsigned long)));

    memcpy((void *)vcpu->vm->config->platform.stack_base,//vcpu->check.regs.x[SP_OFFSET_REG],        BASE + OFFSET
            (void *)vcpu->check.stack, 
    ((vcpu->vm->config->platform.stack_base - vcpu->regs.x[SP_OFFSET_REG])/sizeof(unsigned long)));
            // vcpu->vm->config->platform.stack_base
            // vcpu->vm->config->platform.stack_size
/*************************/

    memcpy(&vcpu->regs, &vcpu->check.regs, sizeof(struct arch_regs));
    memcpy(&vcpu->arch, &vcpu->check.arch, sizeof(struct vcpu_arch));
        // Rollback LR
    size_t lr_index = ((sizeof(vcpu->regs.x)/sizeof(long))-1);
    __asm__ volatile ("msr LR_svc, %0 \n":: "r" (vcpu->check.regs.x[lr_index]));

/**** MEMORY RECOVERY ****/
    unsigned long *mem_ptr = (unsigned long*) vcpu->vm->config->platform.safe_mem_addr;

    if(safe_mem.already_updated == true){
    for (size_t i=0; i < (vcpu->vm->config->platform.safe_mem_size/sizeof(unsigned long)+1); i++){
        //if(in_range(safe_mem.checkpoint_mem[i], safe_mem.mem_base, vcpu->vm->config->platform.regions[0].size)){
        //    *mem_ptr = (safe_mem.checkpoint_mem[i] - safe_mem.mem_base + vcpu->vm->config->entry);
        //} else {
            *mem_ptr = safe_mem.checkpoint_mem[i];
        //}
        mem_ptr++;
    }

    }
    // memcpy((void *)vcpu->vm->config->platform.safe_mem_addr, &safe_mem.checkpoint_mem,
    //         vcpu->vm->config->platform.safe_mem_size);
/*************************/

    vcpu->check.rollback = true;

    spin_lock(&active_voters_lock);
    active_voters = active_voters | (1 << cpu()->id);
    spin_unlock(&active_voters_lock);
}

static void redundancy_rollforward(struct vcpu* vcpu, struct cpu_msg* msg)
{
    if(msg == NULL)
    {
        while(!interrupts_check(IPI_CPU_MSG)){
        // while(!cpu_get_msg(new_msg)){
            // if (!cpu()->handling_msgs) {
            //     cpu_get_msg(new_msg);
            //     cpu_msg_handler();
            // }

            if(election.result == ROLLBACK){
                redundancy_rollback(vcpu);
                return;
            }
        }
        struct cpu_msg msg_temp = {0};
        while (!cpu_get_msg(&msg_temp));
        msg = &msg_temp;
        objpool_free(&shared_cpu_state_pool, (struct roll_forward_data*)(uintptr_t)msg_temp.data);
        interrupts_clear(IPI_CPU_MSG);
    }

    /*** FI Logging ***/
    redundancy_report.rollforward_triggered[cpu()->id]++;
    if(msg->event == CPU_FAULT) redundancy_report.cpu_faults[cpu()->id]++;
    else if(msg->event == MEM_FAULT) redundancy_report.mem_faults[cpu()->id]++;
    else if(msg->event == (CPU_FAULT | MEM_FAULT)) redundancy_report.cpu_mem_fault[cpu()->id]++;
    /******************/

    // If the vCPU is faulty
    if(msg->event & CPU_FAULT){
        unsigned long addr_off = vcpu->vm->config->entry;
        struct roll_forward_data *src;
        src = (struct roll_forward_data*)(unsigned long)msg->data;
        vcpu->regs.elr_hyp = (src->rec_elr_hyp + addr_off); // PC
        vcpu->regs.spsr_hyp = src->rec_spsr_hyp;            // CSPSR

            /* RECOVER CORE REGISTERS */
        unsigned long *recovering_vcpu = (unsigned long*)&vcpu->regs.x;
        for (size_t i = 0; i < (sizeof(vcpu->regs.x)/sizeof(vcpu->regs.x[0])); i++){
            if(src->reg_has_addr & (1<<i)){
                *recovering_vcpu = (src->core_reg[i] + addr_off);
            } else{
                *recovering_vcpu = src->core_reg[i];
            }
            recovering_vcpu++;
        }

        // Recover SP
        vcpu->regs.x[SP_OFFSET_REG] = vcpu->vm->config->platform.stack_base - src->core_reg[SP_OFFSET_REG];

        size_t lr_index = ((sizeof(cpu()->vcpu->regs.x)/sizeof(long))-1);
        unsigned long recovered_lr = src->core_reg[lr_index]/*vcpu->regs.x[lr_index]*/ + vcpu->vm->config->entry;
        __asm__ volatile ("msr LR_svc, %0 \n":: "r" (recovered_lr));    // LR

            /* RECOVER STACK */
            
        unsigned long *stack_ptr = (unsigned long*)(vcpu->vm->config->platform.stack_base - 
                                        src->stack_size);
                                        //src->core_stack[SP_OFFSET_REG]);
        for (size_t i=0; i<(src->stack_size/sizeof(unsigned long)); i++){
            if(in_range(src->core_stack[i], src->mem_base_addr, vcpu->vm->config->platform.regions[0].size)){
                *stack_ptr = (src->core_stack[i] - src->mem_base_addr + vcpu->vm->config->entry);
            } else {
                *stack_ptr = src->core_stack[i];
            }
            stack_ptr++;
        }
        /* OLD VERSION
        unsigned long *recovering_stack = (unsigned long*)vcpu->regs.x[SP_OFFSET_REG];
        for (size_t i = 0; i < STACK_CHECKPOINT_SIZE; i++){
            if(src->stack_has_addr & (1<<i)){
                *recovering_stack = (src->core_stack[i] + addr_off);
            } else{
                *recovering_stack = src->core_stack[i];
            }
            recovering_stack++;
        }*/
    }

    // If the Memory is faulty
    if(msg->event & MEM_FAULT){
        // spin_lock(&safe_mem.mem_lock);
/**** MEMORY RECOVERY ****/
    unsigned long *mem_ptr = (unsigned long*) vcpu->vm->config->platform.safe_mem_addr;
    for (size_t i=0; i < (vcpu->vm->config->platform.safe_mem_size/sizeof(unsigned long)+2); i++){
//        if(in_range(safe_mem.checkpoint_mem[i], safe_mem.mem_base, vcpu->vm->config->platform.regions[0].size)){
//            *mem_ptr = (safe_mem.checkpoint_mem[i] - safe_mem.mem_base + vcpu->vm->config->entry);
//        } else {
            *mem_ptr = safe_mem.checkpoint_mem[i];
//        }
        mem_ptr++;
    }
/*************************/
        // memcpy((void *)vcpu->vm->config->platform.safe_mem_addr, &safe_mem.checkpoint_mem,
        //         vcpu->vm->config->platform.safe_mem_size);
        // safe_mem.mem_base = vcpu->vm->config->entry;       
        // spin_unlock(&safe_mem.mem_lock);
    }

    safe_mem.recovering_guests &= ~(1 << cpu()->id);
    // After restoring the vCPU with the correct data, create a checkpoint 
if(election.checkpoint_enable)     redundancy_checkpoint(vcpu, -1);
    spin_lock(&active_voters_lock);
    active_voters = active_voters | (1 << cpu()->id);
    spin_unlock(&active_voters_lock);
}

void redundancy_abort(struct vcpu* vcpu, struct cpu_msg* msg){
    spin_lock(&active_voters_lock);
    active_voters = active_voters & ~(1 << cpu()->id);
    spin_unlock(&active_voters_lock);

    redundancy_routine(msg, false);
}

void redundancy_msg_handler(uint32_t event, uint64_t data)
{
    // PMU_DISABLE;
    PMU_COUNTER_STOP(SCHED_PMU_COUNTER);
    struct roll_forward_data* cpu_data = (struct roll_forward_data*)(uintptr_t)data;
    interrupts_clear(IPI_CPU_MSG);
    redundancy_report.injected_faults[cpu()->id]++;
    struct cpu_msg msg = { 
        (unsigned long) NULL,
        (unsigned long) event,
        (uintptr_t) data };
    redundancy_abort(cpu()->vcpu, &msg);
    objpool_free(&shared_cpu_state_pool, cpu_data);
}
CPU_MSG_HANDLER(redundancy_msg_handler, ROLL_FORWARD);

static void vote_tallying(long cpu_voting_result, long mem_voting_result)
{
    unsigned long cpu_faulty_votes = 0, cpu_correct_votes = 0;
    unsigned long mem_faulty_votes = 0, mem_correct_votes = 0;
    size_t total_voters_num = PLAT_CPU_NUM;
    // long shepperd_cpu = -1;

    /* Any non-voter core is considered as wrong as it didn't reach the voting point in time */
    cpu_voting_result = (cpu_voting_result | ~(active_voters)) & total_voters_bm;
    mem_voting_result = (mem_voting_result | ~(active_voters)) & total_voters_bm;

    for (size_t i = 0; i < total_voters_num; i++){
        unsigned long cpu_vote = (cpu_voting_result & (1 << i));
        unsigned long mem_vote = (mem_voting_result & (1 << i));
            /* CPU register votes */
        if (cpu_vote){
            cpu_faulty_votes++;
        }else {
            cpu_correct_votes++;
        }
            /* Memory votes */
        if (mem_vote){
            mem_faulty_votes++;
        }else {
            mem_correct_votes++;
        }

        if(!(cpu_vote | mem_vote)){
            shepperd_cpu = i;
        }
    }
    // Check voting consensus. A roll-back must be triggered if monitors didn't reach an agreement
    if((cpu_faulty_votes >= cpu_correct_votes) || (mem_faulty_votes >= mem_correct_votes)){
        election.result = ROLLBACK;
            /* Check if  */
        spin_lock(&election.vote_act);
        if(shepperd_cpu == -1) {shepperd_cpu = cpu()->id;}
        spin_unlock(&election.vote_act);

        if(shepperd_cpu == cpu()->id){
            struct cpu_msg msg = { 
                (unsigned long) ROLL_FORWARD, 
                (unsigned long) (CPU_FAULT|MEM_FAULT),
                (uintptr_t) NULL };
            unsigned long faulty_temp = redundancy_entry, i=0;
            while (faulty_temp != total_voters_bm){
                if ((faulty_temp & (1<<i)) == 0){
                    cpu_send_msg(i, &msg);
                    faulty_temp |= (1<<i);
                }
                i++;
            }
        }
        redundancy_rollback(cpu()->vcpu);
    } else{
        switch(GET_RESULT((cpu_voting_result | mem_voting_result)))
        {
            case 0:
                if((cpu_faulty_votes | mem_faulty_votes) && IS_CPU_SHEPPERD(shepperd_cpu))
                {
                    election.result = ROLLFORWARD;
                    struct roll_forward_data delta = {0};
                    // There is a faulty CPU, so shepperd creates data to regenerate the CPU
                    if(cpu_voting_result){
                        redundancy_create_delta(&delta, cpu()->vcpu);
                    }

                    // There is a guest with a faulty memory, so shepperd creates data to regenerate the memory
                    if(mem_voting_result){
                        memcpy(&safe_mem.checkpoint_mem, 
                               (void*)cpu()->vcpu->vm->config->platform.safe_mem_addr,
                               cpu()->vcpu->vm->config->platform.safe_mem_size + sizeof(unsigned long));
                        // Indication of the number of cpus to recover their memory
                        safe_mem.recovering_guests = mem_voting_result;
                        safe_mem.mem_base = cpu()->vcpu->vm->config->entry;
                        safe_mem.already_updated = true;
                    }

                    unsigned long faults = cpu_voting_result | mem_voting_result;
                    while (faults){
                        size_t faulty_core = 
                            bitmap_find_nth((bitmap_t*) &faults, PLAT_CPU_NUM, 1, 0, true);

                        struct roll_forward_data* node = objpool_alloc(&shared_cpu_state_pool);
                        uint32_t fault_type = 0;
                        if (node == NULL) {
                            ERROR("Failed allocating CPU state node");
                        }
                        *node = delta;

                        if(cpu_voting_result & (1<<faulty_core)){
                            fault_type |= CPU_FAULT;
                        }

                        if(mem_voting_result & (1<<faulty_core)){
                            fault_type |= MEM_FAULT;
                        }

                        struct cpu_msg msg = { 
                            (unsigned long) ROLL_FORWARD, 
                            (unsigned long) fault_type,
                            (uintptr_t) node };
                        cpu_send_msg(faulty_core, &msg);

                        faults = faults & ~(1 << faulty_core);
                    }
                }
if(election.checkpoint_enable) redundancy_checkpoint(cpu()->vcpu, shepperd_cpu);
                break;

            case 1:
                election.result = ROLLFORWARD;
                spin_lock(&active_voters_lock);
                active_voters = active_voters & ~(1 << cpu()->id);
                spin_unlock(&active_voters_lock);
                redundancy_rollforward(cpu()->vcpu, NULL);
                break;
        }
    }
}

long redundancy_routine(struct cpu_msg* msg, bool elegible_voter)
{
    unsigned long res = HC_E_SUCCESS;
    unsigned long vcpu_hash = 0, mem_hash = 0;

    /*** FI Logging ***/
    redundancy_report.cpu_attendance[cpu()->id]++;
    redundancy_report.fault_is_active = false;
    /******************/

/****************************************************************************************************/
if (election.polls_closed){elegible_voter = false;}
    switch(elegible_voter){
    case true:
            // Register core entry on the Redundancy routine
        spin_lock(&redundancy_entry_lock);
            /* The first core to arrive, sets the watchdog timer */
        if(redundancy_entry == 0){
            // watchdog.next_counter = timer_arch_get_count() + TIME_MS(100);
        }
            /* Register Core arrival to vote */
        if (!election.polls_closed){
            redundancy_entry |= (1 << cpu()->id);
            DSB();
        }
        spin_unlock(&redundancy_entry_lock);

            /* Wait for other cores to arrive */
        while (redundancy_entry != active_voters && (!election.polls_closed)/*total_voters_bm*/){ 
            if (timer_arch_get_count() > watchdog.next_counter){
                election.polls_closed = true;   // Voting closed
                active_voters = redundancy_entry;
            }
        }

        election.polls_closed = true;   // Voting closed

            /* Counting available voter on the pool */
        unsigned long active_voter_num = 0;
        for(size_t i=0; i< PLAT_CPU_NUM; i++){
            active_voter_num += (redundancy_entry >> i) & 0x1;
        }

        /* Voting only happens if there's enough cores on the voting pool */
        if(active_voter_num > 1){
            data_hashing(cpu()->vcpu, sizeof(cpu()->vcpu->regs.x)/sizeof(long)-1, &vcpu_hash, true);
            data_hashing(cpu()->vcpu, cpu()->vcpu->vm->config->platform.safe_mem_size/sizeof(unsigned long),
                            &mem_hash, false);

            unsigned long cpu_vote = 0;
            unsigned long mem_vote = 0;

            voting(vcpu_hash, mem_hash, redundancy_entry, &cpu_vote, &mem_vote);
            vote_tallying(cpu_vote, mem_vote);
        /* Not enough active voters to have an election */
        } else {
            election.result = ROLLBACK;
            redundancy_rollback(cpu()->vcpu);
        }
        break;

    case false:
        while(election.result==NO_RESULT);

        if(election.result == ROLLFORWARD){
            redundancy_rollforward(cpu()->vcpu, msg);
        } else if(election.result == ROLLBACK){
            redundancy_rollback(cpu()->vcpu);
        }
    }
/*****************************************************************************************************/


//    // Register core entry on the Redundancy routine
//    spin_lock(&redundancy_entry_lock);
//        /* The first core to arrive, sets the watchdog timer */
//    if(redundancy_entry == 0){
//        watchdog.next_counter = timer_arch_get_count() + TIME_MS(10);
//    }
//        /* Register Core arrival to vote */
//    if (!election.polls_closed){
//        redundancy_entry |= (1 << cpu()->id);
//        DSB();
//    }
//    spin_unlock(&redundancy_entry_lock);
//
//        /* Wait for other cores to arrive */
//    while (redundancy_entry != active_voters && (!election.polls_closed)/*total_voters_bm*/){ 
//        if (timer_arch_get_count() > watchdog.next_counter){
//            election.polls_closed = true;   // Voting closed
//            active_voters = redundancy_entry;
//        }
//    }
//    
//    election.polls_closed = true;   // Voting closed
//
//        /* Counting available voter on the pool */
//    unsigned long active_voter_num = 0;
//    for(size_t i=0; i< PLAT_CPU_NUM; i++){
//        active_voter_num += (redundancy_entry >> i) & 0x1;
//    }
//
//    /* Voting only happens if there's enough cores on the voting pool */
//    if(active_voter_num > 1){
//        /* If the core is an active voter, continue to the voting and election process */
//        if(redundancy_entry & (1<< cpu()->id)){
//            data_hashing(cpu()->vcpu, sizeof(cpu()->vcpu->regs.x)/sizeof(long)-1, &vcpu_hash, 
//                            true);
//            data_hashing(cpu()->vcpu, cpu()->vcpu->vm->config->platform.safe_mem_size, &mem_hash, 
//                            false);
//
//            unsigned long cpu_vote = 0;
//            unsigned long mem_vote = 0;
//            voting(vcpu_hash, mem_hash, redundancy_entry, &cpu_vote, &mem_vote);
//            vote_tallying(cpu_vote, mem_vote);
//
//        /* If the core is not an active voter, wait for data to rollforward */
//        }else {
//            while(election.result==NO_RESULT);
//
//            if(election.result == ROLLFORWARD){
//                redundancy_rollforward(cpu()->vcpu, msg);
//            } else if(election.result == ROLLBACK){
//                redundancy_rollback(cpu()->vcpu);
//            }
//        }
//    /* Not enough active voters to have an election */
//    } else {
//        election.result = ROLLBACK;
//        redundancy_rollback(cpu()->vcpu);
//    }

    // Reset Redundancy routine trigger (PMU counter) 
    PMU_COUNTER_WRITE(SCHED_PMU_COUNTER, SCHED_RESET_CNT_VALUE);

    cpu_sync_barrier(&cpu_glb_sync);

    // Register core exit of the Redundancy routine
    spin_lock(&redundancy_entry_lock);
    redundancy_entry &= ~(1 << cpu()->id);
    active_voters = active_voters | (1 << cpu()->id);
    spin_unlock(&redundancy_entry_lock);

    election.result = NO_RESULT;
    election.polls_closed = false;  // Mechanism ready for the next vote
    shepperd_cpu = -1;
    for(size_t i=0; i<PLAT_CPU_NUM; i++){
        election.cpu_boletin[i]=0;
        election.mem_boletin[i]=0;
        election.cpu_hash[i]=0;
        election.mem_hash[i]=0;
        election.checkpoint_enable = false;
    }

    cpu_sync_barrier(&cpu_glb_sync);

    return res;
}
