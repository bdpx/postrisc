.text
    write "test core mapping __device_config_VIRT_BASE"
    alloc 96
    ldi.l %r20, __device_config_virt_base
    write "__device_config_virt_base: %x64(r20)"
    ldi.l %r20, __device_config_space_size
    write "__device_config_space_size: %x64(r20)"
    ldi.l %r20, __config_offset_core_0
    write "__config_offset_core_0: %x64(r20)"
    ldi.l %r20, __device_core_timecmp
    write "__device_core_timecmp: %x64(r20)"

    ldi.l %r20, __device_config_virt_base + __config_offset_core_0 * __device_config_space_size ; core config
    ldi %r19, 0xabcdef

    write "test interrupt vector %x64(r20)"
    std %r19, %r20, __device_core_timecmp ; use __device_core_interrupt_vector in place of __device_core_timecmp for real interrupt

    write "test timecmp"
    std %r19, %r20, __device_core_timecmp

    write "test rom mapping __rom_virt_base"
    ldi.l %r20, __rom_virt_base
    ldud %r19, %r20, 0
    write "mem[__rom_virt_base] %x64(r19)"

    write "test video commands __video_COMMAND_VIRT_BASE"
    ldi.l %r20, __video_command_virt_base
    ldi %r21, 0x1234
    stw %r21, %r20, 0x88 ; clear
    stw %r21, %r20, 0x8c ; redraw

    write "video width/height base: %x64(r20)"
    lduw %r21, %r20, 0x80 ; width
    lduw %r22, %r20, 0x84 ; height
    write "width=%i64(r21) heigth=%i64(r22)"

    write "test video memory __video_virt_base"
    ldi.l %r20, __video_virt_base
    write "r20     %x64(r20)"

    ldi.l %r25, 0x12345678
    stw %r25, %r20, 0

    ldi %r24, 0   ; y
loop_y: (64)
; write "%i64(r24)"
    ldi %r23, 0   ; x
loop_x:
; add %r25, %r23, %r24
    stb %r25, %r20, 0
    addid %r20, %r20, 1
    addid %r23, %r23, 1
    brltsd %r23, %r21, loop_x

    addid %r24, %r24,1
    brltsd %r24, %r22, loop_y
    ; debug
    write "end test video memory"
    nop 1234567
.end
