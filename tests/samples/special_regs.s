.text
    alloc 61
    write "\ntest write: special register"
    write "ip %s(ip)"
    write "fpscr %s(fpscr)"

    write "exc_ip %s(exc_ip)"
    write "exc_rip %s(exc_rip)"
    write "exc_ctrl %s(exc_ctrl)"

    write "backstore_ctrl %s(backstore_ctrl)"
    write "backstore_pointer %s(backstore_pointer)"
    write "backstore_bottom %s(backstore_bottom)"
    write "backstore_top %s(backstore_top)"
    write "stack_bottom %s(stack_bottom)"
    write "stack_top %s(stack_top)"
    write "program_status %s(program_status)"
    write "page_table_ctrl %s(page_table_ctrl)"

    write "process_env %s(process_env)"
    write "thread_env %s(thread_env)"
    write "cpu_env %s(cpu_env)"

    write "steady_counter %s(steady_counter)"
    write "cycle_counter %s(cycle_counter)"
    write "time_match %s(time_match)"

    write "sc_ip %s(sc_ip)"
    write "sc_stack_bottom %s(sc_stack_bottom)"
    write "sc_stack_top %s(sc_stack_top)"
    write "sc_backstore_bottom %s(sc_backstore_bottom)"
    write "sc_backstore_top %s(sc_backstore_top)"

    write "int_vector_table %s(int_vector_table)"
    write "int_ip %s(int_ip)"
    write "int_pip %s(int_pip)"
    write "int_program_status %s(int_program_status)"

    write "fault_cause %s(fault_cause)"
    write "fault_address %s(fault_address)"
    write "fault_bundle %s(fault_bundle)"

    write "pic_id %s(pic_id)"
    write "pic_active_priorities %s(pic_active_priorities)"
    write "pic_ctrl %s(pic_ctrl)"
    write "pic_status %s(pic_status)"

    write "pic_enable %s(pic_enable)"
    write "pic_pending %s(pic_pending)"
    write "pic_active %s(pic_active)"
    write "pic_trigger_mode %s(pic_trigger_mode)"

    write "pic_priority_0 %s(pic_priority_0)"
    write "pic_priority_1 %s(pic_priority_1)"
    write "pic_priority_2 %s(pic_priority_2)"
    write "pic_priority_3 %s(pic_priority_3)"
    write "pic_priority_4 %s(pic_priority_4)"
    write "pic_priority_5 %s(pic_priority_5)"
    write "pic_priority_6 %s(pic_priority_6)"
    write "pic_priority_7 %s(pic_priority_7)"

    write "\ntest read special register"

    getsr %r12, %gz, __sreg_ip
    write "ip %x64(r12)"

    getsr %r12, %gz, __sreg_exc_ip
    write "exc_ip %x64(r12)"

    getsr %r12, %gz, __sreg_exc_rip
    write "exc_rip %x64(r12)"

    getsr %r12, %gz, __sreg_exc_ctrl
    write "exc_ctrl %x64(r12)"

    getsr %r12, %gz, __sreg_fpscr
    write "fpscr %x64(r12)"

    getsr %r12, %gz, __sreg_backstore_ctrl
    write "backstore_ctrl %x64(r12)"

    getsr %r12, %gz, __sreg_backstore_pointer
    write "backstore_pointer %x64(r12)"

    getsr %r12, %gz, __sreg_backstore_bottom
    write "backstore_bottom %x64(r12)"

    getsr %r12, %gz, __sreg_backstore_top
    write "backstore_top %x64(r12)"

    getsr %r12, %gz, __sreg_stack_bottom
    write "stack_bottom %x64(r12)"

    getsr %r12, %gz, __sreg_stack_top
    write "stack_top %x64(r12)"

    getsr %r12, %gz, __sreg_process_env
    write "process_env %x64(r12)"

    getsr %r12, %gz, __sreg_thread_env
    write "thread_env %x64(r12)"

    getsr %r12, %gz, __sreg_cpu_env
    write "cpu_env %x64(r12)"

    getsr %r12, %gz, __sreg_steady_counter
    write "steady_counter %x64(r12)"

    getsr %r12, %gz, __sreg_cycle_counter
    write "cycle_counter %x64(r12)"

    getsr %r12, %gz, __sreg_time_match
    write "time_match %x64(r12)"

    getsr %r12, %gz, __sreg_program_status
    write "program_status %x64(r12)"

    getsr %r12, %gz, __sreg_page_table_ctrl
    write "page_table_ctrl %x64(r12)"

    getsr %r12, %gz, __sreg_int_vector_table
    write "int_vector_table %x64(r12)"

    getsr %r12, %gz, __sreg_sc_ip
    write "%x64(r12)"

    getsr %r12, %gz, __sreg_sc_stack_bottom
    write "sc_stack_bottom %x64(r12)"

    getsr %r12, %gz, __sreg_sc_stack_top
    write "sc_stack_top %x64(r12)"

    getsr %r12, %gz, __sreg_sc_backstore_bottom
    write "sc_backstore_bottom %x64(r12)"

    getsr %r12, %gz, __sreg_sc_backstore_top
    write "sc_backstore_top %x64(r12)"

    getsr %r12, %gz, __sreg_int_ip
    write "int_ip %x64(r12)"

    getsr %r12, %gz, __sreg_int_pip
    write "int_pip %x64(r12)"

    getsr %r12, %gz, __sreg_int_program_status
    write "int_program_status %x64(r12)"

    getsr %r12, %gz, __sreg_fault_cause
    write "fault_cause %x64(r12)"

    write "%s(fault_address)"
    getsr %r12, %gz, __sreg_fault_address
    write "fault_address %x64(r12)"

    getsr %r12, %gz, __sreg_fault_bundle
    write "fault_bundle %x128(r12)"

    getsr %r12, %gz, __sreg_pic_id
    write "pic_id %x64(r12)"

    getsr %r12, %gz, __sreg_pic_active_priorities
    write "pic_active_priorities %x64(r12)"

    getsr %r12, %gz, __sreg_pic_ctrl
    write "pic_ctrl %x64(r12)"

    getsr %r12, %gz, __sreg_pic_status
    write "pic_status %x64(r12)"

    getsr %r12, %gz, __sreg_pic_enable
    write "pic_enable %x64(r12)"

    getsr %r12, %gz, __sreg_pic_pending
    write "pic_pending %x64(r12)"

    getsr %r12, %gz, __sreg_pic_active
    write "pic_active %x64(r12)"

    getsr %r12, %gz, __sreg_pic_trigger_mode
    write "pic_trigger_mode %x64(r12)"

    getsr %r12, %gz, __sreg_pic_priority_0
    write "pic_priority_0 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_priority_1
    write "pic_priority_1 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_priority_2
    write "pic_priority_2 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_priority_3
    write "pic_priority_3 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_priority_4
    write "pic_priority_4 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_priority_5
    write "pic_priority_5 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_priority_6
    write "pic_priority_6 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_priority_7
    write "pic_priority_7 %x64(r12)"

    write "end test special register read/write"
.end
