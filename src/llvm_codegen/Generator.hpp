#pragma once

#include "arch/isa.hpp"
#include "disassembler/Decoder.hpp"
#include "immediates.hpp"

#define DECLARE_CODEGEN_HANDLERS(X) \
    X(AtomicFences, "") \
    X(AtomicLoads, "") \
    X(AtomicStores, "") \
    X(AtomicSwaps, "") \
    X(AtomicCompareSwaps, "") \
    X(AtomicLoadOps, "") \
    X(AtomicStoreOps, "") \
    X(BitCast, "") \
    X(BinaryRegImmI32, "") \
    X(BinaryRegImmU32, "") \
    X(BinaryRegImmI64, "") \
    X(BinaryRegImmU64, "") \
    X(BinaryRegImmI128, "") \
    X(BinaryRegImmU128, "") \
    X(BranchCompareRegReg, "") \
    X(BranchCompareImmI32, "") \
    X(BranchCompareImmI64, "") \
    X(BranchCompareImmI128, "") \
    X(BranchCompareImmU32, "") \
    X(BranchCompareImmU64, "") \
    X(BranchCompareImmU128, "") \
    X(BranchCompareZero, "") \
    X(BranchOnBit, "") \
    X(BuildVector, "") \
    X(SwitchTable, "") \
    X(SwitchTableNonzero, "") \
    X(BuiltinNoArgs, "") \
    X(BuiltinSpecialRegs, "") \
    X(BuiltinUnary, "") \
    X(BuiltinBinary, "") \
    X(BuiltinTernary, "") \
    X(DividePow2, "") \
    X(Mov2, "") \
    X(BitSelect, "") \
    X(ComputedGoto, "") \
    X(FpBranchCompare, "-mllvm=--postrisc-enable-nullification=0") \
    X(FpBranchCompareGoto, "-mllvm=--postrisc-enable-nullification=0") \
    X(FpBranchCompareStrict, "-ffp-model=strict -mllvm=--postrisc-enable-nullification=0") \
    X(FpUnary, "-Xclang -fnative-half-type") \
    X(FpUnaryRm, "-Xclang -fnative-half-type") \
    X(FpBinary, "-Xclang -fnative-half-type") \
    X(FpBinaryRm, "-Xclang -fnative-half-type") \
    X(FpTernary, "-Xclang -fnative-half-type") \
    X(FpTernaryRm, "-Xclang -fnative-half-type") \
    X(FpStrict, "-ffp-model=strict") \
    X(FpClassifyF16, "-ffp-model=strict -Xclang -fnative-half-type") \
    X(FpClassifyF32, "-ffp-model=strict -Xclang -fnative-half-type") \
    X(FpClassifyF64, "-ffp-model=strict -Xclang -fnative-half-type") \
    X(FpClassifyF128, "-ffp-model=strict -Xclang -fnative-half-type") \
    X(FunctionPointer, "") \
    X(IntUnary, "") \
    X(IntBinary, "") \
    X(IntAlignUpU64, "") \
    X(IntDeposit32, "") \
    X(IntDeposit64, "") \
    X(IntTernary, "") \
    X(NullificationOnBit, "-mllvm=--postrisc-enable-nullification=1") \
    X(NullifyCompareRegReg, "-mllvm=--postrisc-enable-nullification=1") \
    X(NullifyCompareImmI32, "-mllvm=--postrisc-enable-nullification=1") \
    X(NullifyCompareImmI64, "-mllvm=--postrisc-enable-nullification=1") \
    X(NullifyCompareImmI128, "-mllvm=--postrisc-enable-nullification=1") \
    X(NullifyCompareImmU32, "-mllvm=--postrisc-enable-nullification=1") \
    X(NullifyCompareImmU64, "-mllvm=--postrisc-enable-nullification=1") \
    X(NullifyCompareImmU128, "-mllvm=--postrisc-enable-nullification=1") \
    X(NullifyCompareZero, "-mllvm=--postrisc-enable-nullification=1") \
    X(NullifyFpCompare, "-mllvm=--postrisc-enable-nullification=1") \
    X(NullifyFpCompareStrict, "-ffp-model=strict -mllvm=--postrisc-enable-nullification=1") \
    X(StackArray, "") \
    X(LoadBase, "") \
    X(StoreBase, "") \
    X(LoadStorePostInc, "-mllvm=--postrisc-enable-pre-post-update=1") \
    X(LoadGlobalSmall, "-mcmodel=small") \
    X(StoreGlobalSmall, "-mcmodel=small") \
    X(LoadGlobalMedium, "-mcmodel=medium") \
    X(StoreGlobalMedium, "-mcmodel=medium") \
    X(LoadGlobalLarge, "-mcmodel=large") \
    X(StoreGlobalLarge, "-mcmodel=large") \
    X(LoadStoreTlsSmallLocalExec, "-mcmodel=small -ftls-model=local-exec") \
    X(LoadStoreTlsSmallLocalDynamic, "-mcmodel=small -ftls-model=local-dynamic") \
    X(LoadStoreTlsSmallGlobalDynamic, "-mcmodel=small -ftls-model=global-dynamic") \
    X(LoadStoreTlsSmallInitialExec, "-mcmodel=small -ftls-model=initial-exec") \
    X(LoadStoreTlsSmallDefault, "-mcmodel=small") \
    X(LoadStoreTlsMediumLocalExec, "-mcmodel=medium -ftls-model=local-exec") \
    X(LoadStoreTlsMediumLocalDynamic, "-mcmodel=medium -ftls-model=local-dynamic") \
    X(LoadStoreTlsMediumGlobalDynamic, "-mcmodel=medium -ftls-model=global-dynamic") \
    X(LoadStoreTlsMediumInitialExec, "-mcmodel=medium -ftls-model=initial-exec") \
    X(LoadStoreTlsMediumDefault, "-mcmodel=medium") \
    X(LoadStoreTlsLargeLocalExec, "-mcmodel=large  -ftls-model=local-exec") \
    X(LoadStoreTlsLargeLocalDynamic, "-mcmodel=large  -ftls-model=local-dynamic") \
    X(LoadStoreTlsLargeGlobalDynamic, "-mcmodel=large  -ftls-model=global-dynamic") \
    X(LoadStoreTlsLargeInitialExec, "-mcmodel=large  -ftls-model=initial-exec") \
    X(LoadStoreTlsLargeDefault, "-mcmodel=large") \


namespace postrisc {
namespace llvm {

enum CodegenHandlerType : u8 {
#define XXX(NAME, OPTIONS) codegen_handler_##NAME,
    DECLARE_CODEGEN_HANDLERS(XXX)
#undef XXX
};

enum ValueType : u8 {
     BOOL, VOID, PVOID, IB, UB, IH, UH, IW, UW, ID, UD, IQ, UQ, FH, FS, FD, FQ, FX,
     VIB, VIH, VIW, VUB, VUH, VUW, VID, VUD, VFH, VFS, VFD
};
std::string_view ValueType2Str(ValueType type);

ALWAYS_INLINE std::ostream& operator<<(std::ostream& out, ValueType type)
{
    return out << ValueType2Str(type);
}

enum CodeModel : u8 {
    SMALL,
    MEDIUM,
    LARGE,
    DefaultModel = SMALL
};
enum ThreadModel : u8 {
    LocalExec,
    LocalDynamic,
    GlobalDynamic,
    InitialExec,
    DefaultTLS
};

struct func_info {
    char           name[16];
    EInstructionID insn;
    ValueType      type;
    char           c_fragment[32];
    int            offset;
};

class Generator {
public:
    int Run(const std::string& path);
    void used(EInstructionID insn);

private:
    static const char CHECK_LABEL[];
    static const char CHECK[];
    static const char CHECK_NEXT[];
    static const char CHECK_EMPTY[];

    void StartFile(std::ostream& out, const std::string_view params);

    void LoadGlobal(std::ostream& out, CodeModel cm);
    void StoreGlobal(std::ostream& out, CodeModel cm);
    void LoadStoreTLS(std::ostream& out, CodeModel cm, ThreadModel tm);

    void CompareRegRegAndBranchOrNullify(std::ostream& out, bool nullify);
    void CompareRegBitAndBranchOrNullify(std::ostream& out, bool nullify);
    void CompareFpRegRegAndBranchOrNullify(std::ostream& out, bool nullify);

    void FpClassify(std::ostream& out, EInstructionID insn, ValueType type);

    template<typename TYPE>
    void CompareImmediateAndBranchOrNullify(std::ostream& out, const std::span<const func_info> tests, bool nullify);

    template<typename ITYPE, typename UTYPE>
    void BinaryRegImm(std::ostream& out, const std::span<const func_info> tests);

    template<typename ITYPE, typename UTYPE>
    void BinaryRegImmCase(std::ostream& out, const func_info& test, const imm_data<ITYPE>& imm, const std::string& name);

    void Deposit(std::ostream& out, int size);

    void NoArgs(std::ostream& out, std::string_view name, EInstructionID insn,
            ValueType dst_type,
            std::string_view args, std::string_view fragment);
    void Unary(std::ostream& out, std::string_view name, EInstructionID insn,
            ValueType dst_type, ValueType src1_type,
            std::string_view args, std::string_view fragment);
    void Binary(std::ostream& out, std::string_view name, EInstructionID insn,
            ValueType dst_type, ValueType src1_type, ValueType src2_type,
            std::string_view args, std::string_view fragment);
    void Ternary(std::ostream& out, std::string_view name, EInstructionID insn,
            ValueType dst_type, ValueType src1_type, ValueType src2_type, ValueType src3_type,
            std::string_view args, std::string_view fragment);

    void UnaryRm(std::ostream& out, EInstructionID insn, ValueType dst_type, ValueType src1_type,
            std::string_view args, std::string_view fragment);
    void BinaryRm(std::ostream& out, EInstructionID insn, ValueType dst_type, ValueType src1_type, ValueType src2_type,
            std::string_view args, std::string_view fragment);
    void TernaryRm(std::ostream& out, EInstructionID insn, ValueType dst_type, ValueType src1_type, ValueType src2_type, ValueType src3_type,
            std::string_view args, std::string_view fragment);

#define XXX(NAME, OPTIONS) void NAME(std::ostream& out);
    DECLARE_CODEGEN_HANDLERS(XXX)
#undef XXX

    std::array<bool, INSTRUCTION_LIST_SIZE> m_used{};

};

#define CODEGEN_HANDLER(NAME) void Generator::NAME(std::ostream& out)

class InsnCounter {
public:
    InsnCounter(Generator* generator, EInstructionID insn) : m_insn(insn) {
         generator->used(m_insn);
    }

    friend std::ostream& operator<<(std::ostream& out, const InsnCounter& r) {
        return out << r.m_insn;
    }

private:
    EInstructionID  m_insn;
};

} // namespace llvm
} // namespace postrisc
