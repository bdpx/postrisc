.text
    alloc 70
    write "test system instructions (assembler only)"

    addid %sp, %sp, -32 ; alloc stack frame
    write "test tpa for sp: 0x%x64(sp)"
    tpa %r4, %sp, %gz
    write "tpa(sp): 0x%x64(r4)"
    addid %sp, %sp, 32 ; rollback stack frame

    jmp system_skip

    ldi %r45, 1012
    syscall
    nop 0
    sysret
    rfi

    icbi %r34, 16
    dcbt %r34, 16
    dcbf %r34, 16
    dcbi %r34, 16


    getsr %r34, %gz, __sreg_pic_id
    setsr %r34, %gz, __sreg_pic_id
    mprobe %r34, %r45, %r66
    retf 234567

    getsr %r32, %gz, __sreg_pic_vector
    getsr %r32, %gz, __sreg_program_status

; test system instructions
    ptc %r10, %r45, %r11

    getsr %r12, %gz, __sreg_page_table_ctrl
    getsr %r12, %gz, __sreg_fpscr
    getsr %r11, %gz, __sreg_backstore_ctrl

; test atomic fences
    fence acquire
    fence release
    fence acq_rel
    fence seq_cst

    setsr %r44, %r66, 0
    setsr %r44, %r66, __sreg_pm_l1i_cache_miss
    getsr %r55, %r66, 0
    getsr %r55, %r66, __sreg_pm_l1i_cache_miss
    setsr %r44, %r66, 0
    setsr %r44, %r66, __sreg_pm_l1i_cache_miss
    getsr %r55, %r66, 0
    getsr %r55, %r66, __sreg_pm_l1i_cache_miss
    setitr %r44, %r66, %r12
    setdtr %r44, %r66, %r12

    int %r44, 0
    int %r44, 100
    int.l %r44, 10000000
    int.l %r44, 10000000000000
    int.l %r44, 1000000000000005

    setsr %r14, %gz, __sreg_pm_l1i_cache_miss
    getsr %r15, %gz, __sreg_pm_l1i_cache_miss

; bpa b7, %r7
; bpal b7, b4, %r6
; lpr b7, %r6, label16

    undef
system_skip:
    write "end test system instructions (assembler only)"
.end
