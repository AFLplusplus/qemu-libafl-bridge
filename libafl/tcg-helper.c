#include "qemu/osdep.h"
#include "accel/tcg/cpu-ops.h"
#include "accel/tcg/getpc.h"
#include "accel/tcg/internal-common.h"
#include "exec/helper-proto-common.h"
#include "exec/translation-block.h"
#include "tcg/insn-start-words.h"

#include "libafl/exit.h"

#define HELPER_H "libafl/tcg-helper.h"
#include "exec/helper-info.c.inc"
#undef HELPER_H

static inline void libafl_restore_state(CPUState* cpu, void* tb_ptr,
                                        uint64_t d0, uint64_t d1, uint64_t d2,
                                        uintptr_t host_pc)
{
    QEMU_BUILD_BUG_ON(INSN_START_WORDS != 3);
    TranslationBlock* tb = (TranslationBlock*)tb_ptr;
    assert(tb != NULL);

    if (likely(!(tb_cflags(tb) & CF_USE_ICOUNT))) {
        const uint64_t data[INSN_START_WORDS] = {d0, d1, d2};
        cpu->cc->tcg_ops->restore_state_to_opc(cpu, tb, data);
    } else {
        cpu_restore_state_from_tb(cpu, tb, host_pc);
    }
}

void HELPER(libafl_qemu_handle_breakpoint)(CPUArchState* env, uint64_t pc,
                                           void* tb, uint64_t d0, uint64_t d1,
                                           uint64_t d2)
{
    CPUState* cpu = env_cpu(env);
    libafl_restore_state(cpu, tb, d0, d1, d2, GETPC());
    libafl_exit_request_breakpoint(cpu, (vaddr)pc);
}

void HELPER(libafl_qemu_handle_custom_insn)(CPUArchState* env, uint64_t pc,
                                            uint32_t kind, void* tb,
                                            uint64_t d0, uint64_t d1,
                                            uint64_t d2)
{
    CPUState* cpu = env_cpu(env);
    libafl_restore_state(cpu, tb, d0, d1, d2, GETPC());
    libafl_exit_request_custom_insn(cpu, (vaddr)pc,
                                    (enum libafl_custom_insn_kind)kind);
}
