#include "qemu/osdep.h"
#include "cpu.h"
#include "tcg/tcg-op.h"

#include "libafl/tcg.h"
#include "libafl/cpu.h"
#include "libafl/hooks/tcg/instruction.h"

static TCGHelperInfo libafl_instruction_info = {
    .func = NULL,
    .name = "libafl_instruction_hook",
    .flags = dh_callflag(void),
    .typemask = dh_typemask(void, 0) | dh_typemask(i64, 1) | dh_typemask(tl, 2),
};

vaddr libafl_gen_cur_pc;

static struct libafl_instruction_hook*
    libafl_qemu_instruction_hooks[LIBAFL_TABLES_SIZE];
static size_t libafl_qemu_hooks_num = 0;
static size_t libafl_qemu_active_hooks = 0;

size_t libafl_qemu_add_instruction_hooks(vaddr pc,
                                         libafl_instruction_cb exec_cb,
                                         uint64_t data, int invalidate)
{
    CPUState* cpu;

    if (invalidate) {
        CPU_FOREACH(cpu) { libafl_breakpoint_invalidate(cpu, pc); }
    }

    size_t idx = LIBAFL_TABLES_HASH(pc);

    struct libafl_instruction_hook* hk =
        calloc(sizeof(struct libafl_instruction_hook), 1);
    hk->addr = pc;
    hk->data = data;
    hk->helper_info = libafl_instruction_info;
    hk->helper_info.func = exec_cb;
    // TODO check for overflow
    hk->num = libafl_qemu_hooks_num++;
    hk->next = libafl_qemu_instruction_hooks[idx];
    libafl_qemu_instruction_hooks[idx] = hk;
    libafl_qemu_active_hooks++;
    return hk->num;
}

size_t libafl_qemu_remove_instruction_hooks_at(vaddr addr,
                                               int invalidate)
{
    CPUState* cpu;
    size_t r = 0;

    size_t idx = LIBAFL_TABLES_HASH(addr);
    struct libafl_instruction_hook** hk = &libafl_qemu_instruction_hooks[idx];
    while (*hk) {
        if ((*hk)->addr == addr) {
            if (invalidate) {
                CPU_FOREACH(cpu) { libafl_breakpoint_invalidate(cpu, addr); }
            }

            void* tmp = *hk;
            *hk = (*hk)->next;
            free(tmp);
            libafl_qemu_active_hooks--;
            r++;
        } else {
            hk = &(*hk)->next;
        }
    }
    return r;
}

int libafl_qemu_remove_instruction_hook(size_t num, int invalidate)
{
    CPUState* cpu;
    size_t idx;

    for (idx = 0; idx < LIBAFL_TABLES_SIZE; ++idx) {
        struct libafl_instruction_hook** hk =
            &libafl_qemu_instruction_hooks[idx];
        while (*hk) {
            if ((*hk)->num == num) {
                if (invalidate) {
                    CPU_FOREACH(cpu)
                    {
                        libafl_breakpoint_invalidate(cpu, (*hk)->addr);
                    }
                }

                void* tmp = *hk;
                *hk = (*hk)->next;
                free(tmp);
                libafl_qemu_active_hooks--;
                return 1;
            } else {
                hk = &(*hk)->next;
            }
        }
    }
    return 0;
}

struct libafl_instruction_hook*
libafl_search_instruction_hook(vaddr addr)
{
    if (libafl_qemu_active_hooks == 0) {
        return NULL;
    }

    size_t idx = LIBAFL_TABLES_HASH(addr);

    struct libafl_instruction_hook* hk = libafl_qemu_instruction_hooks[idx];
    while (hk) {
        if (hk->addr == addr) {
            return hk;
        }
        hk = hk->next;
    }

    return NULL;
}

void libafl_qemu_hook_instruction_run(vaddr pc_next)
{
    struct libafl_instruction_hook* hk =
        libafl_search_instruction_hook(pc_next);
    if (hk) {
        TCGv_i64 tmp0 = tcg_constant_i64(hk->data);
        TCGv tmp1 = tcg_constant_tl(pc_next);
        TCGTemp* tmp2[2] = {tcgv_i64_temp(tmp0), tcgv_tl_temp(tmp1)};
        tcg_gen_callN(hk->helper_info.func, &hk->helper_info, NULL, tmp2);
        libafl_gen_loop_exit_check();
    }
}
