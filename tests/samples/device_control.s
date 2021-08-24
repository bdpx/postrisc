
.text
    write "test control device memory-mapped registers"
    alloc 96

    ; device_control base address
    ldi.l %r24, __device_config_virt_base

    write "test pci"

    ldi.l %r21, 0x1234567890abcdef

    ldud %r20, %r24, __device_control_did
    write "mem[__device_control_did] %x64(r20)"
    std %r21, %r24, __device_control_did
    ldud %r20, %r24, __device_control_did
    write "mem[__device_control_did] %x64(r20)"

    ldud %r20, %r24, __device_control_cmd
    write "mem[__device_control_cmd] %x64(r20)"
    std %r21, %r24, __device_control_cmd
    ldud %r20, %r24, __device_control_cmd
    write "mem[__device_control_cmd] %x64(r20)"

    ldud %r20, %r24, __device_control_array_address
    write "mem[__device_control_array_address] (r20)"

    ldud %r20, %r24, __device_control_array_len
    write "mem[__device_control__array_len] %i64(r20)"

    ldi  %r22, '\n'

    write "test command"
    ldi.l %r21, 0xabcdef1234567890
    std %r21, %r24, __device_control_cmd

    write "end_device_control_test"
.end
