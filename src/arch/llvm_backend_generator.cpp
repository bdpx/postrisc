#include "util/common.hpp"
#include "isa.hpp"
#include "opcode.hpp"

/***********************************************************************
* llvm tablegen generator
***********************************************************************/

namespace postrisc {

static void tablegen_general_registerfile(std::ostream& out)
{
    size_t const NBITS = bits_per_register;
    size_t const SIZE = (1 << NBITS);

    out << "\n\n"
        "def gpr_reg : GenericEnum {\n"
        "  let FilterClass = \"gpr_reg\";\n"
        "  let NameField = \"name\";\n"
        "  let ValueField = \"value\";\n"
        "}\n"
        "\n"
        "class gpr_reg<bits<" << NBITS << "> val, string s> {\n"
        "  string name = NAME;\n"
        "  string mnem = s;\n"
        "  bits<" << NBITS << "> value = val;\n"
        "}\n\n";

    for (size_t i = 0; i < SIZE; i++) {
        const std::string_view name = EnumHelper<EGeneralRegister>::name(static_cast<EGeneralRegister>(i));
        out << "def gpr_reg_" << name << ": gpr_reg<" << i << ", \"" << name << "\">;\n";
    }
}

static void tablegen_special_registerfile(std::ostream& out)
{
    size_t const NBITS = bits_per_special_register;

    out << "\n\n"
        "class spr_reg<bits<" << NBITS << "> val, string s> {\n"
        "  string name = NAME;\n"
        "  string mnem = s;\n"
        "  bits<" << NBITS << "> value = val;\n"
        "}\n"
        "\n"
        "def SpecialRegister : GenericEnum {\n"
        "  let FilterClass = \"spr_reg\";\n"
        "  let NameField = \"name\";\n"
        "  let ValueField = \"value\";\n"
        "}\n"
        "\n"
        "def SpecialRegisterTable : GenericTable {\n"
        "  let FilterClass = \"spr_reg\";\n"
        "  let Fields = [\"value\", \"mnem\"];\n"
        "}\n"
        "\n"
        "def lookupSpecialRegisterByName : SearchIndex {\n"
        "  let Table = SpecialRegisterTable;\n"
        "  let Key = [\"mnem\"];\n"
        "}\n"
        "\n"
        "def lookupSpecialRegisterByIndex : SearchIndex {\n"
        "  let Table = SpecialRegisterTable;\n"
        "  let Key = [\"value\"];\n"
        "}\n\n";

    for (const ESpecialRegister reg : EnumHelper<ESpecialRegister>::range()) {
        const std::string_view name = EnumHelper<ESpecialRegister>::name(reg);
        out << "def spr_reg_" << name << ": spr_reg<" << static_cast<u32>(reg) << ", \"" << name << "\">;\n";
    }
}

template<class TABLE>
static void
tablegen_opcodes(std::ostream& out, const TABLE& opcode_names, std::string_view class_name)
{
    const u32 nbits = opcode_names.nbits;

    out << "\n\n";
    out << "class " << class_name << "<bits<" << nbits << "> val, string _mnem> {\n"
           "    bits<" <<  nbits << "> value = val;\n"
           "    string mnem = _mnem;\n"
           "}\n\n";

    for (size_t i = 0; i < opcode_names.size(); i++) {
        if (opcode_names[i] != insn_illegal) {
            out << "def opcode_" << to_string(opcode_names[i])
                << ": " << class_name
                << "<" << i << ", \"" << to_string(opcode_names[i]) << "\">;\n";
        }
    }
}

static void tablegen_opcodes(std::ostream& out)
{
    tablegen_opcodes(out, Encoding::opx_opcode,  "opcode_opx");

    tablegen_opcodes(out, Encoding::opx_fused,   "fused_opx");
    // fused subcodes
    tablegen_opcodes(out, Encoding::opx_nulh,    "nulh_opx");
    tablegen_opcodes(out, Encoding::opx_nulw,    "nulw_opx");
    tablegen_opcodes(out, Encoding::opx_nuld,    "nuld_opx");
    tablegen_opcodes(out, Encoding::opx_nulq,    "nulq_opx");

    tablegen_opcodes(out, Encoding::opx_misc,    "misc_opx");
    tablegen_opcodes(out, Encoding::opx_raopx,   "raopx_opx");
    tablegen_opcodes(out, Encoding::opx_brh,     "brh_opx");
    tablegen_opcodes(out, Encoding::opx_brw,     "brw_opx");
    tablegen_opcodes(out, Encoding::opx_brd,     "brd_opx");
    tablegen_opcodes(out, Encoding::opx_brq,     "brq_opx");
    tablegen_opcodes(out, Encoding::opx_loop,    "loop_opx");

    tablegen_opcodes(out, Encoding::opx_memxsd,  "memxsd_opx");
    tablegen_opcodes(out, Encoding::opx_memxud,  "memxud_opx");
    tablegen_opcodes(out, Encoding::opx_memxsw,  "memxsw_opx");
    tablegen_opcodes(out, Encoding::opx_memxuw,  "memxuw_opx");

    tablegen_opcodes(out, Encoding::opx_fmah,    "fmah_opx");
    tablegen_opcodes(out, Encoding::opx_fmas,    "fmas_opx");
    tablegen_opcodes(out, Encoding::opx_fmad,    "fmad_opx");
    tablegen_opcodes(out, Encoding::opx_fmaq,    "fmaq_opx");
}


static void generate_fixed_interrupts(std::ostream& out)
{
    out <<
    "\n\n"
    "def FixedInt : GenericEnum {\n"
    "  let FilterClass = \"fixed_int_opx\";\n"
    "  let NameField = \"mnem\";\n"
    "  let ValueField = \"value\";\n"
    "}\n\n";

    out <<
    "class fixed_int_opx<bits<" << 5 << "> val, string _mnem> {\n"
    "  bits<" << 5 << "> value = val;\n"
    "  string mnem = _mnem;\n"
    "}\n\n";

    for (const EFixedInterrupt& value : EnumHelper<EFixedInterrupt>::range()) {
        const std::string_view name = EnumHelper<EFixedInterrupt>::name(value);
        out << "def fixed_int_" << name << " : fixed_int_opx<" << static_cast<u32>(value) << ", \"fixed_int_" << name << "\">;\n";
    }
}

static void generate_rounding_modes(std::ostream& out)
{
    out <<
    "\n\n"
    "def RoundingMode : GenericEnum {\n"
    "  let FilterClass = \"rounding_mode_opx\";\n"
    "  let NameField = \"mnem\";\n"
    "  let ValueField = \"value\";\n"
    "}\n\n";

    out <<
    "class rounding_mode_opx<bits<" << static_cast<u32>(bits_per_rounding_mode) << "> val, string _mnem> {\n"
    "  bits<" << static_cast<u32>(bits_per_rounding_mode) << "> value = val;\n"
    "  string mnem = _mnem;\n"
    "}\n\n";

    static const struct {
        RoundingMode rounding_mode;
        char name[4];
    } values[] = {
        { RoundingMode::RNE, "RNE" },
        { RoundingMode::RTZ, "RTZ" },
        { RoundingMode::RDN, "RDN" },
        { RoundingMode::RUP, "RUP" },
        { RoundingMode::RMM, "RMM" },
        { RoundingMode::RNO, "RNO" },
        { RoundingMode::RTO, "RTO" },
        { RoundingMode::DYN, "DYN" },
    };

    for (const auto& value : values) {
        std::string_view name = RoundingMode2Str(value.rounding_mode);
        out << "def rounding_mode_" << name << " : rounding_mode_opx<" << static_cast<u32>(value.rounding_mode) << ", \"RM_" << value.name << "\">;\n";
    }
}

static void generate_memory_orderings(std::ostream& out)
{
    out <<
    "\n\n"
    "def MemoryOrdering : GenericEnum {\n"
    "  let FilterClass = \"memory_ordering_opx\";\n"
    "  let NameField = \"mnem\";\n"
    "  let ValueField = \"value\";\n"
    "}\n\n";

    out <<
    "class memory_ordering_opx<bits<" << static_cast<u32>(bits_per_memory_ordering) << "> val, string _mnem> {\n"
    "  bits<" << static_cast<u32>(bits_per_memory_ordering) << "> value = val;\n"
    "  string mnem = _mnem;\n"
    "}\n\n";

    static const struct {
        MemoryOrdering ordering;
        char name[16];
    } values[] = {
        { MemoryOrdering::RELAXED, "RELAXED" },
        { MemoryOrdering::ACQUIRE, "ACQUIRE" },
        { MemoryOrdering::RELEASE, "RELEASE" },
        { MemoryOrdering::ACQ_REL, "ACQ_REL" },
        { MemoryOrdering::SEQ_CST, "SEQ_CST" },
    };

    for (const auto& value : values) {
        std::string_view name = MemoryOrdering2Str(value.ordering);
        out << "def memory_ordering_" << name << " : memory_ordering_opx<" << static_cast<u32>(value.ordering) << ", \"" << value.name << "\">;\n";
    }
}

static void generate_fp_classify_flags(std::ostream& out)
{
    out <<
    "\n\n"
    "def FpClassifyFlag : GenericEnum {\n"
    "  let FilterClass = \"classify_flag_opx\";\n"
    "  let NameField = \"Name\";\n"
    "  let ValueField = \"value\";\n"
    "}\n\n";

    out <<
    "class classify_flag_opx<bits<" << static_cast<u32>(bits_per_update_stride) << "> val> {\n"
    "  bits<" << static_cast<u32>(bits_per_update_stride) << "> value = val;\n"
    "  string Name = NAME;\n"
    "}\n\n";

    static const struct {
        fpu::FClassMask ordering;
        char name[20];
    } values[] = {
#define X(NAME) { fpu::FClassMask::NAME, #NAME },
        X(SignalingNaN)
        X(QuietNaN)
        X(NegativeInfinity)
        X(NegativeNormal)
        X(NegativeSubnormal)
        X(NegativeZero)
        X(PositiveZero)
        X(PositiveSubnormal)
        X(PositiveNormal)
        X(PositiveInfinity)
    };

    for (const auto& value : values) {
        out << "def " << value.name << " : classify_flag_opx<" << static_cast<u32>(value.ordering) << ">;\n";
    }
}

int
Encoding::LLVMTableGenGenerateEncoding(std::ostream& out)
{
    out <<
        "//===-- PostriscInstrEncoding.td - Postrisc Instruction Encoding -*- tablegen -*-===//\n"
        "//\n"
        "//                     The LLVM Compiler Infrastructure\n"
        "//\n"
        "// This file is distributed under the University of Illinois Open Source\n"
        "// License. See LICENSE.TXT for details.\n"
        "// Autogenerated. Do not edit.\n"
        "//\n"
        "//===----------------------------------------------------------------------------===//\n";

    tablegen_opcodes(out);
    tablegen_general_registerfile(out);
    tablegen_special_registerfile(out);
    generate_fixed_interrupts(out);
    generate_rounding_modes(out);
    generate_memory_orderings(out);
    generate_fp_classify_flags(out);
    return 0;
}

} // namespace postrisc
