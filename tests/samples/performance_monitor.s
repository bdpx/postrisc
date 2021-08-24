.text
    alloc 21
    getsr %r12, %gz, __sreg_id_perfmon_max
    write "id_perfmon_max = %i64(r12)"
; don't report runtine in unittests, this is non-reproducible
    getsr %r14, %gz, __sreg_pm_runtime
;   write "pm_runtime = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_sys_runtime
;   write "pm_sys_runtime = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_short_instruction
    write "pm_short_instruction = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_long_instruction
    write "pm_long_instruction = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_shadowed_slot
    write "pm_shadowed_slot = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_nop_instruction
    write "pm_nop_instruction = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_nullified
    write "pm_nullified = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_register_spill
    write "pm_register_spill = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_register_fill
    write "pm_register_fill = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_l1i_cache_hit
    write "pm_l1i_cache_hit = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_l1i_cache_miss
    write "pm_l1i_cache_miss = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_l1d_cache_hit
    write "pm_l1d_cache_hit = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_l1d_cache_miss
    write "pm_l1d_cache_miss = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_code_tlb_hit
    write "pm_code_tlb_hit = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_code_tlb_miss
    write "pm_code_tlb_miss = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_data_tlb_hit
    write "pm_data_tlb_hit = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_data_tlb_miss
    write "pm_data_tlb_miss = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_backstore_tlb_hit
    write "pm_backstore_tlb_hit = %i64(r14)"
    getsr %r14, %gz, __sreg_pm_backstore_tlb_miss
    write "pm_backstore_tlb_miss = %i64(r14)"
    setsr %r14, %gz, __sreg_pm_short_instruction
    getsr %r15, %gz, __sreg_pm_short_instruction
    write "new pm_short_instruction = %i64(r15)"
.end
