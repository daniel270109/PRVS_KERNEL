#include <arch/amd64/hal/cpu/cpu.h>
#include <stdint.h>

extern kcpu_lcl_t cpu_lcl_data[MAX_CORES];

void _cpu_set_feature_flags(uint64_t ff){
    uint32_t vcid = cpu_get_vcid();
    if (unlikely(vcid > MAX_CORES)) kpanic("Theres a very serious fault here at play. Message from AMD64 cpu.c");
    kcpu_lcl_t* lcl = &cpu_lcl_data[vcid];

    lcl->feature_flags = ff;
}