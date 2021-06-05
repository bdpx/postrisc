#include "util/common.hpp"
#include "arch/Bundle.hpp"
#include "arch/isa.hpp"
#include "Core.hpp"
#include "Configuration.hpp"
#include "Utils.hpp"
#include "Debugger.hpp"
#include "AddressSpace.hpp"
#include "disassembler/ExeFileHeader.hpp"
#include "disassembler/Decoder.hpp"

namespace postrisc {

CoreConfigSpace::CoreConfigSpace()
    : header(0x0010, sizeof(CoreConfigSpace))
    , m_InterruptVector(0xaaaa)
    , m_TimeCmp(0xdeadbeaf)
{
}

void
CoreConfigSpace::dump(const DumpFormatter& out) const
{
    header.dump(out);
    out << fmt::table("TimeCmp") << fmt::hex(m_TimeCmp) << fmt::endl;
}

Core::Core(void)
    : Core("", 0, 0)
{
}

Core::Core(const std::string& name, u32 core_id, u32 flags)
    : Device(name)
    , random(core_id)
    , id_size(CPUID_REGISTERS_NUMBER)
    , id_version(1)
    , id_capabilities(0)
    , id_perfmon_max(MONITOR_REGISTERS_NUMBER)
    , id_l1_icache(64, 4,       32 * 1024)
    , id_l1_dcache(64, 4,       32 * 1024)
    , id_l2_dcache(64, 8,      256 * 1024)
    , id_l3_dcache(64, 8, 2 * 1024 * 1024)
    , id_l1_itlb(64)
    , id_l1_dtlb(64)
    , id_l2_tlb(256)
    , m_config_flags(flags)
{
}

Core::~Core(void)
{
}

u64 Core::size(void) const
{
    // core should not be mapped as normal MMIO device, only config space is available
    return 0;
}

u64 Core::config_size(void) const
{
    return sizeof(config);
}

Core *Core::get_bootstrap_core(void)
{
    return this;
}

// Core as a device doesn't support any io-mapped read/write
Result Core::read_u8   (const DeviceOffset UNUSED(device_offset),   u8& UNUSED(value)) const { return Result::device_error; }
Result Core::read_u16  (const DeviceOffset UNUSED(device_offset),  u16& UNUSED(value)) const { return Result::device_error; }
Result Core::read_u32  (const DeviceOffset UNUSED(device_offset),  u32& UNUSED(value)) const { return Result::device_error; }
Result Core::read_u64  (const DeviceOffset UNUSED(device_offset),  u64& UNUSED(value)) const { return Result::device_error; }
Result Core::read_u128 (const DeviceOffset UNUSED(device_offset), u128& UNUSED(value)) const { return Result::device_error; }
Result Core::write_u8  (const DeviceOffset UNUSED(device_offset),    u8 UNUSED(value)) { return Result::device_error; }
Result Core::write_u16 (const DeviceOffset UNUSED(device_offset),   u16 UNUSED(value)) { return Result::device_error; }
Result Core::write_u32 (const DeviceOffset UNUSED(device_offset),   u32 UNUSED(value)) { return Result::device_error; }
Result Core::write_u64 (const DeviceOffset UNUSED(device_offset),   u64 UNUSED(value)) { return Result::device_error; }
Result Core::write_u128(const DeviceOffset UNUSED(device_offset),  u128 UNUSED(value)) { return Result::device_error; }

Result Core::read(const DeviceOffset device_offset, size_t len, void* UNUSED(bytes)) const
{
    LOG_ERROR(LOG_INTERRUPT) << "address=" << device_offset << " len=" << len;
    return Result::device_error;
}

Result Core::write(const DeviceOffset device_offset, size_t len, const void* UNUSED(bytes))
{
    LOG_ERROR(LOG_INTERRUPT) << "address=" << device_offset << " len=" << len;
    return Result::device_error;
}

// Core as a device supports config read/write (IPI etc)
Result Core::read_config(const DeviceOffset device_offset, size_t len, void *bytes) const
{
    return read_config_raw(device_offset, &config, sizeof(config), len, bytes);
}

Result Core::write_config(const DeviceOffset device_offset, size_t len, const void *bytes)
{
    LOG_OUTPUT(LOG_INTERRUPT)
         << "CoreArray write: pid=" << pic.lid
         << " address=" << device_offset
         << " len=" << len << fmt::endl;

    const u64 offset = device_offset.get_offset();
    if (offset == offsetof(CoreConfigSpace, m_InterruptVector) && len == sizeof(config.m_InterruptVector))
    {
        u64 iv = *reinterpret_cast<const u64 *>(bytes);
        LOG_OUTPUT(LOG_INTERRUPT) << "iv=" << fmt::hex(iv) << fmt::endl;
        CHECK_RESULT(post_interrupt(Result::ConvertFromVector(iv)));
    }
    else if (offset == offsetof(CoreConfigSpace, m_TimeCmp) && len == sizeof(config.m_TimeCmp))
    {
        u64 timecmp = *reinterpret_cast<const u64 *>(bytes);
        LOG_OUTPUT(LOG_INTERRUPT) << "timecmp=" << fmt::hex(timecmp) << fmt::endl;
        config.m_TimeCmp = timecmp;
    } else {
        return Result::device_error;
    }

    return write_config_raw(device_offset, &config, sizeof(config), len, bytes);
}

void
Core::dump_config(const PhysAddress address, const DumpFormatter& out) const
{
    dump_config_raw(address, reinterpret_cast<const std::byte*>(&config), sizeof(config), out);
}

Result
Core::complex_operation(const DeviceOffset device_offset, size_t len, MemoryOperation& UNUSED(op))
{
    LOG_ERROR(LOG_PLATFORM) << "invalid atomic: " << device_offset << ' ' << len;
    return Result::device_error;
}

void
Core::ResetCodeCache(void)
{
    m_instruction_cache_tags.fill(0);
    // cache_data.fill(???);
}

Result
Core::post_interrupt(Result vector_index)
{
    if (IsStopped()) {
        // ignore interrupt broadcast
        return Result::ok();
    }
    LOG_DEBUG(LOG_INTERRUPT) << "vector_index=" << vector_index;
    return pic.post_interrupt(vector_index);
}

/***************************************************************************
* this function do processor startup.
***************************************************************************/
void
Core::reset(const u32 coreid)
{
    gpr.fill(GeneralRegister(U64C(0)));

    ip.set(0);
    int_ip.set(0);
    int_pip.set(0);

    fpu.set_control_word(0);
    cycle_counter = std::numeric_limits<u64>::max();

    backstore_pointer.set(0);
    backstore_bottom.set(0);
    backstore_top.set(0);
    stack_bottom.set(0);
    stack_top.set(0);
    process_env.set(0);
    thread_env.set(0);

    sc_ip.set(U64C(0xFFFFFFFF00000000));
    sc_stack_bottom.set(0);
    sc_stack_top.set(0);
    sc_backstore_bottom.set(0);
    sc_backstore_top.set(0);

    program_status.reset();
    int_program_status.reset();

    (void)page_table_ctrl.set(0);

    ResetCodeCache();

    int_vector_table.set(0);
    fault_cause.set(0);
    fault_address.set(0);

    pic.reset(coreid);
    backstore_ctrl.reset();

    time_match = 0;

    for (auto & x : ibr) {
        x.reset();
    }

    for (auto & x : dbr) {
        x.reset();
    }

    pm_runtime.reset();
    pm_sys_runtime.reset();
    pm_short_instruction.reset();
    pm_long_instruction.reset();
    pm_nop_instruction.reset();
    pm_nullified.reset();
    pm_shadowed_slot.reset();
    pm_register_spill.reset();
    pm_register_fill.reset();
    pm_l1i_cache_hit.reset();
    pm_l1i_cache_miss.reset();
    pm_l1d_cache_hit.reset();
    pm_l1d_cache_miss.reset();
    pm_code_tlb_hit.reset();
    pm_code_tlb_miss.reset();
    pm_data_tlb_hit.reset();
    pm_data_tlb_miss.reset();
    pm_backstore_tlb_hit.reset();
    pm_backstore_tlb_miss.reset();
    pm_unaligned_read.reset();
    pm_unaligned_write.reset();
    pm_fetched_bundle.reset();

    fpu.clear_flags();
    exc_state.reset();

    SetupDebugPlace(ip.get(), 0);
}

void
Core::SetupDebugPlace(u64 address, u32 rs)
{
    debug_ip = address;
    debug_restart_slot = rs;
    LOG_DEBUG(LOG_EXCEPTION | LOG_PREDICATION)
        << " ip=" << fmt::hex(debug_ip)
        << " rs=" << debug_restart_slot;
}

/***************************************************************************
* This function extend register frame
***************************************************************************/
Result
Core::AllocateFrame(AddressSpace& as, const u32 framesize)
{
    static_assert(max_stacked_framesize <= phys_stacked_regs);

    const u32 sof = framesize;
    if (unlikely(sof > max_stacked_framesize)) {
        LOG_ERROR(LOG_EXCEPTION)
            << "Invalid register frame: " << sof
            << " maximum " << max_stacked_framesize;

        return Result::illegal_instruction;
    }

    // if invalid+clean register group is less than created frame,
    // spill dirty registers to backing store
    while (!backstore_ctrl.CanAllocateFrame(sof)) {
        const u32 batch_granularity = RegisterStackControlRegister::BatchGranularity;
        if (backstore_pointer.get() + batch_granularity * sizeof(gpr[0]) > backstore_top.get()) {
            LOG_ERROR(LOG_CALLSTACK) << "backstore overflow: top=" << backstore_top << " base=" << backstore_pointer;
            return Result::general_protection;
        }
        const VirtAddress address(backstore_pointer.get());
        const u32 bod = backstore_ctrl.get_bod();
        const GeneralRegister *dirty = &gpr[base_rotate_regs + bod];
        assert(base_rotate_regs + bod + batch_granularity <= gpr.size());
        LOG_DEBUG(LOG_REGISTER_STACK)
            << "spill " << bod
            << " address=" << address
            << " regs:" << fmt::span<GeneralRegister>(dirty, batch_granularity);

        CHECK_RESULT_ADDRESS(*this, address,
            as.mmu_write_backing_store(*this, address, batch_granularity * sizeof(gpr[0]), dirty));

#if defined(DEBUG_BACKSTORE_STACK)
        for (size_t i = 0; i < batch_granularity; i++) {
            m_debug_backstore_stack.push_back(dirty[i]);
        }
#endif
        // commit changes
        backstore_pointer.set(backstore_pointer.get() + batch_granularity * sizeof(gpr[0]));
        backstore_ctrl.ShrinkDirtySection(batch_granularity);
        pm_register_spill.report_event(batch_granularity);
    }

    // setup new backstore_ctrl
    backstore_ctrl.AllocateFrame(sof);
    return Result::ok();
}

/***************************************************************************
* this function handle callx
***************************************************************************/
Result
Core::CallSubroutine(AddressSpace& as, const u32 preserve, GeneralRegister& retreg, u64 address)
{
    const u32 preservedFrameSize = preserve - base_rotate_regs;
    if (unlikely(preservedFrameSize % frame_base_alignment)) {
        LOG_ERROR(LOG_EXCEPTION)
            << "unaligned preserved frame size: " << preservedFrameSize;
        return Result::illegal_instruction;
    }
    if (unlikely(preservedFrameSize > backstore_ctrl.GetSizeOfFrame())) {
        LOG_ERROR(LOG_EXCEPTION)
            << "preserved size " << preservedFrameSize
            << " is bigger than frame size " << backstore_ctrl.GetSizeOfFrame();
        return Result::illegal_instruction;
    }

    const u32 outsize = backstore_ctrl.PreserveFrame(preservedFrameSize);

    const u32 future = program_status.future.get();
    u64 ret_addr = ip.get();

    const u32 projectedRestartingSlot = program_status.rs.get() + cmd.num_slots;
    LOG_DEBUG(LOG_CALLSTACK | LOG_PREDICATION)
        << "psr.rs=" << program_status.rs.get()
        << " projectedRestartingSlot=" << projectedRestartingSlot;

    assert(projectedRestartingSlot > 0);
    assert(projectedRestartingSlot <= slots_per_bundle);

    if (projectedRestartingSlot == slots_per_bundle) {
        // go to next bundle after return, no restarting slots
        ret_addr += sizeof(Bundle);
    } else {
        // stay in current bundle, skip restarting slots
        ret_addr |= projectedRestartingSlot;
    }

    // pack together return addresses & preserved frame size
    const u64 exc_ip = exc_state.get_exc_ip();
    const u64 exc_ip_offset = exc_ip ? (exc_ip - RoundToBundle(ret_addr)) >> log_bytes_per_bundle : 0;

    // check that exc_ip offset fit in bits_per_exc_ip_offset
    if (unlikely(exc_ip_offset != util::zext64(exc_ip_offset, bits_per_exc_ip_offset))) {
        LOG_ERROR(LOG_EXCEPTION)
            << "exc_ip-offset overflow:"
            << " ip=" << ip
            << " exc_ip=" << fmt::hex(exc_ip)
            << " exc_ip_offset=" << fmt::hex(exc_ip_offset);
        return Result::instruction_invalid_address;
    }

    LOG_DEBUG(LOG_CALLSTACK | LOG_PREDICATION)
        << " future=" << fmt::hex(future)
        << " exc_ip_offset=" << fmt::hex(exc_ip_offset)
        << " ret_addr=" << fmt::hex(ret_addr);

    link_info_t& link_info = retreg.scalar<link_info_t>();

    link_info.link_address         = ret_addr;
    link_info.preserved_frame_size = preservedFrameSize;
    link_info.out_size             = outsize;
    link_info.exc_ip_offset        = exc_ip_offset;
    link_info.future               = future;

    // now already jump
    LOG_DEBUG(LOG_EMULATOR)
        << "call address=" << fmt::hex(address)
        << " retaddr=" << fmt::hex(ret_addr)
        << " preservedFrameSize=" << preservedFrameSize
        << " outsize=" << outsize;

#if defined(DEBUG_LINK_INFO_STACK)
    m_debug_link_info_stack.emplace_back(ret_addr,
                                         r_static_reg(reg_sp).base(),
                                         r_static_reg(reg_fp).base());
#endif
    return ExecuteJump(as, RoundToBundle(address));
}

/***************************************************************************
* This function handle subroutine returns and register stack pop
***************************************************************************/
Result
Core::ReturnFromSubroutine(AddressSpace& as, const GeneralRegister link)
{
    // unpack link-info from link register
    const link_info_t& link_info = link.scalar<link_info_t>();

    const u64 retaddr            = link_info.link_address;
    const u32 preservedFrameSize = link_info.preserved_frame_size;
    const u32 outFrameSize       = link_info.out_size;
    const u32 future             = link_info.future;
    const u64 exc_ip_offset      = link_info.exc_ip_offset;

    // form 4 low bits only 2 is used for slot num, but all 4 are reserved
    const u32 restarting_slots = retaddr & util::makemask<u64>(4);
    if (restarting_slots >= slots_per_bundle) {
        LOG_ERROR(LOG_EXCEPTION)
            << "invalid restarting slot: " << restarting_slots;
        return Result::invalid_bundle_slot;
    }

    const u64 eretaddr = exc_ip_offset ? RoundToBundle(retaddr) + (exc_ip_offset << log_bytes_per_bundle) : 0;
    if (unlikely(exc_state.IsException())) {
        if (!eretaddr) {
            return Result::invalid_parameter;
        }
    }

#if 0
    if (unlikely(backstore_ctrl.GetSizeOfFrame() < framesize)) {
        LOG_ERROR(LOG_CALLSTACK)
            << "Invalid return frame size: " << framesize
            << " SizeOfFrame=" << backstore_ctrl.GetSizeOfFrame();

        return Result::invalid_parameter;
    }
#endif

    LOG_DEBUG(LOG_EMULATOR)
        << "return: retaddr=" << fmt::hex(retaddr)
        << " preservedFrameSize=" << preservedFrameSize
        << " outFrameSize=" << outFrameSize
        << " addr=" << fmt::hex(retaddr);

    if (unlikely(preservedFrameSize % frame_base_alignment)) {
        LOG_ERROR(LOG_EXCEPTION)
            << "unaligned preserved frame size: " << preservedFrameSize;
        return Result::invalid_parameter;
    }

    if (unlikely(preservedFrameSize + outFrameSize > max_stacked_framesize)) {
        LOG_ERROR(LOG_EXCEPTION)
            << "Invalid return frame size - too big full size: " << preservedFrameSize
            << '+' << outFrameSize
            << " maximum: " << max_stacked_framesize;

        return Result::invalid_parameter;
    }

    CHECK_RESULT(backstore_ctrl.ShrinkFrame(outFrameSize));

    // if dirty register group is less than restored frame, fill them from backing store
    while (!backstore_ctrl.CanRestoreFrame(preservedFrameSize)) {
        const u32 batch_granularity = RegisterStackControlRegister::BatchGranularity;
        if (backstore_pointer.get() < backstore_bottom.get() + batch_granularity * sizeof(gpr[0])) {
            LOG_ERROR(LOG_CALLSTACK) << "backstore underflow: bottom=" << backstore_bottom << " base=" << backstore_pointer;
            return Result::general_protection;
        }

        const VirtAddress address(backstore_pointer.get() - batch_granularity * sizeof(gpr[0]));
        const u32 entry = backstore_ctrl.GetFillEntry();
        assert(base_rotate_regs + entry + batch_granularity <= gpr.size());
        GeneralRegister * dirty = &gpr[base_rotate_regs + entry];
        CHECK_RESULT_ADDRESS(*this, address,
            as.mmu_read_backing_store(*this, address, batch_granularity * sizeof(gpr[0]), dirty));

#if defined(DEBUG_BACKSTORE_STACK)
        assert(m_debug_backstore_stack.size() >= batch_granularity);
        for (ssize_t i = batch_granularity - 1; i >= 0; i--) {
            GeneralRegister const expected = m_debug_backstore_stack.back();
            m_debug_backstore_stack.pop_back();
            if (expected != dirty[i]) {
                LOG_ERROR(LOG_REGISTER_STACK) << "debug_backstore_stack mismatch[" << i << "]:"
                    << " expected=" << expected
                    << " dirty=" << dirty[i];
                // return Result::invalid_parameter;
            }
        }
#endif
        LOG_DEBUG(LOG_REGISTER_STACK)
            << "rfill entry=" << entry
            << " address=" << address
            << " reg=" << fmt::span<GeneralRegister>(dirty, batch_granularity);

        // commit changes
        backstore_pointer.set(address.get_address());
        backstore_ctrl.EnhanceDirtySection(batch_granularity);
        pm_register_fill.report_event(batch_granularity);
    }

    backstore_ctrl.RestoreOnReturn(preservedFrameSize, outFrameSize);

    // no more exceptions
    // below is non-restartable part
    // rollback stack pointer

    // if there is an actual exception in progress:
    // return to eretaddr, with cleared future
    if (unlikely(exc_state.IsException())) {
        exc_state.set_exc_ip(eretaddr);
        return ExecuteJump(as, eretaddr);
    }

    exc_state.set_exc_ip(eretaddr);
    Result const ret = ExecuteJump(as, RoundToBundle(retaddr));

    // ExecuteJump clears future and restarting slot, so setup new later
    program_status.rs.set(restarting_slots);
    program_status.future.set(future);
    return ret;
}

#if defined(DEBUG_LINK_INFO_STACK)
Result
Core::CheckStackOnReturn(void)
{
    if (m_debug_link_info_stack.empty()) {
        LOG_ERROR(LOG_EXCEPTION) << "m_debug_link_info_stack is empty";
        return Result::invalid_parameter;
    }
    DebugLinkInfo const old_stack = m_debug_link_info_stack.back();
    m_debug_link_info_stack.pop_back();

    const u64 sp = r_static_reg(reg_sp).base();
    const u64 fp = r_static_reg(reg_fp).base();

    if (sp != old_stack.sp || fp != old_stack.fp || ip.get() != old_stack.ip) {
        LOG_ERROR(LOG_EXCEPTION) << "m_debug_link_info_stack invalid:"
            << " cur_sp=" << fmt::hex(sp) << " old_sp=" << fmt::hex(old_stack.sp)
            << " cur_fp=" << fmt::hex(fp) << " old_fp=" << fmt::hex(old_stack.fp)
            << " ret_ip=" << fmt::hex(ip) << " old_ip=" << fmt::hex(old_stack.ip);
        return Result::invalid_parameter;
    }
    return Result::ok();
}
#endif

/***************************************************************************
* this function read from special purpose register
***************************************************************************/
static bool availableForReadUserModeSpecialregister(ESpecialRegister regnum, bool UNUSED(write))
{
    switch (regnum) {
        case reg_ip:
        case reg_fpscr:
        case reg_exc_ip:
        case reg_exc_rip:
        case reg_exc_ctrl:
        case reg_process_env:
        case reg_thread_env:
            return true;
        default:
            return false;
    }
}

Result
Core::getSpecialRegister(ESpecialRegister regnum, GeneralRegister& out)
{
    if (unlikely(!program_status.IsKernelMode())) {
        if (!availableForReadUserModeSpecialregister(regnum, false)) {
            LOG_ERROR(LOG_EXCEPTION) << "read from privileged register: " << regnum;
            return Result::general_protection;
        }
    }

    switch (regnum) {
        case reg_ip:                   out = ip.get();                     return Result::ok();
        case reg_exc_ip:               out = exc_state.get_exc_ip();       return Result::ok();
        case reg_exc_rip:              out = exc_state.get_rip();          return Result::ok();
        case reg_fpscr:                out = fpu.get_control_word();       return Result::ok();
        case reg_backstore_ctrl:       out = backstore_ctrl.get();         return Result::ok();
        case reg_backstore_pointer:    out = backstore_pointer.get();      return Result::ok();
        case reg_backstore_bottom:     out = backstore_bottom.get();       return Result::ok();
        case reg_backstore_top:        out = backstore_top.get();          return Result::ok();
        case reg_stack_bottom:         out = stack_bottom.get();           return Result::ok();
        case reg_stack_top:            out = stack_top.get();              return Result::ok();
        case reg_exc_ctrl:             out = exc_state.GetContext();       return Result::ok();
        case reg_sc_ip:                out = sc_ip.get();                  return Result::ok();
        case reg_sc_backstore_bottom:  out = sc_backstore_bottom.get();    return Result::ok();
        case reg_sc_backstore_top:     out = sc_backstore_top.get();       return Result::ok();
        case reg_sc_stack_bottom:      out = sc_stack_bottom.get();        return Result::ok();
        case reg_sc_stack_top:         out = sc_stack_top.get();           return Result::ok();
        case reg_process_env:          out = process_env.get();            return Result::ok();
        case reg_thread_env:           out = thread_env.get();             return Result::ok();
        case reg_steady_counter:       out = steady_counter.get();         return Result::ok();
        case reg_cycle_counter:        out = cycle_counter;                return Result::ok();
        case reg_time_match:           out = time_match;                   return Result::ok();
        case reg_page_table_ctrl:      out = page_table_ctrl.get();        return Result::ok();
        case reg_program_status:       out = program_status.get();         return Result::ok();
        case reg_int_vector_table:     out = int_vector_table.get();       return Result::ok();
        case reg_int_ip:               out = int_ip.get();                 return Result::ok();
        case reg_fault_bundle:         out = fault_bundle.get();           return Result::ok();
        case reg_int_pip:              out = int_pip.get();                return Result::ok();
        case reg_fault_address:        out = fault_address.get();          return Result::ok();
        case reg_int_program_status:   out = int_program_status.get();     return Result::ok();
        case reg_fault_cause:          out = fault_cause.get_as_imm();     return Result::ok();

        case reg_pic_id:             out = pic.lid.get();                return Result::ok();
        case reg_pic_priority:       out = pic.priority.get();           return Result::ok();
        case reg_pic_priority_class: out = pic.priority_class.get();     return Result::ok();
        case reg_pic_status:         out = pic.status;                   return Result::ok();
        case reg_pic_ipi:            out = pic.ipi;                      return Result::ok();
        case reg_pic_self:           out = pic.self;                     return Result::ok();

        case reg_pic_local_cmci:     out = pic.local_cmci.get();      return Result::ok();
        case reg_pic_local_timer:    out = pic.local_timer.get();     return Result::ok();
        case reg_pic_local_thermal:  out = pic.local_thermal.get();   return Result::ok();
        case reg_pic_local_pmi:      out = pic.local_pmi.get();       return Result::ok();
        case reg_pic_local_error:    out = pic.local_error.get();     return Result::ok();
        case reg_pic_local_lint0:    out = pic.local_lint0.get();     return Result::ok();
        case reg_pic_local_lint1:    out = pic.local_lint1.get();     return Result::ok();

        case reg_pic_request_mask_0:     out = pic.irr[0].load();        return Result::ok();
        case reg_pic_request_mask_1:     out = pic.irr[1].load();        return Result::ok();
        case reg_pic_request_mask_2:     out = pic.irr[2].load();        return Result::ok();
        case reg_pic_request_mask_3:     out = pic.irr[3].load();        return Result::ok();

        case reg_pic_service_mask_0:     out = pic.in_service[0];               return Result::ok();
        case reg_pic_service_mask_1:     out = pic.in_service[1];               return Result::ok();
        case reg_pic_service_mask_2:     out = pic.in_service[2];               return Result::ok();
        case reg_pic_service_mask_3:     out = pic.in_service[3];               return Result::ok();

        case reg_pic_trigger_mode_0:     out = pic.trigger_mode[0];      return Result::ok();
        case reg_pic_trigger_mode_1:     out = pic.trigger_mode[1];      return Result::ok();
        case reg_pic_trigger_mode_2:     out = pic.trigger_mode[2];      return Result::ok();
        case reg_pic_trigger_mode_3:     out = pic.trigger_mode[3];      return Result::ok();

        case reg_pic_vector:       out = pic.read_vector();        return Result::ok();

        case reg_breakpoint_data_0: out = dbr[0].get(); return Result::ok();
        case reg_breakpoint_data_1: out = dbr[1].get(); return Result::ok();
        case reg_breakpoint_data_2: out = dbr[2].get(); return Result::ok();
        case reg_breakpoint_data_3: out = dbr[3].get(); return Result::ok();

        case reg_breakpoint_code_0: out = ibr[0].get(); return Result::ok();
        case reg_breakpoint_code_1: out = ibr[1].get(); return Result::ok();
        case reg_breakpoint_code_2: out = ibr[2].get(); return Result::ok();
        case reg_breakpoint_code_3: out = ibr[3].get(); return Result::ok();

        case reg_id_size:          out = id_size;             return Result::ok();
        case reg_id_version:       out = id_version;          return Result::ok();
        case reg_id_capabilities:  out = id_capabilities;     return Result::ok();
        case reg_id_perfmon_max:   out = id_perfmon_max;      return Result::ok();
        case reg_id_l1i:           out = id_l1_icache.get();  return Result::ok();
        case reg_id_l1d:           out = id_l1_dcache.get();  return Result::ok();
        case reg_id_l2d:           out = id_l2_dcache.get();  return Result::ok();
        case reg_id_l3d:           out = id_l3_dcache.get();  return Result::ok();
        case reg_id_l1_itlb:       out = id_l1_itlb.get();    return Result::ok();
        case reg_id_l1_dtlb:       out = id_l1_dtlb.get();    return Result::ok();
        case reg_id_l2_tlb:        out = id_l2_tlb.get();     return Result::ok();

        case reg_pm_runtime:              return pm_runtime.get(out);
        case reg_pm_sys_runtime:          return pm_sys_runtime.get(out);
        case reg_pm_fetched_bundle:       return pm_fetched_bundle.get(out);
        case reg_pm_short_instruction:    return pm_short_instruction.get(out);
        case reg_pm_long_instruction:     return pm_long_instruction.get(out);
        case reg_pm_nop_instruction:      return pm_nop_instruction.get(out);
        case reg_pm_nullified:            return pm_nullified.get(out);
        case reg_pm_shadowed_slot:        return pm_shadowed_slot.get(out);
        case reg_pm_register_spill:       return pm_register_spill.get(out);
        case reg_pm_register_fill:        return pm_register_fill.get(out);
        case reg_pm_l1i_cache_hit:        return pm_l1i_cache_hit.get(out);
        case reg_pm_l1i_cache_miss:       return pm_l1i_cache_miss.get(out);
        case reg_pm_l1d_cache_hit:        return pm_l1d_cache_hit.get(out);
        case reg_pm_l1d_cache_miss:       return pm_l1d_cache_miss.get(out);
        case reg_pm_code_tlb_hit:         return pm_code_tlb_hit.get(out);
        case reg_pm_code_tlb_miss:        return pm_code_tlb_miss.get(out);
        case reg_pm_data_tlb_hit:         return pm_data_tlb_hit.get(out);
        case reg_pm_data_tlb_miss:        return pm_data_tlb_miss.get(out);
        case reg_pm_backstore_tlb_hit:    return pm_backstore_tlb_hit.get(out);
        case reg_pm_backstore_tlb_miss:   return pm_backstore_tlb_miss.get(out);
        case reg_pm_unaligned_read:       return pm_unaligned_read.get(out);
        case reg_pm_unaligned_write:      return pm_unaligned_write.get(out);
    }

    LOG_ERROR(LOG_EXCEPTION) << "read from reserved special register: " << regnum;
    return Result::invalid_parameter;
}

/***************************************************************************
* this function write to special purpose register
***************************************************************************/
static bool availableForWriteUserModeSpecialregister(ESpecialRegister regnum, bool UNUSED(write))
{
    switch (regnum) {
        case reg_fpscr:
            return true;
        default:
            return false;
    }
}

Result
Core::setSpecialRegister(ESpecialRegister regnum, GeneralRegister value)
{
    if (unlikely(!program_status.IsKernelMode())) {
        if (!availableForWriteUserModeSpecialregister(regnum, true)) {
            LOG_ERROR(LOG_EXCEPTION) << "write to privileged register: " << regnum;
            return Result::general_protection;
        }
    }

    switch (regnum) {
        case reg_ip:
            LOG_ERROR(LOG_EXCEPTION) << "Can't write ip directly";
            return Result::illegal_instruction;

        case reg_exc_ip:
            if (RoundToBundle(value.base()) != value.base()) {
               LOG_ERROR(LOG_EXCEPTION) << "Invalid exc_ip write value: " << fmt::hex(value.base());
               return Result::invalid_parameter;
            }
            exc_state.set_exc_ip(value.base());
            return Result::ok();

        case reg_exc_rip:
            if (RoundToBundle(value.base()) != value.base()) {
               LOG_ERROR(LOG_EXCEPTION) << "Invalid exc_rip write value: " << fmt::hex(value.base());
               return Result::invalid_parameter;
            }
            exc_state.set_rip(value.base());
            return Result::ok();

        case reg_fpscr:
            if (fpu.set_control_word(value.base())) {
                return Result::ok();
            } else {
                LOG_ERROR(LOG_EXCEPTION) << "Invalid fpscr write value: " << fmt::hex(value.base());
                return Result::invalid_parameter;
            }

        case reg_exc_ctrl:             exc_state.SetContext(value.base());  return Result::ok();

        case reg_backstore_ctrl:       return backstore_ctrl.set(value.base());
        case reg_sc_ip:                return sc_ip.set(value);
        case reg_backstore_pointer:    return backstore_pointer.set(value);
        case reg_backstore_bottom:     return backstore_bottom.set(value);
        case reg_backstore_top:        return backstore_top.set(value);
        case reg_stack_bottom:         return stack_bottom.set(value);
        case reg_stack_top:            return stack_top.set(value);
        case reg_sc_backstore_bottom:  return sc_backstore_bottom.set(value);
        case reg_sc_backstore_top:     return sc_backstore_top.set(value);
        case reg_sc_stack_bottom:      return sc_stack_bottom.set(value);
        case reg_sc_stack_top:         return sc_stack_top.set(value);
        case reg_process_env:          return process_env.set(value);
        case reg_thread_env:           return thread_env.set(value);

        case reg_time_match:           time_match = value.base();           return Result::ok();
        case reg_cycle_counter:        cycle_counter = value.base();        return Result::ok();
        case reg_steady_counter:       steady_counter.set(value.base());    return Result::ok();

        case reg_page_table_ctrl:    return page_table_ctrl.set(value.base());
        case reg_program_status:     return program_status.set(value);
        case reg_int_program_status: return int_program_status.set(value);
        case reg_int_vector_table:   return int_vector_table.set(value);
        case reg_fault_address:      return fault_address.set(value);
        case reg_int_ip:             return int_ip.set(value);
        case reg_int_pip:            return int_pip.set(value);
        case reg_fault_cause:        return fault_cause.set(value);

        case reg_fault_bundle:
            fault_bundle = Bundle(value.scalar<u128>());
            return Result::ok();

        case reg_pic_id:             return pic.lid.set(value);
        case reg_pic_priority:       return pic.priority.set(value);
        case reg_pic_priority_class: return pic.priority_class.set(value);

        case reg_pic_status:         pic.status = value.scalar<u32>();     return Result::ok();
        case reg_pic_ipi:            pic.ipi    = value.scalar<u32>();     return Result::ok();
        case reg_pic_self:           pic.self   = value.scalar<u32>();     return Result::ok();

        case reg_pic_local_cmci:       return pic.local_cmci.set(value);
        case reg_pic_local_timer:      return pic.local_timer.set(value);
        case reg_pic_local_thermal:    return pic.local_thermal.set(value);
        case reg_pic_local_pmi:        return pic.local_pmi.set(value);
        case reg_pic_local_error:      return pic.local_error.set(value);
        case reg_pic_local_lint0:      return pic.local_lint0.set(value);
        case reg_pic_local_lint1:      return pic.local_lint1.set(value);

        case reg_pic_request_mask_0:
        case reg_pic_request_mask_1:
        case reg_pic_request_mask_2:
        case reg_pic_request_mask_3:
            LOG_ERROR(LOG_EXCEPTION) << "write to interrupt request mask registers";
            return Result::general_protection;

        case reg_pic_service_mask_0:
        case reg_pic_service_mask_1:
        case reg_pic_service_mask_2:
        case reg_pic_service_mask_3:
            LOG_ERROR(LOG_EXCEPTION) << "write to interrupt service mask register";
            return Result::general_protection;

        case reg_pic_trigger_mode_0:
        case reg_pic_trigger_mode_1:
        case reg_pic_trigger_mode_2:
        case reg_pic_trigger_mode_3:
            LOG_ERROR(LOG_EXCEPTION) << "write to interrupt trigger mode register";
            return Result::general_protection;

        case reg_pic_vector:
            pic.EndOfInterrupt(value.base());
            return Result::ok();

        case reg_breakpoint_data_0: return dbr[0].set(value);
        case reg_breakpoint_data_1: return dbr[1].set(value);
        case reg_breakpoint_data_2: return dbr[2].set(value);
        case reg_breakpoint_data_3: return dbr[3].set(value);

        case reg_breakpoint_code_0: return ibr[0].set(value);
        case reg_breakpoint_code_1: return ibr[1].set(value);
        case reg_breakpoint_code_2: return ibr[2].set(value);
        case reg_breakpoint_code_3: return ibr[3].set(value);

        case reg_id_size:
        case reg_id_version:
        case reg_id_capabilities:
        case reg_id_perfmon_max:
        case reg_id_l1i:
        case reg_id_l1d:
        case reg_id_l2d:
        case reg_id_l3d:
        case reg_id_l1_itlb:
        case reg_id_l1_dtlb:
        case reg_id_l2_tlb:
            LOG_ERROR(LOG_EXCEPTION) << "write to read-only cpu identification register: " << regnum;
            return Result::illegal_instruction;

        case reg_pm_runtime:              return pm_runtime.set(value);
        case reg_pm_sys_runtime:          return pm_sys_runtime.set(value);
        case reg_pm_fetched_bundle:       return pm_fetched_bundle.set(value);
        case reg_pm_short_instruction:    return pm_short_instruction.set(value);
        case reg_pm_long_instruction:     return pm_long_instruction.set(value);
        case reg_pm_nop_instruction:      return pm_nop_instruction.set(value);
        case reg_pm_nullified:            return pm_nullified.set(value);
        case reg_pm_shadowed_slot:        return pm_shadowed_slot.set(value);
        case reg_pm_register_spill:       return pm_register_spill.set(value);
        case reg_pm_register_fill:        return pm_register_fill.set(value);
        case reg_pm_l1i_cache_hit:        return pm_l1i_cache_hit.set(value);
        case reg_pm_l1i_cache_miss:       return pm_l1i_cache_miss.set(value);
        case reg_pm_l1d_cache_hit:        return pm_l1d_cache_hit.set(value);
        case reg_pm_l1d_cache_miss:       return pm_l1d_cache_miss.set(value);
        case reg_pm_code_tlb_hit:         return pm_code_tlb_hit.set(value);
        case reg_pm_code_tlb_miss:        return pm_code_tlb_miss.set(value);
        case reg_pm_data_tlb_hit:         return pm_data_tlb_hit.set(value);
        case reg_pm_data_tlb_miss:        return pm_data_tlb_miss.set(value);
        case reg_pm_backstore_tlb_hit:    return pm_backstore_tlb_hit.set(value);
        case reg_pm_backstore_tlb_miss:   return pm_backstore_tlb_miss.set(value);
        case reg_pm_unaligned_read:       return pm_unaligned_read.set(value);
        case reg_pm_unaligned_write:      return pm_unaligned_write.set(value);
    }

    LOG_ERROR(LOG_EXCEPTION) << "write to reserved special register: " << regnum;
    return Result::invalid_parameter;
}

template<ESpecialRegister reg>
Result FixedCounter::dump(std::ostream& out, const Core& core) const
{
    if constexpr (reg == reg_pm_runtime || reg == reg_pm_sys_runtime) {
        if (core.getConfigFlags() & CONFIG_TIMING) {
            out << fmt::hex(m_count);
            const u64 summary =  core.GetPerfInsn();
            const double mips = 1.0e-6 * summary; // from instructions to mips
            const double runtime = 1.0e-9 * m_count; // from nanoseconds to seconds

            out << ' ' << std::fixed << std::setprecision(6) << runtime << " sec.";

            if constexpr (reg == reg_pm_runtime) {
                if (runtime > 0.001) {
                    out << ' ' << (mips / runtime) << " mips";
                } else {
                    out << " time too short, performance not defined";
                }
            }
        } else {
            out << fmt::hex(U64C(0)) << " timing disabled";
        }
    }
    else if constexpr (reg == reg_pm_short_instruction
                    || reg == reg_pm_long_instruction
                    || reg == reg_pm_nop_instruction
                    || reg == reg_pm_nullified
                    || reg == reg_pm_shadowed_slot)
    {
        const double percent = 100.0 / core.GetPerfInsn();
        out << fmt::hex(m_count) << ' ' << m_count << " (" << (percent * m_count) << "% from " << core.GetPerfInsn() << ")";
    } else {
        out << fmt::hex(m_count) << ' ' << m_count;
    }
    return Result::ok();
}

Result
Core::OutputSpecialRegister(std::ostream& out, const ESpecialRegister regnum) const
{
    switch (regnum) {
        case reg_ip:                   return ip.dump(out);
        case reg_exc_ip:               out << fmt::hex(exc_state.get_exc_ip()); return Result::ok();
        case reg_exc_rip:              out << fmt::hex(exc_state.get_rip());    return Result::ok();
        case reg_exc_ctrl:             out << fmt::hex(exc_state.GetContext()); return Result::ok();

        case reg_sc_ip:                return sc_ip.dump(out);
        case reg_backstore_pointer:    return backstore_pointer.dump(out);
        case reg_backstore_bottom:     return backstore_bottom.dump(out);
        case reg_backstore_top:        return backstore_top.dump(out);
        case reg_stack_bottom:         return stack_bottom.dump(out);
        case reg_stack_top:            return stack_top.dump(out);
        case reg_sc_backstore_bottom:  return sc_backstore_bottom.dump(out);
        case reg_sc_backstore_top:     return sc_backstore_top.dump(out);
        case reg_sc_stack_bottom:      return sc_stack_bottom.dump(out);
        case reg_sc_stack_top:         return sc_stack_top.dump(out);
        case reg_process_env:          return process_env.dump(out);
        case reg_thread_env:           return thread_env.dump(out);
        case reg_int_ip:               return int_ip.dump(out);
        case reg_int_pip:              return int_pip.dump(out);
        case reg_int_vector_table:     return int_vector_table.dump(out);
        case reg_fault_address:        return fault_address.dump(out);

        case reg_steady_counter:       out << steady_counter;                   return Result::ok();
        case reg_cycle_counter:        out << fmt::hex(cycle_counter);          return Result::ok();
        case reg_time_match:           out << fmt::hex(time_match);             return Result::ok();
        case reg_fault_bundle:         out << fault_bundle;                     return Result::ok();
        case reg_fault_cause:          out << fault_cause;                      return Result::ok();
        case reg_fpscr:                out << fpu;                              return Result::ok();
        case reg_backstore_ctrl:       out << backstore_ctrl;                   return Result::ok();
        case reg_program_status:       out << program_status;                   return Result::ok();
        case reg_int_program_status:   out << int_program_status;               return Result::ok();
        case reg_page_table_ctrl:      out << page_table_ctrl;                  return Result::ok();

        case reg_pic_priority:        return pic.priority.dump(out);
        case reg_pic_priority_class:  return pic.priority_class.dump(out);

        case reg_pic_status:        out << fmt::hex<u64>(pic.status);       return Result::ok();
        case reg_pic_ipi:           out << fmt::hex<u64>(pic.ipi);          return Result::ok();
        case reg_pic_self:          out << fmt::hex<u64>(pic.self);     return Result::ok();

        case reg_pic_local_cmci:        out << pic.local_cmci;     return Result::ok();
        case reg_pic_local_timer:       out << pic.local_timer;    return Result::ok();
        case reg_pic_local_thermal:     out << pic.local_thermal;  return Result::ok();
        case reg_pic_local_pmi:         out << pic.local_pmi;      return Result::ok();
        case reg_pic_local_error:       out << pic.local_error;    return Result::ok();
        case reg_pic_local_lint0:       out << pic.local_lint0;    return Result::ok();
        case reg_pic_local_lint1:       out << pic.local_lint1;    return Result::ok();

        case reg_pic_id:     return pic.lid.dump(out);

        case reg_pic_request_mask_0:    out << fmt::hex(pic.irr[0].load());    return Result::ok();
        case reg_pic_request_mask_1:    out << fmt::hex(pic.irr[1].load());    return Result::ok();
        case reg_pic_request_mask_2:    out << fmt::hex(pic.irr[2].load());    return Result::ok();
        case reg_pic_request_mask_3:    out << fmt::hex(pic.irr[3].load());    return Result::ok();

        case reg_pic_service_mask_0:    out << fmt::hex(pic.in_service[0]);    return Result::ok();
        case reg_pic_service_mask_1:    out << fmt::hex(pic.in_service[1]);    return Result::ok();
        case reg_pic_service_mask_2:    out << fmt::hex(pic.in_service[2]);    return Result::ok();
        case reg_pic_service_mask_3:    out << fmt::hex(pic.in_service[3]);    return Result::ok();

        case reg_pic_trigger_mode_0:    out << fmt::hex(pic.trigger_mode[0]);    return Result::ok();
        case reg_pic_trigger_mode_1:    out << fmt::hex(pic.trigger_mode[1]);    return Result::ok();
        case reg_pic_trigger_mode_2:    out << fmt::hex(pic.trigger_mode[2]);    return Result::ok();
        case reg_pic_trigger_mode_3:    out << fmt::hex(pic.trigger_mode[3]);    return Result::ok();

        case reg_pic_vector: out << fmt::hex(u64(0)); return Result::ok();

        case reg_breakpoint_data_0: return dbr[0].dump<0>(out);
        case reg_breakpoint_data_1: return dbr[1].dump<1>(out);
        case reg_breakpoint_data_2: return dbr[2].dump<2>(out);
        case reg_breakpoint_data_3: return dbr[3].dump<3>(out);

        case reg_breakpoint_code_0: return ibr[0].dump<0>(out);
        case reg_breakpoint_code_1: return ibr[1].dump<1>(out);
        case reg_breakpoint_code_2: return ibr[2].dump<2>(out);
        case reg_breakpoint_code_3: return ibr[3].dump<3>(out);

        case reg_id_size:          out << fmt::hex(id_size) << " size=" << id_size;           return Result::ok();
        case reg_id_version:       out << fmt::hex(id_version) << " version=" << id_version;  return Result::ok();
        case reg_id_capabilities:  out << fmt::hex(id_capabilities);   return Result::ok();
        case reg_id_perfmon_max:   out << fmt::hex(id_perfmon_max) << " perfmonsize=" << id_perfmon_max;    return Result::ok();
        case reg_id_l1i:           out << id_l1_icache;                return Result::ok();
        case reg_id_l1d:           out << id_l1_dcache;                return Result::ok();
        case reg_id_l2d:           out << id_l2_dcache;                return Result::ok();
        case reg_id_l3d:           out << id_l3_dcache;                return Result::ok();
        case reg_id_l1_itlb:       out << id_l1_itlb;                  return Result::ok();
        case reg_id_l1_dtlb:       out << id_l1_dtlb;                  return Result::ok();
        case reg_id_l2_tlb:        out << id_l2_tlb;                   return Result::ok();

        case reg_pm_runtime:             return pm_runtime.dump<reg_pm_runtime>(out, *this);
        case reg_pm_sys_runtime:         return pm_sys_runtime.dump<reg_pm_sys_runtime>(out, *this);
        case reg_pm_short_instruction:   return pm_short_instruction.dump<reg_pm_short_instruction>(out, *this);
        case reg_pm_long_instruction:    return pm_long_instruction.dump<reg_pm_long_instruction>(out, *this);
        case reg_pm_nop_instruction:     return pm_nop_instruction.dump<reg_pm_nop_instruction>(out, *this);
        case reg_pm_nullified:           return pm_nullified.dump<reg_pm_nullified>(out, *this);
        case reg_pm_shadowed_slot:       return pm_shadowed_slot.dump<reg_pm_shadowed_slot>(out, *this);
        case reg_pm_fetched_bundle:      return pm_fetched_bundle.dump<reg_pm_fetched_bundle>(out, *this);
        case reg_pm_register_spill:      return pm_register_spill.dump<reg_pm_register_spill>(out, *this);
        case reg_pm_register_fill:       return pm_register_fill.dump<reg_pm_register_spill>(out, *this);
        case reg_pm_l1i_cache_hit:       return pm_l1i_cache_hit.dump<reg_pm_l1i_cache_hit>(out, *this);
        case reg_pm_l1i_cache_miss:      return pm_l1i_cache_miss.dump<reg_pm_l1i_cache_miss>(out, *this);
        case reg_pm_l1d_cache_hit:       return pm_l1d_cache_hit.dump<reg_pm_l1d_cache_hit>(out, *this);
        case reg_pm_l1d_cache_miss:      return pm_l1d_cache_miss.dump<reg_pm_l1d_cache_miss>(out, *this);
        case reg_pm_code_tlb_hit:        return pm_code_tlb_hit.dump<reg_pm_code_tlb_hit>(out, *this);
        case reg_pm_code_tlb_miss:       return pm_code_tlb_miss.dump<reg_pm_code_tlb_miss>(out, *this);
        case reg_pm_data_tlb_hit:        return pm_data_tlb_hit.dump<reg_pm_data_tlb_hit>(out, *this);
        case reg_pm_data_tlb_miss:       return pm_data_tlb_miss.dump<reg_pm_data_tlb_miss>(out, *this);
        case reg_pm_backstore_tlb_hit:   return pm_backstore_tlb_hit.dump<reg_pm_backstore_tlb_hit>(out, *this);
        case reg_pm_backstore_tlb_miss:  return pm_backstore_tlb_miss.dump<reg_pm_backstore_tlb_miss>(out, *this);
        case reg_pm_unaligned_read:      return pm_unaligned_read.dump<reg_pm_unaligned_read>(out, *this);
        case reg_pm_unaligned_write:     return pm_unaligned_write.dump<reg_pm_unaligned_write>(out, *this);
    }

    LOG_ERROR(LOG_EXCEPTION) << "reserved special register number " << regnum;
    return Result::illegal_instruction;
}

/***************************************************************************
* this function print processor state
***************************************************************************/
static void DumpGpr(GeneralRegister gpr, const std::string_view name, const DumpFormatter& out, bool first, bool last)
{
    const int name_width = 5;
    const bool html = out.is_html();

    if (html) {
        if (first) {
            out << "<tr>";
        }
        out << "<td>";
    } else {
        out << std::right << std::setfill(' ') << std::setw(name_width);
    }

    out << name;

    if (html) {
        out << "</td><td><span class=\"dump\">";
    } else {
        out << std::left << ' ';
    }

    out << gpr;

    if (html) {
        out << "</span></td>";
        if (last) {
            out << "</tr>\n";
        }
    } else {
        if (last) {
            out << fmt::endl;
        }
    }
}

void
Core::dump_state(const DumpFormatter& out) const
{
    bool const html = out.is_html();

    if (html) {
        out << "\n<table><caption>special registers</caption>\n"
               "<thead><tr>"
               "<th>name</th><th>value</th>"
               "</tr></thead><tbody>\n";
    } else {
        out << "special registers:\n";
    }

    size_t len = 0;
    for (const ESpecialRegister reg : EnumHelper<ESpecialRegister>::range()) {
        len = std::max(len, EnumHelper<ESpecialRegister>::name(reg).size());
    }
    len += 1;

    for(const ESpecialRegister reg : EnumHelper<ESpecialRegister>::range()) {
        if (html) {
            out << "<tr><td>";
        } else {
            out << std::left << std::setfill(' ') << std::setw(len);
        }
        out << EnumHelper<ESpecialRegister>::name(reg);
        if (html) {
            out  << "</td><td><span class=\"dump\">";
            (void)OutputSpecialRegister(out.get_stream(), reg);
            out << "</span></td></tr>\n";
        } else {
            (void)OutputSpecialRegister(out.get_stream(), reg);
            out << fmt::endl;
        }
    }

    if (html) {
        out << "</tbody></table>\n";
    }

    const u32 mask = html ? 1 : 3;

    if (html) {
        out << "\n<table><caption>general registers</caption><thead><tr>";
        for (u32 i = 0; i <= mask; i++) {
            out << "<th>name</th><th>value</th>";
        }
        out << "</tr></thead><tbody>\n";
    } else {
        out << "\ngeneral registers:\n";
    }

    for (u32 i = base_rotate_regs; i < base_rotate_regs + phys_stacked_regs; i++) {
        const u32 n = backstore_ctrl.rotate(i);
        const std::string_view name = i < base_rotate_regs + max_stacked_framesize
            ? EnumHelper<EGeneralRegister>::name(static_cast<EGeneralRegister>(i))
            : std::string_view("---");
        DumpGpr(gpr[n], name, out, (i & mask) == 0, (i & mask) == mask);
    }

    for (u32 i = base_static_regs; i < base_static_regs + num_static_regs; i++) {
        const u32 n = backstore_ctrl.RegStaticToPhys(i);
        DumpGpr(gpr[n], EnumHelper<EGeneralRegister>::name(static_cast<EGeneralRegister>(i)), out, (i & mask) == 0, (i & mask) == mask);
    }

    if (html) {
        out << "</tbody></table>";
    }
    out << '\n';
}

void
Core::dump_mapping(const PhysMemoryMapping& UNUSED(mapping), const DumpFormatter& UNUSED(out)) const
{
}

static const std::array<EInstructionFormat, INSTRUCTION_LIST_SIZE> instr_format = {
#define X(name, code, subset, format, descr) inst_fmt_##format,
    DECLARE_INSN_TABLE(X)
#undef X
};

static const std::array<util::default_initializer<
    Result (*)(Core& core, AddressSpace& as), &Core::insn_illegal>, INSTRUCTION_LIST_SIZE> instr_table = {
#define X(name, code, subset, format, descr) \
    util::default_initializer<Result (*)(Core& core, AddressSpace& as), &Core::insn_illegal>(&Core::insn_##name),
    DECLARE_INSN_TABLE(X)
#undef X
};

#define DO_INSN return instr_table[insn](core, as)

Result Core::trigger_register_fault(u32 rnum) const
{
    LOG_ERROR(LOG_REGISTER_ROTATION | LOG_EXCEPTION)
        << "rotate reg: " << rnum
        << " SizeOfFrame=" << backstore_ctrl.GetSizeOfFrame();
    return Result::register_window_protection;
}

DEFINE_INSN_FMT_IMPLEMENTATION(ldi)
{
    STATIC_ROTATE_REG(a)
    core.cmd.imm = cmd.get_ldi();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(call)
{
    STATIC_ROTATE_REG(a)
    core.cmd.imm = cmd.GetJumpDisplacement();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(memrel)
{
    STATIC_ROTATE_REG(a)
    core.cmd.imm = cmd.GetForwardBranch();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(write)
{
    core.cmd.imm = cmd.GetForwardBranch();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(jmp)
{
    core.cmd.imm = cmd.GetJumpDisplacement();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(nop)
{
    core.cmd.imm = cmd.get_ldi();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(cache_simm)
{
    STATIC_ROTATE_REG(b)
    core.cmd.imm = cmd.get_bin_simm();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(loop)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    core.cmd.imm = cmd.GetLoopDisplacement();
    core.cmd.brc_imm = 1 + cmd.GetLoopStride();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(bin_simm)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    core.cmd.imm = cmd.get_bin_simm();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(bin_uimm)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    core.cmd.imm = cmd.get_bin_uimm();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(mid_bin_simm)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    core.cmd.imm = cmd.get_mid_bin_simm();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(mid_bin_uimm)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    core.cmd.imm = cmd.get_mid_bin_uimm();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(br_eh)
{
    STATIC_ROTATE_REG(b)
    core.cmd.imm = cmd.GetBranchDisplacement();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(br_rr)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    core.cmd.imm = cmd.GetBranchDisplacement();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(br_rs)
{
    STATIC_ROTATE_REG(a)
    core.cmd.rb = cmd.get_shamt_b();
    core.cmd.imm = cmd.GetBranchDisplacement();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(br_simm)
{
    STATIC_ROTATE_REG(a)
    core.cmd.brc_imm = cmd.get_brc_simm();
    core.cmd.imm = cmd.GetBranchDisplacement();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(br_uimm)
{
    STATIC_ROTATE_REG(a)
    core.cmd.brc_imm = cmd.get_brc_uimm();
    core.cmd.imm = cmd.GetBranchDisplacement();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(nul_simm)
{
    STATIC_ROTATE_REG(a)
    core.cmd.brc_imm = cmd.get_brc_simm();
    core.cmd.dist_yes = cmd.get_nullify_yes();
    core.cmd.dist_no  = cmd.get_nullify_not();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(nul_uimm)
{
    STATIC_ROTATE_REG(a)
    core.cmd.brc_imm = cmd.get_brc_uimm();
    core.cmd.dist_yes = cmd.get_nullify_yes();
    core.cmd.dist_no  = cmd.get_nullify_not();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(nul_rs)
{
    STATIC_ROTATE_REG(a)
    core.cmd.rb = cmd.get_shamt_b();
    core.cmd.dist_yes = cmd.get_nullify_yes();
    core.cmd.dist_no  = cmd.get_nullify_not();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(nul_rr)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    core.cmd.dist_yes = cmd.get_nullify_yes();
    core.cmd.dist_no  = cmd.get_nullify_not();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r4)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    STATIC_ROTATE_REG(d)
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r3s1)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    core.cmd.rd = cmd.get_shamt_d();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r2s2)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    core.cmd.rc = cmd.get_shamt_c();
    core.cmd.rd = cmd.get_shamt_d();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r3s2)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    core.cmd.rd = cmd.get_shamt_d();
    core.cmd.re = cmd.get_shamt_e();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(gmemx)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    core.cmd.scale = cmd.GetIndexedScale();
    core.cmd.imm   = cmd.GetIndexedDisplacement();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r3scale)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    core.cmd.scale = cmd.GetIndexedScale();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(RbcScale)
{
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    core.cmd.scale = cmd.GetIndexedScale();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(Rbc)
{
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(alloc)
{
    core.cmd.rb = cmd.rb();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(allocsp)
{
    core.cmd.rb = cmd.rb();
    core.cmd.imm = cmd.get_bin_uimm();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(retf)
{
    core.cmd.imm = cmd.get_bin_uimm();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r3)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r2s1)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    core.cmd.rc = cmd.get_shamt_c();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r2)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r2rm)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    CHECK_RESULT(core.GetRoundingMode(cmd.GetRoundingMode(), core.cmd.rm));
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r3rm)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    CHECK_RESULT(core.GetRoundingMode(cmd.GetRoundingMode(), core.cmd.rm));
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r4rm)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    STATIC_ROTATE_REG(d)
    CHECK_RESULT(core.GetRoundingMode(cmd.GetRoundingMode(), core.cmd.rm));
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(fence)
{
    CHECK_RESULT(core.GetMemoryOrdering(cmd.GetMemoryOrdering(), core.cmd.memory_order));
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r2mo)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    CHECK_RESULT(core.GetMemoryOrdering(cmd.GetMemoryOrdering(), core.cmd.memory_order));
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r3mo)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    CHECK_RESULT(core.GetMemoryOrdering(cmd.GetMemoryOrdering(), core.cmd.memory_order));
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(r4mo)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    STATIC_ROTATE_REG(c)
    STATIC_ROTATE_REG(d)
    CHECK_RESULT(core.GetMemoryOrdering(cmd.GetMemoryOrdering(), core.cmd.memory_order));
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(fpclass)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    core.cmd.imm = cmd.GetFpClassifyMask();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(gmemu)
{
    STATIC_ROTATE_REG(a)
    STATIC_ROTATE_REG(b)
    core.cmd.imm = cmd.GetUpdateStride();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(int)
{
    STATIC_ROTATE_REG(b)
    core.cmd.imm = cmd.GetUpdateStride();
    DO_INSN;
}

DEFINE_INSN_FMT_IMPLEMENTATION(noargs)
{
    UNREFERENCED_PARAMETER(cmd);
    DO_INSN;
}

template<typename CMD>
void Core::report_fault(AddressSpace& as, const CMD instruction, Result result) const
{
    //util::cout_streamer streamer;
    //std::ostream& stream = streamer.stream();
    LOG_ERROR(LOG_EMULATOR) << "exception " << result //LOG_ERROR(LOG_EMULATOR)
       << fmt::endl
       << " core=" << pic.lid
       << " ip=" << ip
       << " fault_address=" << fault_address
       << fmt::endl
       << " cmd=" << instruction
       << ": " << InstructionDisassembler<CMD>(as.get_decoder(), instruction, ip.get())
       << fmt::endl
       << " psr=" << program_status
       << fmt::endl;

    LOG_OUTPUT(LOG_LOADER) << result
        << " core=" << pic.lid
        << " ip=" << ip << " " << as.get_decoder().get_address_info(ip.get())
        << " psr=" << program_status
        << " cmd=" << instruction
        << ": " << InstructionDisassembler<CMD>(as.get_decoder(), instruction, ip.get()) << std::endl;

    // as.dump(stream);
}

Result Core::Raise(Result result)
{
#if defined(DEBUG_LINK_INFO_STACK)
        WITH_DEBUG(LOG_EXCEPTION) {
            while (!m_debug_link_info_stack.empty()) {
                const DebugLinkInfo item = m_debug_link_info_stack.back();
                m_debug_link_info_stack.pop_back();
                dbgs() << "stack:"
                   << " sp=" << fmt::hex(item.sp)
                   << " fp=" << fmt::hex(item.fp)
                   << " ip=" << as.get_decoder().get_address_info(item.ip)
                   << std::endl;
            }
        }
#endif

    LOG_DEBUG(LOG_EXCEPTION) << (result.IsFault() ? "fault" : "trap")
                             << ": iv=" << result
                             << " psr.rs=" << program_status.rs.get();

    if (result.IsFault()) {
        // Don't retire instruction
    } else {
        assert(result.IsTrap());
        // Retire instruction
        program_status.rs.extend(cmd.num_slots);
        if (program_status.rs.get() == slots_per_bundle) {
            ip.set(ip.get() + sizeof(Bundle));
            program_status.rs.clear();
        }
    }

    SetupDebugPlace(ip.get(), program_status.rs.get());

    LOG_DEBUG(LOG_EMULATOR)
        << "\nevent: ip=" << ip
        << " int_pip=" << int_pip
        << " result=" << result << fmt::endl
        << "psr=" << program_status << fmt::endl;

    const u32 code = result.GetVector();

    // interruptions are disabled but interruption occurs
    //if( program_status.IsInterruptDisabled() )
    //{
    //    out << "machine abort: ip=" << ip << fmt::endl;
    //    return Result::double_fault;
    //}

    // check if interruption collection possible and save program state
    //if( program_status.is_interrupt_collection_enabled() )
    //{
    //    program_status.disable_interrupt_collection();
        int_program_status = program_status;
        int_ip.set(ip.get());
        fault_cause.vector = code;
    //} else {
    //    LOG_ERROR(LOG_EMULATOR) << "red state: ip=" << ip;
    //    return Result::double_fault;
    //}

    // compute entry into interruption vector table
    // TODO
    // ExecuteJump(int_vector_table_address | (u64(code) << bits_per_vector_handler));

    return result;
}

template<typename CMD> ALWAYS_INLINE Result
Core::ExecuteInstruction(AddressSpace& as, const CMD instruction)
{
    static const instr_fmt_handler<CMD> inst_fmt_table[inst_fmt_last] = {
#define INSTRUCTION_FORMAT_HANDLER_X(name, extname, descr, format, txt) instr_fmt_handler_##name<CMD>,
        DECLARE_INSTRUCTION_FORMATS(INSTRUCTION_FORMAT_HANDLER_X)
    };

    if (unlikely(0 == (cycle_counter--))) {
        LOG_CRIT(LOG_ALWAYS) << "instruction limit exceed (cycle_counter)";
        return Result::instruction_limit;
    }

    const bool is_nullified = program_status.future.pop();
    LOG_DEBUG(LOG_INSN_TRACE)
        << "psr.rs=" << program_status.rs.get()
        << (is_nullified ? " nul" : "    ")
        << ' ' << instruction
        << ' ' << InstructionDisassembler<CMD>(as.get_decoder(), instruction, ip.get());

    countInstructionType(instruction);

    Result result = Result::ok();
    cmd.num_slots = CMD::SlotsNum;

    if (unlikely(is_nullified)) {
        LOG_DEBUG(LOG_PREDICATION) << "nullified " << instruction;
        pm_nullified.report_event();
    } else {
        const EInstructionID id = instruction.decode();
        m_instructionStatisticCollector.count(id);
        result = inst_fmt_table[instr_format[id]](*this, as, id, instruction);
    }

    LOG_DEBUG(LOG_DECODER) << "result=" << result;

    if (likely(result.success())) {  // continue or jump

        // check if we have async interrupt
        if (unlikely(pic.IsInterruptRequest())) {
            const u32 vector = pic.read_vector();
            LOG_DEBUG(LOG_EMULATOR)
                << "vector=" << vector
                << " core=" << pic.lid
                << " ip=" << ip
                << " psr=" << program_status
                << " cmd=" << instruction
                << ": " << InstructionDisassembler<CMD>(as.get_decoder(), instruction, ip.get());

            return Raise(Result::ConvertFromVector(vector));
        }

        if (likely(result.continuable())) {
            program_status.rs.extend(CMD::SlotsNum);
        }

        return result;

    } else { // !result.success()

        if (result != Result::halt) {
            report_fault<CMD>(as, instruction, result);
        }

        result = Raise(result);
    }

    return result;
}

/***************************************************************************
* this function execute one bundle
***************************************************************************/
ALWAYS_INLINE
Result
Core::ExecuteBundle(AddressSpace& as, const Bundle bundle)
{
    const u32 restarting_slot = program_status.rs.get();

    LOG_DEBUG(LOG_INSN_TRACE)
        << "bundle: " << bundle
        << " restarting_slot=" << restarting_slot
        << " ip=" << as.get_decoder().get_address_info(ip.get());

    pm_shadowed_slot.report_event(restarting_slot);

    if (unlikely(m_config_flags & CONFIG_PROFILE)) {
        m_profile[ip.get()]++;
    }

    pm_fetched_bundle.report_event();
    int_pip.set(ip.get());

    Result result;
    const EBundleTemplate bundle_template = bundle.getTemplate();
#define CASE_X(SLOT_NUM, TEMPLATE) ((SLOT_NUM) * 4 + static_cast<u32>(TEMPLATE))

    switch (CASE_X(restarting_slot, bundle_template)) {
        case CASE_X(0, EBundleTemplate::bundle_sss):
            LOG_DEBUG(LOG_DECODER) << "sss: " << bundle;
            result = ExecuteInstruction(as, bundle.s0());
            if (unlikely(!result.continuable())) break;
            [[fallthrough]];

        case CASE_X(1, EBundleTemplate::bundle_sss):
            result = ExecuteInstruction(as, bundle.s1());
            if (unlikely(!result.continuable())) break;
            [[fallthrough]];

        case CASE_X(2, EBundleTemplate::bundle_sss):
            result = ExecuteInstruction(as, bundle.s2());
            break;

        case CASE_X(0, EBundleTemplate::bundle_sll):
            LOG_DEBUG(LOG_DECODER) << "sll: " << bundle;
            result = ExecuteInstruction(as, bundle.s0());
            if (unlikely(!result.continuable())) break;
            [[fallthrough]];

        case CASE_X(1, EBundleTemplate::bundle_sll):
            result = ExecuteInstruction(as, bundle.l1());
            break;

        case CASE_X(0, EBundleTemplate::bundle_lls):
            LOG_DEBUG(LOG_DECODER) << "lls: " << bundle;
            result = ExecuteInstruction(as, bundle.l0());
            if (unlikely(!result.continuable())) break;
            [[fallthrough]];

        case CASE_X(2, EBundleTemplate::bundle_lls):
            result = ExecuteInstruction(as, bundle.s2());
            break;

        case CASE_X(2, EBundleTemplate::bundle_sll):
            LOG_ERROR(LOG_EXCEPTION) << "attempt to return into middle of long instruction (SLL)";
            result = Result::invalid_bundle_slot;
            break;

        case CASE_X(1, EBundleTemplate::bundle_lls):
            LOG_ERROR(LOG_EXCEPTION) << "attempt to return into middle of long instruction (LLS)";
            result = Result::invalid_bundle_slot;
            break;

        case CASE_X(0, EBundleTemplate::bundle_lll):
        case CASE_X(1, EBundleTemplate::bundle_lll):
        case CASE_X(2, EBundleTemplate::bundle_lll):
            LOG_ERROR(LOG_EXCEPTION) << "invalid bundle template";
            result = Result::illegal_bundle_template;
            break;

        case CASE_X(3, EBundleTemplate::bundle_sss):
        case CASE_X(3, EBundleTemplate::bundle_sll):
        case CASE_X(3, EBundleTemplate::bundle_lls):
        case CASE_X(3, EBundleTemplate::bundle_lll):
        default:
            LOG_ERROR(LOG_EXCEPTION) << "invalid restarting slot";
            result = Result::invalid_bundle_slot;
            break;
    }

    if (likely(result.continuable())) {
        assert(program_status.rs.get() == slots_per_bundle);
        program_status.rs.clear();
        ip.set(ip.get() + sizeof(Bundle));
        LOG_DEBUG(LOG_EMULATOR) << "fin bundle\n";
        return result;
    } else {
        if (!result.success()) {
            fault_bundle = bundle;
        }
    }

    LOG_DEBUG(LOG_EMULATOR) << "fin bundle with stop\n";
    return result;
}

void
Core::SetIp(const u64 start_ip)
{
    ip.set(start_ip);
    int_ip.set(start_ip);
    int_pip.set(start_ip);
    int_program_status = program_status;
    SetupDebugPlace(ip.get(), 0);
}

Result
Core::execute_until_interruption(AddressSpace& as)
{
    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    ip.set(int_ip.get());
    program_status = int_program_status;
    LOG_DEBUG(LOG_LOADER) << "running: core=" << pic.lid
                          << " ip=" << ip
                          << " psr=" << program_status;
    Result result = Result::ok();
    while (result.success()) {
        const u64 cacheMask = ~static_cast<u64>(ICACHE_LINESIZE - 1);
        const VirtAddress fetch_ip(ip.get() & cacheMask);
        LOG_DEBUG(LOG_DECODER) << "fetch ip=" << fetch_ip;
        InstructionCacheLine<ICACHE_LINESIZE> bundles;
        result = as.mmu_fetch_code(*this, fetch_ip, sizeof(bundles), &bundles);
        assert(!result.is_taken_branch());
        while (result.success() && ((ip.get() & cacheMask) == fetch_ip.get_address())) {
            result = ExecuteBundle(as, bundles.GetBundle(ip.get()));
        }
    }
    m_Stopped = result.halted();

    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
    const auto diff = end - start;
    const u64 run_time = std::chrono::duration <u64, std::nano> (diff).count();
    pm_runtime.report_event(run_time);
    return result;
}

class BundleAddressSorter {
public:
    BundleAddressSorter(u64 _address, u64 _freq) : address(_address), freq(_freq) {}
    bool operator>(const BundleAddressSorter& r) const {
        return freq > r.freq || (freq == r.freq && address < r.address);
    }
public:
    u64 address;
    u64 freq;
};

void
Core::DumpProfile(const DumpFormatter& out) const
{
    std::vector<BundleAddressSorter> freq_info;
    u64 all = 0;
    for (const auto& x : m_profile) {
        if (x.second > 0) {
            freq_info.emplace_back(x.first, x.second);
            all += x.second;
        }
    }

    std::sort(freq_info.begin(), freq_info.end(), std::greater<BundleAddressSorter>());

    out << "<table>\n"
           "<caption>program profile</caption>\n"
           "<thead>"
           "<tr>"
           "<th>position</th>"
           "<th>frequency</th>"
           "<th>percent</th>\n"
           "<th>cumulative<br/>percent</th>\n"
           "<th>address</th>"
           "</tr>"
           "</thead><tbody>\n";

    u64 reported = 0;
    int position = 0;
    double const percent = 100.0 / all;

    out << std::fixed << std::setprecision(6);

    for (const auto& x : freq_info) {
        reported += x.freq;
        if (++position > 200) break;

        out << "<tr><td>" << position << "</td><td>"
            << x.freq << "</td><td>"
            << (x.freq   * percent) << "</td><td>"
            << (reported * percent) << "</td><td>"
            << out.get_decoder().get_address_info(x.address) << "</td></tr>\n";
    }
    out << "</tbody></table>\n\n";
}

void
Core::dump_statistic(const DumpFormatter& out) const
{
    if (out.is_html()) {
        out << "<pre>\n";
    }
    out << "core id=" << pic.lid << fmt::endl;
    Device::dump_statistic(out);
    if (out.is_html()) {
        out << "</pre>\n";
    }

    if (out.is_html()) {
        out << "<pre>\n";
    }
    config.dump(out);
    if (out.is_html()) {
        out << "</pre>\n";
    }

    dump_state(out);

    m_instructionStatisticCollector.dump(pm_short_instruction.get(), pm_long_instruction.get(),
                                         out.get_stream(), out.is_html(), "Non-nullified instruction frequencies");

    if (m_config_flags & CONFIG_PROFILE) {
        DumpProfile(out);
    }
}

void
Core::DisassembleDynamic(AddressSpace& as, std::ostream& out, i64 start, i64 stop)
{
    DecoderContext decoderContext(disasm_mode_html);

    LOG_DEBUG(LOG_EMULATOR) << "<pre>debug_ip=0x" << fmt::hex(debug_ip)
        << " ip=" << ip
        << " debug_restart_slot=" << debug_restart_slot
        << " psr.rs=" << program_status.rs.get()
        << "</pre>" << fmt::endl;

    for (i64 offset = start; offset < stop; offset += sizeof(Bundle)) {
        const u64 address = debug_ip + offset;
        LOG_DEBUG(LOG_EMULATOR) << "address=" << fmt::hex(address);

        InstructionCacheLine<ICACHE_LINESIZE> bundles;
        const VirtAddress cacheLine(address & ~u64(ICACHE_LINESIZE-1));
        const Result result = as.mmu_fetch_code(*this, cacheLine, sizeof(bundles), &bundles);
        if (!result.success()) {
            out << "<pre>" << fmt::hex(address) << " error</pre>" << fmt::endl;
            continue;
        }

        const Bundle& bundle = bundles.GetBundle(address);

        // we assume that this function is called from debug trap
        // check if it's highlighted bundle and pass restarting slot
        // otherwise pass invalid for non-highlighted
        if (offset == 0) {
            decoderContext.restart_slot = debug_restart_slot;
            decoderContext.future_predication = program_status.future.get();
        } else {
            decoderContext.restart_slot = DecoderContext::unmatched;
            // but don't zero future
        }

        out << "<pre>";
        as.get_decoder().DisassembleBundle(bundle, address, out, decoderContext);
        out << "</pre>";
    }
}

Result
Core::PrepareThread(u64 new_stack_bottom, u64 new_stack_top, u64 sp, u64 new_backstore_bottom, u64 new_backstore_top, u64 bp, u64 tp, u64 exc_ip)
{
    exc_state.set_exc_ip(exc_ip);
    exc_state.set_rip(exc_ip);

    w_static_reg(reg_sp) = sp;
    w_static_reg(reg_fp) = sp;

    backstore_pointer.set(bp);
    backstore_bottom.set(new_backstore_bottom);
    backstore_top.set(new_backstore_top);

    stack_bottom.set(new_stack_bottom);
    stack_top.set(new_stack_top);

    w_static_reg(reg_tp) = tp;

    LOG_DEBUG(LOG_LOADER | LOG_EMULATOR) << "  backstore_pointer = " << backstore_pointer;
    LOG_DEBUG(LOG_LOADER | LOG_EMULATOR) << "  thread_pointer    = " << fmt::hex(r_static_reg(reg_tp).base());

    return Result::ok();
}

} // namespace postrisc
