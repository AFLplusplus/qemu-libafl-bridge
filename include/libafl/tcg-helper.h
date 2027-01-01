// These helpers leave the block and call restore_state_to_opc(), which writes
// guest CPU globals, so TCG must save and reload globals around the call.
DEF_HELPER_FLAGS_6(libafl_qemu_handle_breakpoint, 0, void, env,
                   i64, ptr, i64, i64, i64)
DEF_HELPER_FLAGS_7(libafl_qemu_handle_custom_insn, 0, void, env,
                   i64, i32, ptr, i64, i64, i64)
