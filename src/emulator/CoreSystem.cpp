#include "util/common.hpp"
#include "arch/Bundle.hpp"
#include "arch/isa.hpp"
#include "Debugger.hpp"
#include "Core.hpp"
#include "Utils.hpp"
#include "util/crc32.hpp"
#include "util/aes.hpp"

namespace postrisc {

DEFINE_INSN_IMPLEMENTATION_NOMEM(random)
{
    core.ra() = core.random.Read();
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION(ehthrow)
{
    const u64 address = core.rb().base() + core.cmd.imm;
    CHECK_RESULT(core.exc_state.RaiseException(address));
    return core.ExecuteJump(as, core.exc_state.get_exc_ip());
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(ehcatch)
{
    const u64 address = core.ip.get() + sizeof(Bundle) * core.cmd.imm;
    core.exc_state.set_exc_ip(address);

    // copy ECA (exception context address) in register, clear ECA
    core.rb() = core.exc_state.GetContext();
    core.exc_state.SetContext(0);
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION(ehadj)
{
    if (core.exc_state.IsException()) {
        return core.ExecuteJump(as, core.exc_state.get_exc_ip());
    }

    const u64 address = core.ip.get() + sizeof(Bundle) * core.cmd.imm;
    core.exc_state.set_exc_ip(address);
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION(ehnext)
{
    // setup new exc_ip, where is next destructor call or function return
    const u64 address = core.ip.get() + sizeof(Bundle) * core.cmd.imm;
    core.exc_state.set_exc_ip(address);

    // check double fault
    const u64 context = core.exc_state.GetContext();
    const u64 old = core.rb().base();

    if (context && old) {
        LOG_DEBUG(LOG_EMULATOR)
            << "previous_context=" << context
            << " restored_context=" << old;
        return Result::software_double_exception;
    }

    core.exc_state.SetContext(old);

    if (core.exc_state.IsException()) {
        return core.ExecuteJump(as, core.exc_state.get_exc_ip());
    }
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(getsr)
{
    const u32 index = core.rb().scalar<u32>() + core.cmd.imm;
    GeneralRegister value(0, 0);
    CHECK_RESULT(core.getSpecialRegister(static_cast<ESpecialRegister>(index), value));
    core.ra() = value;
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(setsr)
{
    const u32 index = core.rb().scalar<u32>() + core.cmd.imm;
    return core.setSpecialRegister(static_cast<ESpecialRegister>(index), core.ra());
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(setitr)
{
    const u64 index = core.rb().base();
    LOG_DEBUG(LOG_EMULATOR)
        << "index=" << index << " a=" << core.ra() << " c=" << core.rc();
    // TODO
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(setdtr)
{
    const u64 index = core.rb().base();
    LOG_DEBUG(LOG_EMULATOR)
        << "index=" << index << " a=" << core.ra() << " c=" << core.rc();
    // TODO
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(rscover)
{
    CHECK_KERNEL_MODE(core);
    core.backstore_ctrl.CoverFrame();
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION(rfi)
{
    CHECK_KERNEL_MODE(core);

    // restore instruction pointer, clear future
    CHECK_RESULT(core.ExecuteJump(as, RoundToBundle(core.int_ip.get())));
    // restore program status (and old future)
    core.program_status = core.int_program_status;
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(icbi)
{
    // check address
    const u64 address = core.rb().base() + core.cmd.imm;
    UNREFERENCED_PARAMETER(address);
    // but do nothing in emulator for invalidating cache
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(dcbt)
{
    // check address
    const u64 address = core.rb().base() + core.cmd.imm;
    UNREFERENCED_PARAMETER(address);
    // but do nothing in emulator for cache
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(dcbf)
{
    // check address
    const u64 address = core.rb().base() + core.cmd.imm;
    UNREFERENCED_PARAMETER(address);
    // but do nothing in emulator for flushing caches or write-buffers
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(dcbi)
{
    CHECK_KERNEL_MODE(core);
    const u64 address = core.rb().base() + core.cmd.imm;
    UNREFERENCED_PARAMETER(address);
    // but do nothing in emulator for invalidating cache
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(mprobe)
{
    return core.unimplemented();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(rsflush)
{
    CHECK_KERNEL_MODE(core);
    return core.unimplemented();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(rsload)
{
    CHECK_KERNEL_MODE(core);
    return core.unimplemented();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(ptc)
{
    CHECK_KERNEL_MODE(core);
    const u64 base    = core.ra().base();
    const u64 address = core.rb().base();
    const u64 asid    = core.rc().base();
    LOG_DEBUG(LOG_EMULATOR) << "base=" << fmt::hex(base) << " address=" << fmt::hex(address) << " asid=" << asid;
    return core.unimplemented();
}

DEFINE_INSN_IMPLEMENTATION(syscall)
{
    //const u64 address = sc_ip;
    //LOG_DEBUG(LOG_SYSCALL)
    //    << "syscall: sc_ip=" << fmt::hex(address);

    // syscall instruction should be wrapped in usual call to __syscall func
    // all 6 params should be in regs (filled by zeros) even if syscall has less params
    u32 temp, rin_result, ri2_result, ri3_result, ri4_result, ri5_result, ri6_result, ri7_result;
    ROTATE_REG(core, rin_result, temp, 1)  u64 rn = core.gpr[rin_result].base();
    ROTATE_REG(core, ri2_result, temp, 2)  u64 r2 = core.gpr[ri2_result].base();
    ROTATE_REG(core, ri3_result, temp, 3)  u64 r3 = core.gpr[ri3_result].base();
    ROTATE_REG(core, ri4_result, temp, 4)  u64 r4 = core.gpr[ri4_result].base();
    ROTATE_REG(core, ri5_result, temp, 5)  u64 r5 = core.gpr[ri5_result].base();
    ROTATE_REG(core, ri6_result, temp, 6)  u64 r6 = core.gpr[ri6_result].base();
    ROTATE_REG(core, ri7_result, temp, 7)  u64 r7 = core.gpr[ri7_result].base();

    // count systime separately for the fair performance of app-level syscall-emulator
    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();

    const int result = as.DoSyscall(rn, core.gpr[rin_result].scalar<u64>(), r2, r3, r4, r5, r6, r7);

    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
    const auto diff = end - start;
    const u64 run_time = std::chrono::duration <u64, std::nano> (diff).count();
    core.pm_sys_runtime.report_event(run_time);

    if (result < 0) { // SYS_exit call detected
        return Result::halt;
    }
    // program_status.set_kernel_mode();
    // return CallSubroutine(as, cmd.ra(), a, address);
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(sysret)
{
    LOG_DEBUG(LOG_SYSCALL) << "sysret";
    CHECK_KERNEL_MODE(core);
    return core.unimplemented();
}

DEFINE_INSN_IMPLEMENTATION(tpa)
{
    LOG_DEBUG(LOG_SYSCALL) << "tpa";
    CHECK_KERNEL_MODE(core);
    const VirtAddress va(core.rb().base());
    const u64 asid = core.rc().base();
    LOG_DEBUG(LOG_EMULATOR) << " base=" << va << " asid=" << asid;
    const auto result = as.virt_translate(core, va);
    if (result) {
        core.ra() = (*result).get_address();
        return core.FinalizeInstruction();
    }
    return result.error();
}

DEFINE_INSN_IMPLEMENTATION(int)
{
    const u64 value = core.rb().base() + core.cmd.imm;
    const u32 int_vector = value & util::makemask<u64>(bits_per_vector_num);
    switch (int_vector) {
        case Result::instruction_debug:
            Debugger(as, &core).execute();
            break;
        default:
            CHECK_RESULT(core.post_interrupt(Result::ConvertFromVector(int_vector)));
            break;
    }
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(halt)
{
    CHECK_KERNEL_MODE(core);

    core.m_Stopped = true;

    // save info for post-mortem debug
    core.SetupDebugPlace(core.ip.get(), core.program_status.rs.get());

    LOG_DEBUG(LOG_EXCEPTION) << "HALT!";
    return Result::halt;
}

template<typename T> ALWAYS_INLINE Result Core::crc32c(void)
{
    const u32 prev = rb().scalar<u32>();
    const T data = rc().scalar<T>();

    const u32 res = crc32c::hash_intermediate(prev, data);
    ra() = res;
    return FpuFinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(crc32cb) { return core.crc32c<u8>(); }
DEFINE_INSN_IMPLEMENTATION_NOMEM(crc32ch) { return core.crc32c<u16>(); }
DEFINE_INSN_IMPLEMENTATION_NOMEM(crc32cw) { return core.crc32c<u32>(); }
DEFINE_INSN_IMPLEMENTATION_NOMEM(crc32cd) { return core.crc32c<u64>(); }
DEFINE_INSN_IMPLEMENTATION_NOMEM(crc32cq) { return core.crc32c<u128>(); }

DEFINE_INSN_IMPLEMENTATION_NOMEM(clmul)
{
    const u32 x = core.cmd.scale & 1;
    const u32 y = (core.cmd.scale >> 1) & 1;
    core.ra() = aes::clmul( core.rb().vector<u64>(x), core.rc().vector<u64>(y) );
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(aesenc)     { core.ra().scalar<aes::aes_block>() = aes::encrypt       ( core.rb().scalar<aes::aes_block>(), core.rc().scalar<aes::aes_block>() );  return core.FinalizeInstruction(); }
DEFINE_INSN_IMPLEMENTATION_NOMEM(aesenclast) { core.ra().scalar<aes::aes_block>() = aes::encrypt_last  ( core.rb().scalar<aes::aes_block>(), core.rc().scalar<aes::aes_block>() );  return core.FinalizeInstruction(); }
DEFINE_INSN_IMPLEMENTATION_NOMEM(aesdec)     { core.ra().scalar<aes::aes_block>() = aes::decrypt       ( core.rb().scalar<aes::aes_block>(), core.rc().scalar<aes::aes_block>() );  return core.FinalizeInstruction(); }
DEFINE_INSN_IMPLEMENTATION_NOMEM(aesdeclast) { core.ra().scalar<aes::aes_block>() = aes::decrypt_last  ( core.rb().scalar<aes::aes_block>(), core.rc().scalar<aes::aes_block>() );  return core.FinalizeInstruction(); }
DEFINE_INSN_IMPLEMENTATION_NOMEM(aesimc)     { core.ra().scalar<aes::aes_block>() = aes::aesimc        ( core.rb().scalar<aes::aes_block>() );              return core.FinalizeInstruction(); }

DEFINE_INSN_IMPLEMENTATION_NOMEM(aeskeygenassist)
{
    const u32 rcon = core.cmd.imm & 0xFF;
    core.ra().scalar<aes::aes_block>() = aes::keygen_assist(core.rb().scalar<aes::aes_block>(), rcon);
    return core.FinalizeInstruction();
}

DEFINE_INSN_IMPLEMENTATION_NOMEM(sys)
{
    const u128 value = core.rb().scalar<u128>();
    const ESystemCommand command = static_cast<ESystemCommand>(core.cmd.imm);

    LOG_DEBUG(LOG_EMULATOR) << " rb=" << core.rb() << " imm=" << core.cmd.imm;
    return core.SysCommand(command, value, core.ra().scalar<u128>());
}

Result Core::SysCommand(ESystemCommand command, u128 value, u128& result)
{
    switch (command) {
        case sys_command_interrupt_acknowledge:
            result = pic.read_vector();
            return Result::ok();

        case sys_command_interrupt_drop:
            return pic.EndOfInterrupt(static_cast<u64>(value));

        case sys_command_interrupt_deactivate:
        case sys_command_interrupt_disable:
            return Result::invalid_parameter;
    }

    LOG_ERROR(LOG_EMULATOR) << " rb=" << fmt::hex(value) << " imm=" << static_cast<u32>(command);
    return Result::invalid_parameter;
}

} //namespace postrisc
