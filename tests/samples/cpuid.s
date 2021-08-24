.text
    write "cpuid implemented number"
    alloc 96
    ldi %r13, 0
    getsr %r14, %gz, __sreg_id_size
    write "cpuid len %x64(r14)"
    write "cpuid loop"
id_loop:
    getsr %r15, %r13, __sreg_id_size
    write "cpuid[%i64(r13)] = %x64(r15)"
    repltd %r13, %r14, 1, id_loop

    getsr %r14, %gz, __sreg_id_size
    write "__sreg_id_size %x64(r14)"
    getsr %r14, %gz, __sreg_id_version
    write "__sreg_id_version %x64(r14)"
    getsr %r14, %gz, __sreg_id_capabilities
    write "__sreg_id_capabilities %x64(r14)"
    getsr %r14, %gz, __sreg_id_l1i
    write "__sreg_id_l1i %x64(r14)"
    getsr %r14, %gz, __sreg_id_l1d
    write "__sreg_id_l1d %x64(r14)"
    getsr %r14, %gz, __sreg_id_l2d
    write "__sreg_id_l2d %x64(r14)"
    getsr %r14, %gz, __sreg_id_l3d
    write "__sreg_id_l3d %x64(r14)"
    getsr %r14, %gz, __sreg_id_l1_itlb
    write "__sreg_id_l1_itlb %x64(r14)"
    getsr %r14, %gz, __sreg_id_l1_dtlb
    write "__sreg_id_l1_dtlb %x64(r14)"
    getsr %r14, %gz, __sreg_id_l2_tlb
    write "__sreg_id_l2_tlb %x64(r14)"
    getsr %r14, %gz, __sreg_id_perfmon_max
    write "__sreg_id_perfmon_max %x64(r14)"
.end
