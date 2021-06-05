#pragma once

#include "arch/isa.hpp"
#include "BreakpointRegister.hpp"
#include "CpuIdentification.hpp"
#include "Device.hpp"
#include "FixedCounter.hpp"
#include "GeneralRegister.hpp"
#include "InstructionCache.hpp"
#include "InstructionStatisticCollector.hpp"
#include "ProcessorStatusRegister.hpp"
#include "ProgrammableInterruptController.hpp"
#include "RandomUnit.hpp"
#include "FaultCause.hpp"
#include "RegisterStackControlRegister.hpp"
#include "SoftExceptionState.hpp"
#include "PageTableEntry.hpp"
#include "PageTableCtrl.hpp"
#include "SoftFpu.hpp"
#include "TranslationCache.hpp"
#include "TranslationHelpers.hpp"

namespace postrisc {

const size_t ICACHE_LINESIZE = 16 * sizeof(Bundle);
const size_t ICACHE_SIZE = 32 * 1024;

/***************************************************************************
* monitor identifier register format
*
* 3210987654321098765432109876543210987654321098765432109876543210
* --------rrrrrrrrrrrrrrrrrrrrrrrr------------------dddddd----aaav
*
***************************************************************************/
const u64 mask_monitor_reg = U64C( 0xff00ffffffffffff );

class DecoderContext;

/***************************************************************************
* processor core config space
***************************************************************************/
class CoreConfigSpace {
public:
    CoreConfigSpace();
    void dump(const DumpFormatter& out) const;

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(header);
        ar & BOOST_SERIALIZATION_NVP(m_InterruptVector);
        ar & BOOST_SERIALIZATION_NVP(m_TimeCmp);
    }

public:
    ConfigSpaceHeader       header;
    u64                     m_InterruptVector;
    u64                     m_TimeCmp;
    space_filler<u64, 10>   reserved;
};

static_assert(sizeof(CoreConfigSpace) <= DEVICE_CONFIG_SPACE_SIZE);
static_assert(std::is_standard_layout<CoreConfigSpace>::value);

class DebugLinkInfo {
public:
    DebugLinkInfo(u64 _ip, u64 _sp, u64 _fp) : ip(_ip), sp(_sp), fp(_fp) {}

    u64 ip;
    u64 sp;
    u64 fp;
};

class CoreInstructionInfo {
public:
    u32 get_framesize(void) const { return rb; }

public:
    i64 imm;
    i64 brc_imm;
    u32 ra, rb, rc, rd, re; // virtual registers, shift amount
    u32 pra, prb, prc, prd; // physical registers
    u32 dist_yes, dist_no;  // nullification distance
    u32 num_slots;
    union {
        fpu::RoundingMode rm;
        std::memory_order memory_order;
        u32 scale;  // indexed scale
    };
};

/***************************************************************************
*
***************************************************************************/
class SteadyCounter {
public:
    SteadyCounter(void) : data(now()) {}

    u64 get(void) const {
        // time counter is masked to coarse timing info (and avoid the test fails).
        return (now() - data) & ~U64C(0xFFFFFFF); // 0.268 sec visible interval
    }
    static u64 now(void) {
        const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
        const auto diff = now.time_since_epoch();
        const u64 run_time = std::chrono::duration <u64, std::nano> (diff).count();
        return run_time;
    }

    void set(u64 new_value) {
        data = new_value;
    }

    friend std::ostream& operator<<(std::ostream& out, const SteadyCounter& r) {
        return out << fmt::hex(r.get());
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(data);
    }
private:
    u64 data;
};

/***************************************************************************
* processor state
***************************************************************************/
class Core final : public Device {
friend class emulator_test_fixture;  // security hole for unittests

public:
    explicit Core(void);
    explicit Core(const std::string& name, u32 core_id, u32 flags);

    Core(Core&) = delete;
    Core(const Core&) = delete;
    Core& operator=(const Core&) = delete;

    // Device
    ~Core(void) override;

    // Core as a device doesn't support any io-mapped read/write
    Result read(const DeviceOffset UNUSED(offset), u8& UNUSED(value)) const override { return Result::device_error; }
    Result read(const DeviceOffset UNUSED(offset), u16& UNUSED(value)) const override { return Result::device_error; }
    Result read(const DeviceOffset UNUSED(offset), u32& UNUSED(value)) const override { return Result::device_error; }
    Result read(const DeviceOffset UNUSED(offset), u64& UNUSED(value)) const override { return Result::device_error; }
    Result read(const DeviceOffset UNUSED(offset), u128& UNUSED(value)) const override { return Result::device_error; }
    Result write(const DeviceOffset UNUSED(offset), u8 UNUSED(value)) override { return Result::device_error; }
    Result write(const DeviceOffset UNUSED(offset), u16 UNUSED(value)) override { return Result::device_error; }
    Result write(const DeviceOffset UNUSED(offset), u32 UNUSED(value)) override { return Result::device_error; }
    Result write(const DeviceOffset UNUSED(offset), u64 UNUSED(value)) override { return Result::device_error; }
    Result write(const DeviceOffset UNUSED(offset), u128 UNUSED(value)) override { return Result::device_error; }

    Result read(const DeviceOffset offset, size_t len, void* UNUSED(bytes)) const override {
        LOG_ERROR(LOG_INTERRUPT) << "address=" << offset << " len=" << len;
        return Result::device_error;
    }

    Result write(const DeviceOffset offset, size_t len, const void* UNUSED(bytes)) override {
        LOG_ERROR(LOG_INTERRUPT) << "address=" << offset << " len=" << len;
        return Result::device_error;
    }

    Result complex_operation(const DeviceOffset offset, size_t len, MemoryOperation& UNUSED(op)) override {
        LOG_ERROR(LOG_PLATFORM) << "invalid atomic: " << offset << ' ' << len;
        return Result::device_error;
    }

    Result read_config(const DeviceOffset addr, size_t len, void *bytes) const override;
    Result write_config(const DeviceOffset addr, size_t len, const void *bytes) override;

    // core should not be mapped as normal MMIO device, only config space is available
    u64 size(void) const override { return 0; }
    u64 config_size(void) const override { return sizeof(config); }
    Core *get_bootstrap_core(void) override { return this; }

    void dump_mapping(const PhysMemoryMapping& mapping, const DumpFormatter& out) const override;
    void dump_config(const PhysAddress pa, const DumpFormatter& out) const override {
        dump_config_raw(pa, reinterpret_cast<const std::byte*>(&config), sizeof(config), out);
    }
    void dump_statistic(const DumpFormatter& out) const override;

    u32 getConfigFlags(void) const { return m_config_flags; }
    void dump_state(const DumpFormatter& out) const;
    Result post_interrupt(Result vector_index);
    void reset(const u32 coreid);
    void SetIp(const u64 pip);

    void DisassembleDynamic(AddressSpace& as, std::ostream& out, i64 start, i64 stop);
    Result PrepareThread(u64 new_stack_bottom, u64 new_stack_top, u64 sp,
                         u64 new_backstore_bottom, u64 new_backstore_top, u64 bp, u64 tp, u64 exc_ip);
    Result execute_until_interruption(AddressSpace& as);

    bool IsStopped(void) const { return m_Stopped; }

    PageTableCtrl& getPageTableAddress(void) { return page_table_ctrl; }
    const PageTableCtrl& getPageTableAddress(void) const { return page_table_ctrl; }

    void ResetCodeCache(void);
    void FlushTranslationBuffer(void) {
        m_DataTranslationCache.Flush();
        m_CodeTranslationCache.Flush();
    }
    void FlushTranslationBuffer(u64 virt_address) {
        m_DataTranslationCache.Flush(virt_address, page_table_ctrl.GetPageOffsetSize());
        m_CodeTranslationCache.Flush(virt_address, page_table_ctrl.GetPageOffsetSize());
    }


    template<typename helper> std::expected<PhysAddress, Result>
    TranslateAddress(const AddressSpace &as, const VirtAddress va, u64 requested_rights, u64 unexpected_rights);

    Result fetch_code(const AddressSpace &as, const PhysAddress pa, size_t len, void *data);
    u64 GetPerfInsn(void) const { return pm_short_instruction.get() + pm_long_instruction.get(); }
    u64 GetPerfTime(void) const { return pm_runtime.get(); }

    void set_instruction_limit(u64 instruction_limit) { cycle_counter = instruction_limit; }

private:
    const GeneralRegister& rget(u32 phys_regnum) const {
        const GeneralRegister& reg = gpr[phys_regnum];
        // LOG_DEBUG(LOG_REGISTER_DATA) << "read=" << phys_regnum << ":" << reg;
        return reg;
    }

    GeneralRegister & wget(u32 phys_regnum) {
        GeneralRegister& reg = gpr[phys_regnum];
        // LOG_DEBUG(LOG_REGISTER_DATA) << "before=" << phys_regnum << ":" << reg;
        return reg;
    }


    const GeneralRegister & r_static_reg(u32 static_reg) { return rget(backstore_ctrl.RegStaticToPhys(static_reg)); }
    GeneralRegister & w_static_reg(u32 static_reg) { return wget(backstore_ctrl.RegStaticToPhys(static_reg)); }

    void DumpProfile(const DumpFormatter& out) const;
    void SetupDebugPlace(u64 address, u32 restarting_slot);

    Result ExecuteBundle(AddressSpace& as, const Bundle bundle);
    template<typename CMD> Result ExecuteInstruction(AddressSpace& as, const CMD cmd);
    Result unimplemented(void) const;
    Result trigger_register_fault(u32 rnum) const;
    template<typename CMD> void report_fault(AddressSpace& as, const CMD instruction, Result result) const;

    static Result FinalizeInstruction() { return Result::ok(); }
    static Result FpuFinalizeInstruction() { return FinalizeInstruction(); }

    Result Raise(Result error);

    Result ExecuteJump(AddressSpace& as, u64 target);
    Result AllocateFrame(AddressSpace& as, const u32 regnum);
    Result OutputString(AddressSpace& as, u64 address);
    Result OutputStringFormatting(AddressSpace& as, std::ostream& stream, std::istream& input);
    Result getSpecialRegister(ESpecialRegister regnum, GeneralRegister& out) const;
    Result setSpecialRegister(ESpecialRegister regnum, GeneralRegister value);
    Result OutputSpecialRegister(std::ostream& out, const ESpecialRegister regnum) const;
    Result CallSubroutine(AddressSpace& as, const u32 preserve, GeneralRegister & retreg, u64 address);
    Result ReturnFromSubroutine(AddressSpace& as, const GeneralRegister link);
    Result DoConditionalBranch(AddressSpace& as, bool condition);
    Result NullifyConditionally(bool condition);
    Result GetRoundingMode(const RoundingMode rmc, fpu::RoundingMode& rm) const;
    Result GetMemoryOrdering(const MemoryOrdering cmd_mo, std::memory_order& mo) const;
    Result SysCommand(ESystemCommand command, u128 value, u128& result);

    template<typename T>  static  T zeroOrNegativeOne(bool condition) { return -static_cast<T>(condition); }

    template<typename T, typename OP>  Result NullifyConditionallyRegReg(void);
    template<typename T, typename OP>  Result NullifyConditionallyRegSimm(void);

    template<typename T, typename CMP, typename OP> Result RepeatBranch(AddressSpace& as);

    template<typename T> Result tabular_branch(AddressSpace& as);

    template<typename T, typename OP> Result unary_reg(void);
    template<typename T, typename OP> Result binary_reg_reg(void);
    template<typename T, typename OP> Result binary_reg_reg_divmod(void);
    template<typename T, typename OP> Result BinaryRegRegBool(void);
    template<typename T, typename OP> Result BinaryRegShamt(void);
    template<typename T, typename OP> Result BinaryRegSimm(void);
    template<typename T, typename OP> Result binary_reg_simm_divmod(void);
    template<typename T, typename OP> Result fused_reg_reg_reg(void);
    template<typename T, typename OP> Result fused_reg_reg_shamt(void);
    template<typename T, typename OP> Result ConditionalMove(void);

    template<typename T, typename OP> Result CompareRegRegAndBranch(AddressSpace& as);
    template<typename T, typename OP> Result CompareRegSimmAndBranch(AddressSpace& as);

    // base+displacement load/store templates
    template<typename T> Result read_base(AddressSpace& as);
    template<typename T> Result write_base(AddressSpace& as);

    // ip-reative load/store templates
    template<typename T>  Result read_ip_relative(AddressSpace& as);
    template<typename T>  Result write_ip_relative(AddressSpace& as);

    template<typename INDEX> u64 ComputeIndexingAddress(void) const;
    template<typename INDEX> Result compute_address_indexed(AddressSpace& as);
    template<typename T, typename INDEX> Result read_indexed(AddressSpace& as);
    template<typename T, typename INDEX> Result write_indexed(AddressSpace& as);

    // load/store with pre|post-update templates
    template<typename T> Result LoadModifyImmediateAfter(AddressSpace& as);
    template<typename T> Result StoreModifyImmediateAfter(AddressSpace& as);
    template<typename T> Result LoadModifyImmediateBefore(AddressSpace& as);
    template<typename T> Result StoreModifyImmediateBefore(AddressSpace& as);

    // atomic templates
    template<typename T> Result atomic_load(AddressSpace& as);
    template<typename T> Result atomic_store(AddressSpace& as);
    template<typename T, typename STORE_T, typename OP> Result fetch_and_op_atomic(AddressSpace& as);
    template<typename T> Result compare_and_swap(AddressSpace& as);

    // fpu/vector/simd templates
    template<typename T> Result FpClassify(void);
    template<typename T, typename OP> Result FpBranchOnCompare(AddressSpace& as);
    template<typename T, typename OP> Result FpNullifyOnCompare(void);
    template<typename T> Result SimdMergeLow(void);
    template<typename T> Result SimdMergeHigh(void);

    template<typename T, typename WT> Result SimdUnpackLow(void);
    template<typename T, typename WT> Result SimdUnpackHigh(void);
    template<typename T, typename WT, typename OP> Result VectorPack(void);

    template<typename T, typename OP> Result VectorBinaryRegReg(void);
    template<typename T, typename OP> Result VectorTernaryRegRegReg(void);
    template<typename T, typename OP> Result VectorBinaryRegShamt(void);
    template<typename T, typename OP> Result VectorTernaryRegShamt(void);
    template<typename T, typename OP> Result VectorCompareRegReg(void);
    template<typename T, typename OP> Result FpScalarCompare(void);

    template<typename D, typename T, typename OP> Result ScalarOp2(void);
    template<typename D, typename T, typename OP> Result ScalarOp2RoundingMode(void);
    template<typename D, typename T, typename OP> Result ScalarOp3(void);
    template<typename D, typename T, typename OP> Result ScalarOp3RoundingMode(void);
    template<typename D, typename T, typename OP> Result ScalarOp4(void);
    template<typename D, typename T, typename OP> Result ScalarOp4RoundingMode(void);
    template<typename D, typename T, typename OP> Result FpVectorCompare(void);
    template<typename D, typename T, typename OP> Result VectorOp2(void);
    template<typename D, typename T, typename OP> Result VectorOp2RoundingMode(void);
    template<typename D, typename T, typename OP> Result VectorOp3(void);
    template<typename D, typename T, typename OP> Result VectorOp3RoundingMode(void);
    template<typename D, typename T, typename OP> Result VectorOp3Horizontal(void);
    template<typename D> Result VectorSplat(void);
    template<typename D> Result VectorSplatImmediate(void);
    template<typename D, typename T> Result VectorOp3DotProduct(void);
    template<typename D, typename T, typename OP> Result VectorOp4(void);
    template<typename D, typename T, typename OP> Result VectorOp4RoundingMode(void);

    template<typename T> Result crc32c(void);

    template<typename CMD> using instr_fmt_handler = Result (*)(Core& core, AddressSpace& as, EInstructionID insn, const CMD cmd);

#define INSTRUCTION_FORMAT_PROTO_X(name, extname, descr, format, txt) \
    template<typename CMD> static Result instr_fmt_handler_##name(Core& core, AddressSpace& as, EInstructionID insn, const CMD cmd);

    DECLARE_INSTRUCTION_FORMATS(INSTRUCTION_FORMAT_PROTO_X)

#define DEFINE_INSN_FMT_IMPLEMENTATION(name) \
    template<typename CMD> Result Core::instr_fmt_handler_##name(Core& core, AddressSpace& as, EInstructionID insn, const CMD cmd)

    GeneralRegister& ra(void) { return gpr[cmd.pra]; }
    GeneralRegister& rb(void) { return gpr[cmd.prb]; }
    GeneralRegister& rc(void) { return gpr[cmd.prc]; }
    GeneralRegister& rd(void) { return gpr[cmd.prd]; }

    const GeneralRegister& ra(void) const { return gpr[cmd.pra]; }
    const GeneralRegister& rb(void) const { return gpr[cmd.prb]; }
    const GeneralRegister& rc(void) const { return gpr[cmd.prc]; }
    const GeneralRegister& rd(void) const { return gpr[cmd.prd]; }

public:
    static Result insn_illegal(Core& core, AddressSpace& as);
// prototypes for all instructions handlers
// static to optimize call-per-pointer sequence
#define X(name, code, subset, format, descr) \
    static Result insn_##name(Core& core, AddressSpace& as);

    DECLARE_INSN_TABLE(X)
#undef X

public:
    template<typename Archive> void serialize(Archive& ar, const unsigned int version);

private:
    CoreInstructionInfo cmd{};

    // core state
    RegisterStackControlRegister backstore_ctrl{}; // register stack control
    FixedAddress<log_bytes_per_bundle> ip;
    fpu::SoftFPU fpu; // floating-point control

    std::array<GeneralRegister, num_static_regs + phys_stacked_regs>  gpr; // general registers

    ProcessorStatusRegister program_status{};
    ProcessorStatusRegister int_program_status{};  // program status interruption copy
    PageTableCtrl page_table_ctrl{};

    u64 cycle_counter{}; // interval cycle counter
    u64 time_match{}; // interval time match register
    SteadyCounter steady_counter; // interval time steady counter

    FixedAddress<log_bytes_per_bundle> int_ip;
    FixedAddress<1> int_pip; // interrupt instruction previous address (with rs (restarting slot) field in 2 lowest bits)
    FixedAddress<bits_per_minpageoffset> stack_bottom;
    FixedAddress<bits_per_minpageoffset> stack_top;
    FixedAddress<log_bytes_per_address> process_env; // process env block
    FixedAddress<log_bytes_per_address> thread_env; // thread env block
    FixedAddress<log_bytes_per_address> cpu_env; // per-cpu env

    FixedAddress<log_bytes_per_register + log_bytes_per_batch_granularity> backstore_pointer; // bottom of dirty regs in memory
    FixedAddress<log_bytes_per_register + log_bytes_per_batch_granularity> backstore_bottom;
    FixedAddress<log_bytes_per_register + log_bytes_per_batch_granularity> backstore_top;

    // syscall facility
    FixedAddress<log_bytes_per_bundle> sc_ip; // kernel instruction pointer
    FixedAddress<bits_per_minpageoffset> sc_stack_bottom;
    FixedAddress<bits_per_minpageoffset> sc_stack_top;
    FixedAddress<log_bytes_per_register + log_bytes_per_batch_granularity> sc_backstore_bottom;
    FixedAddress<log_bytes_per_register + log_bytes_per_batch_granularity> sc_backstore_top;

    FixedAddress<bits_per_iva_alignment> int_vector_table; // FIXME: some default address?
    FixedAddress<1> fault_address; // interruption: faulting address
    FaultCause fault_cause; // interruption cause register
    Bundle fault_bundle{}; // interruption instruction bundle
    ProgrammableInterruptController pic{}; // local programmable interrupt controller
    RandomUnit random; // random generator unit
    SoftExceptionState exc_state; // exception instruction pointer (exc_ip), exception control context (exc_ctrl)
    std::array<InstructionBreakpointRegister, 4> ibr{};
    std::array<DataBreakpointRegister, 4> dbr{};

public:
    FixedCounter pm_runtime;
    FixedCounter pm_sys_runtime;
    FixedCounter pm_fetched_bundle;
    FixedCounter pm_short_instruction;
    FixedCounter pm_long_instruction;
    FixedCounter pm_nop_instruction;
    FixedCounter pm_nullified;
    FixedCounter pm_shadowed_slot;
    FixedCounter pm_register_spill;
    FixedCounter pm_register_fill;
    FixedCounter pm_l1i_cache_hit;
    FixedCounter pm_l1i_cache_miss;
    FixedCounter pm_l1d_cache_hit;
    FixedCounter pm_l1d_cache_miss;
    FixedCounter pm_code_tlb_hit;
    FixedCounter pm_code_tlb_miss;
    FixedCounter pm_data_tlb_hit;
    FixedCounter pm_data_tlb_miss;
    FixedCounter pm_backstore_tlb_hit;
    FixedCounter pm_backstore_tlb_miss;
    FixedCounter pm_unaligned_read;
    FixedCounter pm_unaligned_write;

private:
    u64 id_size = 0;
    u64 id_version;
    u64 id_capabilities;
    u64 id_perfmon_max;
    Cpuid_CacheInfo id_l1_icache;
    Cpuid_CacheInfo id_l1_dcache;
    Cpuid_CacheInfo id_l2_dcache;
    Cpuid_CacheInfo id_l3_dcache;
    Cpuid_TLB id_l1_itlb;
    Cpuid_TLB id_l1_dtlb;
    Cpuid_TLB id_l2_tlb;

    template<class helper> void tlb_hit();
    template<class helper> void tlb_miss();
    // interface to obtain access to specialised translation cache
    // (code or data) depend on helper type (code/data/backstore)
    template<typename T> CCoreTranslationCache& ChooseTranslationCache(void);

    void countInstructionType(const InstructionSingle &) { pm_short_instruction.report_event(); }
    void countInstructionType(const InstructionDouble &) { pm_long_instruction.report_event(); }

private:
    double m_RunTime = 0.0;
    std::map<u64, u32> m_profile;
    u32 m_config_flags{};
    bool m_Stopped = false;
    u64 debug_ip{};
    u32 debug_restart_slot{};
    CoreConfigSpace config{};
    std::array<u64, ICACHE_SIZE / ICACHE_LINESIZE> m_instruction_cache_tags;

    std::array<InstructionCacheLine<ICACHE_LINESIZE>, ICACHE_SIZE / ICACHE_LINESIZE> m_instruction_cache_data;

private:
    InstructionStatisticCollector m_instructionStatisticCollector;

#if defined(DEBUG_LINK_INFO_STACK)
    Result CheckStackOnReturn(void);
    std::vector<DebugLinkInfo> m_debug_link_info_stack;
#endif
#if defined(DEBUG_BACKSTORE_STACK)
    std::vector<GeneralRegister> m_debug_backstore_stack;
#endif

    CCoreTranslationCache m_DataTranslationCache;
    CCoreTranslationCache m_CodeTranslationCache;
};

#define DEFINE_INSN_IMPLEMENTATION(name) Result Core::insn_##name(Core& core, AddressSpace& as)

#define DEFINE_INSN_IMPLEMENTATION_NOMEM(name) Result Core::insn_##name(Core& core, AddressSpace& UNUSED(as))

template<typename Archive>
void
Core::serialize(Archive& ar, const unsigned int UNUSED(version))
{
    LOG_DEBUG(LOG_SERIALIZATION) << "enter";

    ar & BOOST_SERIALIZATION_BASE_OBJECT_NVP(Device);

    ar & BOOST_SERIALIZATION_NVP(backstore_ctrl);
    ar & BOOST_SERIALIZATION_NVP(ip);
    ar & BOOST_SERIALIZATION_NVP(fpu);
    ar & BOOST_SERIALIZATION_NVP(int_ip);
    ar & BOOST_SERIALIZATION_NVP(int_pip);
    ar & BOOST_SERIALIZATION_NVP(backstore_pointer);
    ar & BOOST_SERIALIZATION_NVP(backstore_bottom);
    ar & BOOST_SERIALIZATION_NVP(backstore_top);
    ar & BOOST_SERIALIZATION_NVP(stack_bottom);
    ar & BOOST_SERIALIZATION_NVP(stack_top);
    ar & BOOST_SERIALIZATION_NVP(process_env);
    ar & BOOST_SERIALIZATION_NVP(thread_env);
    ar & BOOST_SERIALIZATION_NVP(steady_counter);
    ar & BOOST_SERIALIZATION_NVP(cycle_counter);
    ar & BOOST_SERIALIZATION_NVP(time_match);
    ar & BOOST_SERIALIZATION_NVP(program_status);
    ar & BOOST_SERIALIZATION_NVP(int_program_status);
    ar & BOOST_SERIALIZATION_NVP(sc_ip);
    ar & BOOST_SERIALIZATION_NVP(sc_stack_bottom);
    ar & BOOST_SERIALIZATION_NVP(sc_stack_top);
    ar & BOOST_SERIALIZATION_NVP(sc_backstore_bottom);
    ar & BOOST_SERIALIZATION_NVP(sc_backstore_top);
    ar & BOOST_SERIALIZATION_NVP(int_vector_table);
    ar & BOOST_SERIALIZATION_NVP(fault_cause);
    ar & BOOST_SERIALIZATION_NVP(fault_address);
    ar & BOOST_SERIALIZATION_NVP(fault_bundle);
    ar & BOOST_SERIALIZATION_NVP(pic);
    ar & BOOST_SERIALIZATION_NVP(page_table_ctrl);
    ar & BOOST_SERIALIZATION_NVP(random);
    ar & BOOST_SERIALIZATION_NVP(exc_state);
    ar & BOOST_SERIALIZATION_NVP(ibr);
    ar & BOOST_SERIALIZATION_NVP(dbr);

    ar & BOOST_SERIALIZATION_NVP(pm_runtime);
    ar & BOOST_SERIALIZATION_NVP(pm_sys_runtime);
    ar & BOOST_SERIALIZATION_NVP(pm_short_instruction);
    ar & BOOST_SERIALIZATION_NVP(pm_long_instruction);
    ar & BOOST_SERIALIZATION_NVP(pm_nop_instruction);
    ar & BOOST_SERIALIZATION_NVP(pm_nullified);
    ar & BOOST_SERIALIZATION_NVP(pm_shadowed_slot);
    ar & BOOST_SERIALIZATION_NVP(pm_register_spill);
    ar & BOOST_SERIALIZATION_NVP(pm_register_fill);
    ar & BOOST_SERIALIZATION_NVP(pm_l1i_cache_hit);
    ar & BOOST_SERIALIZATION_NVP(pm_l1i_cache_miss);
    ar & BOOST_SERIALIZATION_NVP(pm_l1d_cache_hit);
    ar & BOOST_SERIALIZATION_NVP(pm_l1d_cache_miss);
    ar & BOOST_SERIALIZATION_NVP(pm_code_tlb_hit);
    ar & BOOST_SERIALIZATION_NVP(pm_code_tlb_miss);
    ar & BOOST_SERIALIZATION_NVP(pm_data_tlb_hit);
    ar & BOOST_SERIALIZATION_NVP(pm_data_tlb_miss);
    ar & BOOST_SERIALIZATION_NVP(pm_backstore_tlb_hit);
    ar & BOOST_SERIALIZATION_NVP(pm_backstore_tlb_miss);
    ar & BOOST_SERIALIZATION_NVP(pm_unaligned_read);
    ar & BOOST_SERIALIZATION_NVP(pm_unaligned_write);
    ar & BOOST_SERIALIZATION_NVP(pm_fetched_bundle);

    ar & BOOST_SERIALIZATION_NVP(id_size);
    ar & BOOST_SERIALIZATION_NVP(id_version);
    ar & BOOST_SERIALIZATION_NVP(id_capabilities);
    ar & BOOST_SERIALIZATION_NVP(id_perfmon_max);
    ar & BOOST_SERIALIZATION_NVP(id_l1_icache);
    ar & BOOST_SERIALIZATION_NVP(id_l1_dcache);
    ar & BOOST_SERIALIZATION_NVP(id_l2_dcache);
    ar & BOOST_SERIALIZATION_NVP(id_l3_dcache);
    ar & BOOST_SERIALIZATION_NVP(id_l1_itlb);
    ar & BOOST_SERIALIZATION_NVP(id_l1_dtlb);
    ar & BOOST_SERIALIZATION_NVP(id_l2_tlb);

    ar & BOOST_SERIALIZATION_NVP(gpr);
    ar & BOOST_SERIALIZATION_NVP(m_RunTime);
    ar & BOOST_SERIALIZATION_NVP(m_profile);
    ar & BOOST_SERIALIZATION_NVP(m_Stopped);
    ar & BOOST_SERIALIZATION_NVP(debug_ip);
    ar & BOOST_SERIALIZATION_NVP(debug_restart_slot);
    ar & BOOST_SERIALIZATION_NVP(m_instruction_cache_tags);
    ar & BOOST_SERIALIZATION_NVP(m_instruction_cache_data);

    ar & BOOST_SERIALIZATION_NVP(m_DataTranslationCache);
    ar & BOOST_SERIALIZATION_NVP(m_CodeTranslationCache);
}

/***************************************************************************
* register windows/rotation macros
* used inside core class member functions only
***************************************************************************/
#define ROTATE_REG(core, DST, TEMP, REGSOURCE)                      \
    TEMP = REGSOURCE;                                               \
    if (likely(is_rotate_reg(TEMP))) {                              \
        if (unlikely((core).backstore_ctrl.IsOutOfFrame(TEMP))) {   \
            return (core).trigger_register_fault(TEMP);             \
        }                                                           \
        DST = (core).backstore_ctrl.rotate(TEMP);                   \
    } else {                                                        \
        DST = (core).backstore_ctrl.RegStaticToPhys(TEMP);          \
    }                                                               \
    LOG_DEBUG(LOG_REGISTER_DATA)                                    \
        << "reg:" << TEMP                                           \
        << ":" << DST                                               \
        << ":" << (core).gpr[DST];                                  \


#define STATIC_ROTATE_REG(NAME)                                           \
    const u32 r##NAME = cmd.r##NAME();                                    \
    core.cmd.r##NAME = r##NAME;                                           \
    if (likely(is_rotate_reg(r##NAME))) {                                 \
        if (unlikely(core.backstore_ctrl.IsOutOfFrame(r##NAME))) {        \
            return core.trigger_register_fault(r##NAME);                  \
        }                                                                 \
        core.cmd.pr##NAME = core.backstore_ctrl.rotate(r##NAME);          \
    } else {                                                              \
        core.cmd.pr##NAME = core.backstore_ctrl.RegStaticToPhys(r##NAME); \
    }                                                                     \
    LOG_DEBUG(LOG_REGISTER_DATA)                                          \
        << "reg:" << r##NAME                                              \
        << ":" << core.cmd.pr##NAME                                       \
        << ":" << core.gpr[core.cmd.pr##NAME];                            \


#define CHECK_KERNEL_MODE(core)                                     \
    if (unlikely(!core.program_status.IsKernelMode())) {            \
        LOG_ERROR(LOG_EXCEPTION) << "privileged instruction";       \
        return Result::general_protection;                          \
    }

#define CHECK_RESULT_ADDRESS(core, va, result)                      \
    do {                                                            \
        const Result result__ = (result);                           \
        if (unlikely(!result__.continuable())) {                    \
            (void)(core).fault_address.set(va.get_address());       \
            return result__;                                        \
        }                                                           \
    } while (0)


template<typename INDEX>
ALWAYS_INLINE u64 Core::ComputeIndexingAddress(void) const
{
    const u64 index = rc().base();

    if constexpr (std::is_signed<INDEX>::value) {
        // signed indexing: base + scale * sext(index) + disp
        const i64 temp = static_cast<i64>(index);
        return rb().base() + (temp << cmd.scale) + cmd.imm;
    } else {
        // unsigned indexing: base + scale * zext(index + disp)
        const INDEX temp = static_cast<INDEX>(index + cmd.imm);
        return rb().base() + (temp << cmd.scale);
    }
}

ALWAYS_INLINE Result Core::ExecuteJump(AddressSpace& as, u64 target)
{
    LOG_DEBUG(LOG_BRANCH)
        << "ip=" << as.get_decoder().get_address_info(ip.get())
        << " target=" << as.get_decoder().get_address_info(target);

    // save branch source info in int_pip
    int_pip.set(ip.get() | program_status.rs.get());

    program_status.rs.clear(); // avoid bundle partial restarting
    program_status.future.clear();
    ip.set(target);
    return Result::taken_branch;
}

ALWAYS_INLINE
Result
Core::fetch_code(const AddressSpace &as, const PhysAddress pa, size_t len, void *data)
{
    assert(len == ICACHE_LINESIZE);

    // search instruction cache
    const u64 phys_address = pa.get_address();
    const u64 tag = phys_address / ICACHE_LINESIZE;
    size_t const index = tag % m_instruction_cache_data.size();

    const u64 cache_address =
        util::rounddown_pow2<u64>(phys_address, ICACHE_LINESIZE);

    if (unlikely(m_instruction_cache_tags[index] != cache_address)) {
        // icache miss, refill
        pm_l1i_cache_miss.report_event();
        LOG_DEBUG(LOG_ICACHE) << "icache miss: " << fmt::hex(cache_address);
        CHECK_RESULT(as.phys_read(PhysAddress(cache_address),
                          sizeof(m_instruction_cache_data[index]),
                          &m_instruction_cache_data[index]));
        m_instruction_cache_tags[index] = cache_address;
    } else {
        pm_l1i_cache_hit.report_event();
        LOG_DEBUG(LOG_ICACHE) << "icache hit: " << fmt::hex(cache_address);
    }

    memcpy(data, &m_instruction_cache_data[index], len);
    return Result::ok();
}

template<> ALWAYS_INLINE void Core::tlb_hit <InstructionHelper>() { pm_code_tlb_hit.report_event(); }
template<> ALWAYS_INLINE void Core::tlb_miss<InstructionHelper>() { pm_code_tlb_miss.report_event(); }
template<> ALWAYS_INLINE void Core::tlb_hit <DataHelper       >() { pm_data_tlb_hit.report_event(); }
template<> ALWAYS_INLINE void Core::tlb_miss<DataHelper       >() { pm_data_tlb_miss.report_event(); }
template<> ALWAYS_INLINE void Core::tlb_hit <BackstoreHelper  >() { pm_backstore_tlb_hit.report_event(); }
template<> ALWAYS_INLINE void Core::tlb_miss<BackstoreHelper  >() { pm_backstore_tlb_miss.report_event(); }

template<> ALWAYS_INLINE CCoreTranslationCache& Core::ChooseTranslationCache<InstructionHelper>(void) { return m_CodeTranslationCache; }
template<> ALWAYS_INLINE CCoreTranslationCache& Core::ChooseTranslationCache<DataHelper       >(void) { return m_DataTranslationCache; } // both data & backstore are in data-cache
template<> ALWAYS_INLINE CCoreTranslationCache& Core::ChooseTranslationCache<BackstoreHelper  >(void) { return m_DataTranslationCache; } // both data & backstore are in data-cache

template<typename helper>
ALWAYS_INLINE
std::expected<PhysAddress, Result>
Core::TranslateAddress(const AddressSpace &as, const VirtAddress va, u64 requested_rights, u64 unexpected_rights)
{
    if (unlikely(page_table_ctrl.is_real_mode())) {
        LOG_DEBUG(LOG_PAGETABLE) << "va==pa: " << va;
        return PhysAddress(va.get_address());
    }

    LOG_DEBUG(LOG_PAGETABLE)
        << "va=" << va
        << " rights=" << fmt::hex(requested_rights);

    if (unlikely(!page_table_ctrl.is_canonical(va.get_address()))) {
        LOG_ERROR(LOG_PAGETABLE | LOG_EXCEPTION)
            << "noncanonical virtual address=" << va;

        return std::unexpected(helper::invalid_address());
    }

    CCoreTranslationCache& tc = ChooseTranslationCache<helper>();

    const u64 virt_address = va.get_address();
    // u64 ptx[numberOfPagingLevels];
    u64 phys_address;
    const u64 vpn = virt_address >> page_table_ctrl.GetPageOffsetSize();
    TranslationCacheEntry& tce = tc.Find(vpn);

    if (likely(tce.virt_address == vpn)) {
        tlb_hit<helper>();
        phys_address = tce.phys_address;

        LOG_DEBUG(LOG_PAGETABLE)
            << "TLB hit: va=" << fmt::hex(virt_address)
            << " pa=" << fmt::hex(phys_address);
    } else {
        LOG_DEBUG(LOG_PAGETABLE | LOG_EXCEPTION) << "TLB miss: va=" << fmt::hex(virt_address);
        tlb_miss<helper>();
        // walk page table
        phys_address = page_table_ctrl.GetPageTableRootAddress().get_address();
        for (int level = page_table_ctrl.GetNumberOfPagingLevels() - 1; level >= 0; --level) {
            const PhysAddress next_te_pa = page_table_ctrl.get_next_te_pa(virt_address, PhysAddress(phys_address), level);
            u64 next_pta;
            Result result = as.phys_read(next_te_pa, sizeof(next_pta), &next_pta);
            if (unlikely(!result.success())) return std::unexpected(result);

            if (unlikely(!PageTableEntry(next_pta).is_valid())) {
                LOG_ERROR(LOG_PAGETABLE | LOG_EXCEPTION)
                    << "invalid pta: level=" << level
                    << " va=" << fmt::hex(virt_address)
                    << " pta=" << fmt::hex(next_pta);

                return std::unexpected(helper::page_not_present());
            }
            phys_address = next_pta;
        }

        LOG_DEBUG(LOG_PAGETABLE)
            << "walk pt: va=" << fmt::hex(virt_address)
            << " pa=" << fmt::hex(phys_address);

        tce.virt_address = vpn;
        tce.phys_address = phys_address;
    }

    // check access
    if (unlikely((phys_address & (requested_rights | unexpected_rights)) != requested_rights)) {
        LOG_DEBUG(LOG_PAGETABLE | LOG_EXCEPTION)
                  << "requested rights error: virt_address=" << fmt::hex(virt_address)
                  << " requested_rights=" << fmt::hex(requested_rights)
                  << " unexpected_rights=" << fmt::hex(unexpected_rights)
                  << " current_rights=" << fmt::hex(phys_address & VM_PAGE_RIGHT_MASK);

        return std::unexpected(helper::access_right());
    }

    const u64 page_offset = page_table_ctrl.ComputePageOffset(virt_address);

    // reconstruct
    // u64 raddress = page_offset;

    //for(int i = page_table_ctrl.GetNumberOfPagingLevels() - 1; i >= 0; --i) {
    //   raddress |= u64(idx[i]) << (page_table_ctrl.GetPageOffsetSize() + i * GetBitsPerPageIndex());
    //}

    //LOG_DEBUG(LOG_PAGETABLE) << "reconstruction=" << fmt::hex(raddress)
    //          << " " << fmt::hex(page_table_ctrl.compute_canonical_address(raddress)) << std::endl;

    phys_address = (phys_address & VM_PAGE_PHYS_ADDRESS_MASK) | page_offset;

    LOG_DEBUG(LOG_PAGETABLE)
        << "page_offset=" << fmt::hex(page_offset)
        << " result=" << fmt::hex(phys_address);

    return PhysAddress(phys_address);
}

} // namespace postrisc
