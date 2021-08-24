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
    write "pic_priority %s(pic_priority)"
    write "pic_priority_class %s(pic_priority_class)"
    write "pic_vector %s(pic_vector)"
    write "pic_status %s(pic_status)"
    write "pic_ipi %s(pic_ipi)"
    write "pic_self %s(pic_self)"

    write "pic_request_mask_0 %s(pic_request_mask_0)"
    write "pic_request_mask_1 %s(pic_request_mask_1)"
    write "pic_request_mask_2 %s(pic_request_mask_2)"
    write "pic_request_mask_3 %s(pic_request_mask_3)"

    write "pic_service_mask_0 %s(pic_service_mask_0)"
    write "pic_service_mask_1 %s(pic_service_mask_1)"
    write "pic_service_mask_2 %s(pic_service_mask_2)"
    write "pic_service_mask_3 %s(pic_service_mask_3)"

    write "pic_trigger_mode_0 %s(pic_trigger_mode_0)"
    write "pic_trigger_mode_1 %s(pic_trigger_mode_1)"
    write "pic_trigger_mode_2 %s(pic_trigger_mode_2)"
    write "pic_trigger_mode_3 %s(pic_trigger_mode_3)"

    write "pic_local_cmci %s(pic_local_cmci)"
    write "pic_local_thermal %s(pic_local_thermal)"
    write "pic_local_error %s(pic_local_error)"
    write "pic_local_pmi %s(pic_local_pmi)"
    write "pic_local_error %s(pic_local_error)"
    write "pic_local_lint0 %s(pic_local_lint0)"
    write "pic_local_lint1 %s(pic_local_lint1)"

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

    getsr %r12, %gz, __sreg_pic_priority
    write "pic_priority %x64(r12)"

    getsr %r12, %gz, __sreg_pic_priority_class
    write "pic_priority_class %x64(r12)"

    getsr %r12, %gz, __sreg_pic_vector
    write "pic_vector %x64(r12)"

    getsr %r12, %gz, __sreg_pic_status
    write "pic_status %x64(r12)"

    getsr %r12, %gz, __sreg_pic_ipi
    write "pic_ipi %x64(r12)"

    getsr %r12, %gz, __sreg_pic_self
    write "pic_self %x64(r12)"

    getsr %r12, %gz, __sreg_pic_request_mask_0
    write "pic_request_mask_0 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_request_mask_1
    write "pic_request_mask_1 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_request_mask_2
    write "pic_request_mask_2 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_request_mask_3
    write "pic_request_mask_3 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_service_mask_0
    write "service_mask_0 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_service_mask_1
    write "service_mask_1 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_service_mask_2
    write "service_mask_2 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_service_mask_3
    write "service_mask_3 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_trigger_mode_0
    write "trigger_mode_0 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_trigger_mode_1
    write "trigger_mode_1 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_trigger_mode_2
    write "trigger_mode_2 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_trigger_mode_3
    write "trigger_mode_3 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_local_cmci
    write "local_cmci %x64(r12)"

    getsr %r12, %gz, __sreg_pic_local_timer
    write "local_timer %x64(r12)"

    getsr %r12, %gz, __sreg_pic_local_thermal
    write "local_thermal %x64(r12)"

    getsr %r12, %gz, __sreg_pic_local_error
    write "local_error %x64(r12)"

    getsr %r12, %gz, __sreg_pic_local_pmi
    write "local_pmi %x64(r12)"

    getsr %r12, %gz, __sreg_pic_local_lint0
    write "local_lint0 %x64(r12)"

    getsr %r12, %gz, __sreg_pic_local_lint1
    write "local_lint1 %x64(r12)"

    write "end test special register read/write"
.end
