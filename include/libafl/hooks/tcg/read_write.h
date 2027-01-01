#pragma once

#include "qemu/osdep.h"

#include "tcg/helper-info.h"
#include "tcg/tcg.h"

#define libafl_read_hook libafl_rw_hook
#define libafl_write_hook libafl_rw_hook

#define LIBAFL_TABLES_SIZE 16384
#define LIBAFL_TABLES_HASH(p)                                                  \
    (((13 * ((size_t)(p))) ^ (((size_t)(p)) >> 15)) % LIBAFL_TABLES_SIZE)

typedef uint64_t (*libafl_rw_gen_cb)(uint64_t data, vaddr pc,
                                     TCGTemp* addr, MemOpIdx oi);
typedef void (*libafl_rw_exec_cb)(uint64_t data, uint64_t id, vaddr pc,
                                  vaddr addr);
typedef void (*libafl_rw_execN_cb)(uint64_t data, uint64_t id, vaddr pc,
                                   vaddr addr, size_t size);

struct libafl_rw_hook {
    // functions
    libafl_rw_gen_cb gen_cb;

    // data
    uint64_t data;
    size_t num;

    // helpers
    TCGHelperInfo helper_info1;
    TCGHelperInfo helper_info2;
    TCGHelperInfo helper_info4;
    TCGHelperInfo helper_info8;
    TCGHelperInfo helper_infoN;

    // next
    struct libafl_rw_hook* next;
};

extern struct libafl_rw_hook* libafl_read_hooks;
extern struct libafl_rw_hook* libafl_write_hooks;

static inline bool libafl_has_read_hooks(void)
{
    return libafl_read_hooks != NULL;
}

static inline bool libafl_has_write_hooks(void)
{
    return libafl_write_hooks != NULL;
}

static inline bool libafl_has_rw_hooks(void)
{
    return libafl_has_read_hooks() || libafl_has_write_hooks();
}

void libafl_gen_read(TCGTemp* pc, TCGTemp* addr, MemOpIdx oi);
void libafl_gen_write(TCGTemp* pc, TCGTemp* addr, MemOpIdx oi);

size_t libafl_add_read_hook(libafl_rw_gen_cb gen_cb, libafl_rw_exec_cb exec1_cb,
                            libafl_rw_exec_cb exec2_cb,
                            libafl_rw_exec_cb exec4_cb,
                            libafl_rw_exec_cb exec8_cb,
                            libafl_rw_execN_cb execN_cb, uint64_t data);

size_t libafl_add_write_hook(libafl_rw_gen_cb gen_cb,
                             libafl_rw_exec_cb exec1_cb,
                             libafl_rw_exec_cb exec2_cb,
                             libafl_rw_exec_cb exec4_cb,
                             libafl_rw_exec_cb exec8_cb,
                             libafl_rw_execN_cb execN_cb, uint64_t data);

int libafl_qemu_remove_read_hook(size_t num, int invalidate);
int libafl_qemu_remove_write_hook(size_t num, int invalidate);
