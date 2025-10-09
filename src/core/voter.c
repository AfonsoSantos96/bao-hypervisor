/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */

#include <voter.h>

extern volatile unsigned long active_voters;

struct shared_voting election;

void find_faulty(unsigned long voters, unsigned long cpus, unsigned long *boletin,
                    unsigned long *vote_res)
{
    // unsigned long cpu_state[PLAT_CPU_NUM] = {0};
    // unsigned long cpu_state_map = 0, eligible_voters = 0;
    // unsigned long max = cpu_state[0], faulty = 0;

    // for(size_t i=0; i<cpus; i++){
    //     if (bit_get(voters, i)){            // check if the cpu is eligible to vote
    //         eligible_voters++;
    //         for(size_t j=0; j<cpus; j++){
    //             if (bit_get(voters, j)){    // check if bolletin is valid
    //                 cpu_state[i] += !!(boletin[j] & (1<<i));
    //             }
    //         }
    //     }
    // }

    // for(size_t i=0; i<cpus; i++){   // get the max value
    //     if(cpu_state[i]>max) max = cpu_state[i];
    // }
    
    // // check if every cpu voted for the same result
    // if (max == eligible_voters){ 
    //     cpu_state_map = 0;       // no faulty cpus detected
    // } else{                                       // Not every voters agree on the election result
    //     for(size_t i=0; i<cpus; i++){
    //         if (cpu_state[i]<max && bit_get(voters, i)){
    //             cpu_state_map |= (1 << i);   // 1 is considered faulty
    //             faulty++;
    //         }
    //     }
    // }

    // if(!faulty){  /* Draw between voters with 50/50 vote between them */
    //     if ((max <= (eligible_voters/2)) && (!faulty)){     // A A B B case
    //         cpu_state_map = voters; // all voting cpus are set to 1 (faulty)
    //     }
    // }

    // *vote_res = cpu_state_map;
    

    unsigned long cpu_state[PLAT_CPU_NUM] = {0};
    unsigned long cpu_state_map = 0, eligible_voters = 0;
    unsigned long max_votes = 0, faulty_count = 0;
        // Calculate CPU state (votes for each CPU)
    for (size_t i = 0; i < cpus; i++) {
        if (bit_get(voters, i)) {  // Check if the CPU is eligible to vote
            eligible_voters++;
            for (size_t j = 0; j < cpus; j++) {
                if (bit_get(voters, j)) {
                    cpu_state[i] += !!(boletin[j] & (1UL << i));
                }
            }
            if (cpu_state[i] > max_votes) {
                max_votes = cpu_state[i];  // Track the maximum votes
            }
        }
    }

    // Detect faulty CPUs - Check if every cpu voted for the same result
    for (size_t i = 0; i < cpus; i++) {
        if (bit_get(voters, i) && cpu_state[i] < max_votes) {
            cpu_state_map |= (1UL << i);  // Mark as faulty
            faulty_count++;
        }
    }

    // Handle draw cases, e.g. draw between voters with 50/50 vote between them (A A B B)
    if (faulty_count == 0 && max_votes <= (eligible_voters / 2)) {
        cpu_state_map = voters;  // All voting CPUs are set to 1 (faulty)
    }

    *vote_res = cpu_state_map;

}

    /*
        For instance, if 3 voters are available (1 1 1), "voters" will have the value 7
        If only cpu 0 and 2 are available to vote (1 0 1), "voters" will be 5
    */
void voting(unsigned long hash, unsigned long mem_hash, unsigned long voters, 
                    unsigned long *cpu_vote, unsigned long *mem_vote)
{
    // load own hash values
    election.cpu_hash[cpu()->id] = hash;
    election.mem_hash[cpu()->id] = mem_hash;
    election.vcpu_pc[cpu()->id] = (cpu()->vcpu->regs.elr_hyp - cpu()->vcpu->vm->config->entry);
    spin_lock(&election.vote_act);

    fence_ord_read();

    // wait for all voters to arrive
    election.sync |= (1<<cpu()->id);
    fence_ord_write();

    spin_unlock(&election.vote_act);

    while (election.sync != active_voters){
        if (active_voters < (PLAT_CPU_NUM/2)){
            redundancy_abort(cpu()->vcpu, NULL);    // TODO: Update election result to ROLLBACK
        }
    }

// size_t i=0;
// while(election.vcpu_pc[i++]==0);
// for(size_t j=0; j< (PLAT_CPU_NUM); j++){
//     if(election.vcpu_pc[j] != 0){
//         if(election.vcpu_pc[i] != election.vcpu_pc[j]) {
//             vcpu_voting = false;
//             break;
//         }
//     }       // FIX SECOND ROLLBACK RECOVERY!!!
// }
    if(find_majority(election.cpu_hash, 3) != -1) {
        election.cpu_hash_valid[cpu()->id]++;
        election.checkpoint_enable = true;
    }

    unsigned long votes_to_count = active_voters;
    unsigned long voter_index = 0;
    while(votes_to_count)
    {
        while (bit_get(active_voters, voter_index) == 0){
            voter_index++;
        }

        votes_to_count &= ~(1<<voter_index);

            /* vcpu voting process */
    if (election.checkpoint_enable == true)
    {
        if(election.cpu_hash[cpu()->id] == election.cpu_hash[voter_index])
            election.cpu_boletin[cpu()->id] |= (1<<voter_index);
        else 
            election.cpu_boletin[cpu()->id] &= ~(1<<voter_index);
    } else {
        election.cpu_boletin[cpu()->id] |= (1<<voter_index);
    }
        //     /* vcpu voting process */
        // if(election.cpu_hash[cpu()->id] == election.cpu_hash[voter_index])
        //     election.cpu_boletin[cpu()->id] |= (1<<voter_index);
        // else 
        //     election.cpu_boletin[cpu()->id] &= ~(1<<voter_index);

            /* mem voting process */
        if(election.mem_hash[cpu()->id] == election.mem_hash[voter_index])
            election.mem_boletin[cpu()->id] |= (1<<voter_index);
        else 
            election.mem_boletin[cpu()->id] &= ~(1<<voter_index);

        voter_index++;
    }  

    spin_lock(&election.vote_act);

    // Clear sync variable to warn that this core has voted
    election.sync &= ~(1<<cpu()->id);
    asm volatile ("dsb sy\n\t");
    fence_ord_write();

    spin_unlock(&election.vote_act);

    while (election.sync){}  // wait for other cores to vote

    election.vcpu_pc[cpu()->id] = 0;

    // decide if there is a faulty core
    find_faulty(active_voters, voter_index, election.cpu_boletin, cpu_vote);
    find_faulty(active_voters, voter_index, election.mem_boletin, mem_vote);
}
