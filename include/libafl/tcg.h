#pragma once

#include "qemu/osdep.h"
#include "tcg/tcg.h"
#include "libafl/exit.h"

void tcg_gen_callN(void* func, TCGHelperInfo* info, TCGTemp* ret,
                   TCGTemp** args);

// exit tb in tcg if libafl_loop_exit is set
void libafl_gen_loop_exit_check(void);

// exit via longjmp if libafl_loop_exit is set
void libafl_loop_exit_if_requested(void);

void libafl_qemu_breakpoint_run(TranslationBlock* tb, TCGOp* insn_start,
                                vaddr pc_next);
void libafl_gen_custom_insn(TCGv_i64 pc, enum libafl_custom_insn_kind kind,
                            TranslationBlock* tb, TCGOp* insn_start);
