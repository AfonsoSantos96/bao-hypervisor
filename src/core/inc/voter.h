
#ifndef VOTER_H
#define VOTER_H

#include <fences.h>
#include <redundancy.h>

enum voting_outcome {
    NO_RESULT = 0,
    CHECKPOINT,
    ROLLBACK,
    ROLLFORWARD
};

struct shared_voting{
    volatile unsigned long sync;              // acts as a bitmap signaling when a core is ready
    unsigned long cpu_hash[PLAT_CPU_NUM];     // 32 different voters allowed to participate
    unsigned long mem_hash[PLAT_CPU_NUM];     // 32 different voters allowed to participate
    unsigned long cpu_boletin[PLAT_CPU_NUM];  // each core uses its index to set a bitmap of faulty cores
    unsigned long mem_boletin[PLAT_CPU_NUM];  // each core uses its index to set a bitmap of faulty cores
    bool polls_closed;
    unsigned long result;
unsigned long vcpu_pc[PLAT_CPU_NUM];
    spinlock_t vote_act;
size_t cpu_hash_valid[PLAT_CPU_NUM];
bool checkpoint_enable;
//  create "agree" and "dispute" variables, to compare "find faulty" output between monitors
};

void voting(unsigned long hash, unsigned long mem_hash, unsigned long voters, 
                    unsigned long *cpu_vote, unsigned long *mem_vote);

#endif //__VOTER_H__