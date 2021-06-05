#include "util/common.hpp"
#include "Bundle.hpp"
#include "opcode.hpp"
#include "isa.hpp"

namespace postrisc {

enum EInstructionHardwareType : u8 {
    instr_htype_sw,    // assembler pseudo-instructions
    instr_htype_hw,    // true hardware
    instr_htype_last
};

#define X_NAME(name, code, subset, format, descr) { insn_##name, descr },
static const constexpr auto inst_descr = createSortedNameTable(
    []() { return std::to_array<NameInfo<EInstructionID>>({ DECLARE_INSN_TABLE(X_NAME) { insn_illegal, "illegal instruction" } }); },
    [](size_t N) -> size_t { return N; },
    []() { return std::string_view("?"); }
    );
#undef X_NAME

/*****************************************************************************
* instruction field types
*****************************************************************************/
static const struct {
    char cssclass[4];
    char descr[44];
} field_types[] = {
#define INSN_FIELDTYPE_NAME_X(name, descr) { #name, descr },
    DECLARE_INST_FIELD_TYPES(INSN_FIELDTYPE_NAME_X)
};

/******************************************************************************
* instruction fields data
******************************************************************************/
static const struct {
    EInstructionSize       size;
    EInstructionOffset     disp;
    EInstructionFieldKind  type;
    char                   name[13];
} inst_field_data[] = {
#define INSTRUCTION_FIELD_DATA_X(field, size, disp, fieldtype, inst_name, descr) \
    { size, disp, inst_fieldtype_##fieldtype, inst_name },

    DECLARE_INSTRUCTION_FIELDS(INSTRUCTION_FIELD_DATA_X)
};

/******************************************************************************
* instructions formats
******************************************************************************/
static const struct {
    EInstructionField fields[8];
    char              name[16];
} inst_formats[] = {
#define INSTRUCTION_FORMAT_NAME_X(name, extname, descr, format, txt) { format, #name },
    DECLARE_INSTRUCTION_FORMATS(INSTRUCTION_FORMAT_NAME_X)
};

static const char instr_subset_name[instr_subset_last][12] =
{
#define INSTRUCTION_SUBSET_NAME_X(name) #name,
    DECLARE_INSTRUCTION_SUBSETS(INSTRUCTION_SUBSET_NAME_X)
};

enum Chapter {
    chap_registers,
    chap_fields,
    chap_formats,
    chap_syntax,
    chap_instructions,
    chap_opcodes,
    chap_statistic,
    chap_fixed_interrupts,
    chap_last
};

std::string_view ChapterTitle(Chapter chapter)
{
    switch (chapter) {
        case chap_registers:         return "Register files";
        case chap_fixed_interrupts:  return "Fixed interrupts";
        case chap_fields:            return "Instruction fields/arguments";
        case chap_formats:           return "Instruction formats";
        case chap_syntax:            return "Instruction mnemonics and syntax";
        case chap_instructions:      return "Instruction encoding";
        case chap_opcodes:           return "Opcode groups";
        case chap_statistic:         return "Instruction set statistic";
        case chap_last: break;
    }
    assert(!"unknown chapter");
    __builtin_unreachable();
}

static void WriteColorMap(std::ostream& out)
{
    // hue(0-360, 0 is red, 120 is green, 240 is blue)
    // saturation (0-100%)
    // lightness (0-100%)

    std::array<u32, instr_subset_last> hues;
    for (size_t i = 0; i < hues.size(); i++) {
        hues[i] = ((i * 360) / hues.size()) % 360;
    }

    out << "<style type=\"text/css\">\n";
    for (size_t i = 0; i < sizearray(instr_subset_name); i++) {
        out << "td." << instr_subset_name[i]
            << " {text-align:center; color:rgb(40,10,40); background-color:hsl(" << hues[i] << ",98%,80%); }\n";
    }
    out << "</style>\n";
}

static void chaptertitle(std::ostream& out, Chapter chapter_id)
{
    out << "<h2 id=\"chapter_" << static_cast<u32>(chapter_id) << "\">" << ChapterTitle(chapter_id) << "</h2>\n";
}

static void general_registerfile(std::ostream& out, std::string_view descr)
{
    int const size = 1 << bits_per_register;

    out << "<table width=\"95%\">\n"
           "<caption>" << descr << "</caption>\n";

    for (int i = 0; i < size; i++) {
        if ((i & 7) == 0) out << "<tr>\n";
        out << "<td class=\"" << field_types[inst_fieldtype_gpr].cssclass << "\">"
            << EnumHelper<EGeneralRegister>::name(static_cast<EGeneralRegister>(i)) << "</td>\n";
        if ((i & 7) == 7) out << "</tr>\n";
    }

    out << "</table>\n"
           "<p></p>\n";
}

static void special_registerfile(std::ostream& out, std::string_view descr)
{
#define X_NAME(value, name, descr) { reg_ ## name, descr },
static const constexpr auto s_descr = createSortedNameTable(
    []() { return std::to_array<NameInfo<ESpecialRegister>>({ DECLARE_SPECIAL_REGISTERS(X_NAME) }); },
    [](size_t N) -> size_t { return std::max<size_t>(N, 1 << bits_per_special_register); },
    []() { return std::string_view("?"); }
    );
#undef X_NAME

    out << "<table>\n"
           "<caption>" << descr << " (" << EnumHelper<ESpecialRegister>::range().size() << ")</caption>\n";

    out << "<tr>\n";
    out << "<th>index</th>\n";
    out << "<th>name</th>\n";
    out << "<th>description</th>\n";
    out << "</tr>\n";

    for (const ESpecialRegister reg : EnumHelper<ESpecialRegister>::range()) {
        out << "<tr>\n";
        out << "<td>" << static_cast<u32>(reg) << "</td>";
        out << "<td>" << EnumHelper<ESpecialRegister>::name(reg) << "</td>\n";
        out << "<td>" << s_descr.name(reg) << "</td>\n";
        out << "</tr>\n";
    }

    out << "</table>\n"
           "<p></p>\n";
}

template<class TABLE>
size_t codetable(std::ostream& out, const TABLE& names, const std::string_view anchor, std::string_view descr)
{
    size_t imp = 0, maxint = 0;
    const size_t row_size = 8;
    // const int nbits = util::ilog2(names.size());

    const size_t mask = std::min(names.size(), row_size) - 1;

    for (size_t i = 0; i < names.size(); i++) {
        if (names[i] != insn_illegal) {
           imp++;
           maxint = i;
        }
    }
    maxint = (maxint + row_size) & ~(row_size - 1);

    out <<  "<div id=\"" << anchor << "_table\"></div>\n"
            "<table width=\"100%\">\n"
            "<caption>" << descr << " (" << imp << " from " << names.size() << ")</caption>\n";

    for (size_t i = 0; i < names.size(); i++) {
        if ((i & mask) == 0)
           out << "<tr>\n";
        const EInstructionID mnem = names[i];
        if (mnem != insn_illegal) {
           const EInstructionSubset subset = asm_info[mnem].subset;
           out << "<td class=\"" << instr_subset_name[subset] << "\">";
           out << "<a href=\"#" << mnem;
           if (subset == instr_subset_group)
              out << "_table";
           out << "\">" << mnem << "</a><br/>";
        } else {
           out << "<td class=\"res\">reserved<br/>";
        }
        out << i << "</td>\n"; //<< ' ' << fmt::bin(i, nbits, false)
        if ((i & mask) == mask)
           out << "</tr>\n";
    }

    out << "</table>\n"
           "<p></p>\n";
    return (imp);
}

static void generate_fixed_interrupts(std::ostream& out)
{
    out << "<table>\n"
           "<caption>Fixed interrupts (" << EnumHelper<EFixedInterrupt>::range().size() << ")</caption>\n";

    out << "<tr>\n";
    out << "<th>index</th>\n";
    out << "<th>name</th>\n";
    out << "</tr>\n";

    for (const EFixedInterrupt& value : EnumHelper<EFixedInterrupt>::range()) {
        out << "<tr>\n";
        out << "<td>" << static_cast<u32>(value) << "</td>";
        out << "<td>" << EnumHelper<EFixedInterrupt>::name(value) << "</td>\n";
        out << "</tr>\n";
    }

    out << "</table>\n"
           "<p></p>\n";
}

/*************************************************************************
* this function print html assembler help
*************************************************************************/
int Encoding::GenerateHtml(std::ostream& out)
{
    xhtml_header(out, ARCH_NAME " virtual processor instruction set",
                      ARCH_NAME " virtual processor instruction set generated manual", WriteColorMap);

    // content
    out << "<ul>\n";
    for (size_t i = 0; i < chap_last; i++) {
        out << "<li class=\"link\"><a href=\"#chapter_" << i << "\">" << ChapterTitle(static_cast<Chapter>(i)) << "</a></li>\n";
    }
    out << "</ul>\n";

    /****************************************************************************
    * register files
    ****************************************************************************/

    chaptertitle(out, chap_registers);
    general_registerfile(out, "General purpose 128-bit registers");
    special_registerfile(out, "Special purpose registers");

    /****************************************************************************
    * instructions fields/arguments
    ****************************************************************************/
    chaptertitle(out, chap_fields);

    out << "<ul>\n"
         "<li>opcode - main operation code</li>\n"
         "<li>opx - extended operation code</li>\n"
         "<li>ra,rb,rc,rd - general registers r0&hellip;r119, g0&hellip;g3, tp, fp, sp, gz</li>\n"
         "<li>sb,sc,se,sd - shift value 0&hellip;63</li>\n"
         "<li>vcount,andmask,ormask - value 0&hellip;127</li>\n"
         "<li>simmx(y) - x (or y) bit length immediate (sign extended to 64 bit value)</li>\n"
         "<li>uimmx(y) - x (or y) bit length immediate (zero extended to 64 bit value)</li>\n"
         "<li>simmNx16 - N bit length code label (16 byte aligned)</li>\n"
         "<li>scale - 3-bit scaling shift value</li>\n"
         "<li>dy,dn - predication block size for `yes` and `no` variants</li>\n"
         "<li>framesize - register window size</li>\n"
         "<li>rm - rounding mode</li>\n"
         "<li>mo - memory ordering</li>\n"
         "<li>sext,zext - sign/zero extended</li>\n"
         "<li>* - instruction alias</li>\n"
         "</ul>\n";

    out << "<table width=\"60%\">\n"
        "<caption>color descriptions for instruction fields:</caption>\n";

    for (int i = 0; i < inst_fieldtype_last; i++) {
        out << "<tr><td class=\"" << field_types[i].cssclass << "\">"
            << field_types[i].descr << "</td></tr>\n";
    }
    out << "</table>\n";

    /****************************************************************************
    * machine instruction formats
    ****************************************************************************/

    const size_t table_width = 99; // percent
    const size_t name_width = 16; // percents

    chaptertitle(out, chap_formats);

    // bundle formats
    out <<
        "<table width=\"86%\">\n"
        "<caption>bundle formats:</caption>\n"
        "<thead><tr>\n"
        "<th>slot 3<br/>(" << bits_per_slot << " bits)</th>"
        "<th>slot 2<br/>(" << bits_per_slot << " bits)</th>"
        "<th>slot 1<br/>(" << bits_per_slot << " bits)</th>"
        "<th style=\"width:12%\">template<br/>(" << bits_per_bundle_template << " bits)</th>\n"
        "</tr></thead><tbody>\n"
        "<tr><td class=\"gpr\">short 3</td>"
          "<td class=\"gpr\">short 2</td>"
          "<td class=\"gpr\">short 1</td>"
          "<td class=\"imm\">00</td></tr>\n"
        "<tr><td class=\"tdb\" colspan=\"2\">long 2</td>"
          "<td class=\"gpr\">short 1</td>"
          "<td class=\"imm\">01</td></tr>\n"
        "<tr><td class=\"gpr\">short 2</td>"
          "<td class=\"tdb\" colspan=\"2\">long 1</td>"
          "<td class=\"imm\">10</td></tr>\n"
        "<tr><td class=\"res\" colspan=\"3\">very long</td>"
          "<td class=\"imm\">11</td></tr>\n"
        "</tbody></table>\n";

    out << "<table width=\"" << table_width << "%\">\n"
        "<caption>slot formats:</caption>\n"
        "<tr>\n"
        "<td class=\"bit\" rowspan=\"2\" style=\"width:" << name_width << "%\">format<br/>name</td>\n"
        "<td class=\"bit\" colspan=\"42\">bit numbers</td>\n"
        "</tr>\n"

    "<tr>\n";
    for (int pos = bits_per_slot - 1; pos >= 0; pos--) {
        out << "<td class=\"bit\">" << pos << "</td>\n";
    }
    out << "</tr>\n";

    for (const auto& format : inst_formats) {
        out << "<tr><td>" << format.name << "</td>\n"
            "<td class=\"" << field_types[inst_fieldtype_opc].cssclass
            << "\" colspan=\"" << static_cast<u32>(bits_per_opcode) << "\">opcode</td>\n";

        for (size_t pos=disp_opcode, i=0; pos>0 && i < sizearray(format.fields); i++) {
            const EInstructionField     field      = format.fields[i];
            const EInstructionSize      field_size = inst_field_data[field].size;
            const EInstructionFieldKind field_type = inst_field_data[field].type;
            if (field_size > 0) {
               pos -= field_size;
               out << "<td class=\"" << field_types[field_type].cssclass
                   << "\" colspan=\"" << static_cast<u32>(field_size) << "\">"
                   << inst_field_data[field].name << "</td>\n";
               //assert(inst_field_data[field].disp == disp_unknown ||
               //       inst_field_data[field].disp == pos);
            }
        }
        out << "</tr>\n";
    }
    out << "</table>\n";

    /****************************************************************************
    * assembler instructions
    ****************************************************************************/

    chaptertitle(out, chap_syntax);
    out <<
        "<table>\n"
        "<thead>\n"
        "<tr>\n"
        "<th>group</th>\n"
        "<th>syntax</th>\n"
        "<th>description</th>\n"
        "</tr>\n"
        "</thead>\n"
        "<tbody>\n";

    for (const EInstructionID inst : EnumHelper<EInstructionID>::sorted_range()) {
        const EInstructionSubset subset = asm_info[inst].subset;
        if (subset == instr_subset_group)
            continue;

        out << "<tr><td>" << instr_subset_name[subset] << "</td>"
               "<td><a href=\"#" << inst << "\">" << inst << "</a>";

        const EInstructionAssemblerFormat format = asm_info[inst].sw_format;

        for (const EInstructionField field : asm_fmt_field[format]) {
            if (field == cf_none)
                break;
            switch (field) {
            case cf_lprefix:
                out << '.';
                break;
            case cf_argsdelimiter:
                out << ' ';
                break;
            case cf_optional_memory_ordering:
                out << ',';
                break;
            case cf_rounding_mode:
                out << ',';
                break;
            default:
                break;
            }
            out << inst_field_data[field].name;
        }
        out << "</td><td>" << inst_descr.name(inst);

        EInstructionID realInsnId = InstructionSingle(asm_info[inst].tmplt).decode();
        if (inst != realInsnId) {
            out << "*";
        }

        out << "</td></tr>\n";
    }
    out << "</tbody>\n"
           "</table>\n\n";

    /****************************************************************************
    * assembler instructions bit-formatted list
    ****************************************************************************/

    chaptertitle(out, chap_instructions);
    out << "<table width=\"" << table_width << "%\">\n"
           "<tr>\n"
           "<td class=\"bit\" rowspan=\"2\" style=\"width:" << name_width << "%\">instruction<br/>mnemonic</td>\n"
           "<td class=\"bit\" colspan=\"" << static_cast<u32>(bits_per_slot)
           << "\">bit numbers</td></tr>\n"
           "<tr>\n";

    for (int pos = bits_per_slot - 1; pos >= 0; pos--) {
        out << "<td class=\"bit\">" << pos << "</td>\n";
    }
    out << "</tr>\n";

    for (const EInstructionID inst : EnumHelper<EInstructionID>::sorted_range()) {
        const EInstructionSubset subset = asm_info[inst].subset;
        if (subset == instr_subset_group)
            continue;

        const u64 cmd = asm_info[inst].tmplt;
        const EInstructionFormat hw_format = asm_info[inst].hw_format;
        const EInstructionOpcode opcode = InstructionSingle(cmd).GetOpcode();

        out << "<tr>\n"
               "<td><div id=\"" << inst << "\"></div>" << inst << "</td>\n";
        out << "<td class=\"" << field_types[inst_fieldtype_opc].cssclass
            << "\" colspan=\"" << static_cast<u32>(bits_per_opcode)
            << "\"><a href=\"#opcode_table\">" << opcode << "</a></td>\n";

        for (int pos = disp_opcode, i = 0; pos > 0; i++) {
            const EInstructionField field = inst_formats[hw_format].fields[i];
            const EInstructionSize field_size = inst_field_data[field].size;
            const EInstructionFieldKind field_type = inst_field_data[field].type;
            if (field_size > 0) {
               pos -= field_size;
               out << "<td class=\"" << field_types[field_type].cssclass
                   << "\" colspan=\"" << static_cast<u32>(field_size) << "\">";

               if (field_type == inst_fieldtype_opx) {
                  const u32 opx = static_cast<u32>(get_ubitfield(cmd, pos, field_size));
                  out << "<a href=\"#" << Encoding::opx_opcode[opcode]
                      << "_table\">" << opx << "</a>";
               } else {
                  out << inst_field_data[field].name;
               }
               out << "</td>\n";
            }
        }
        out << "</tr>\n";
    }
    out << "</table>\n";


    /****************************************************************************
    * instruction encoding
    ****************************************************************************/

    chaptertitle(out, chap_opcodes);
    const size_t opcodes = codetable(out, Encoding::opx_opcode, std::string_view("opcode"), "<strong>Primary opcodes</strong>");

#define OPC_TABLE(NAME) \
    { insn_ ## NAME,    \
      codetable(out, Encoding::opx_ ## NAME, to_string(insn_ ## NAME), "The &laquo;<strong>" #NAME "</strong>&raquo; extended opcodes") \
    },

    const struct {
        EInstructionID op;
        size_t num;
    } opc_data[] = {
        DECLARE_SUBGOUP_OPCODES(OPC_TABLE)
    };

    u32 snum[instr_subset_last][instr_htype_last] = { { 0 } };
    u32 snum_sum[instr_htype_last] = { 0 };

    for (int inst = 0; inst < insn_illegal; inst++) {
        const EInstructionSubset subset = asm_info[inst].subset;
        const EInstructionID realInsnId = InstructionSingle(asm_info[inst].tmplt).decode();
        if (inst == realInsnId || subset == instr_subset_group)
            snum[subset][instr_htype_hw]++;
        else
            snum[subset][instr_htype_sw]++;
    }

    for (int subset = 0; subset < instr_subset_last; subset++) {
        for (int hard = 0; hard < instr_htype_last; hard++) {
            snum_sum[hard] += snum[subset][hard];
        }
    }
    assert(snum_sum[instr_htype_hw] + snum_sum[instr_htype_sw] == insn_illegal);
    assert(sizearray(opc_data) == snum[instr_subset_group][instr_htype_hw]);

    /*****************************************************************************
    * instruction subset encoding statistic
    *****************************************************************************/

    chaptertitle(out, chap_statistic);
    out <<
        "<table width=\"60%\">\n"
        "<caption>statistic by instruction subsets:</caption>\n"
        "<thead>\n"
        "<tr>\n"
        "<th>instruction subset</th>\n"
        "<th>all</th>\n"
        "<th>hardwired</th>\n"
        "<th>pseudo-ops</th>\n"
        "</tr>\n"
        "</thead>\n"
        "<tfoot>\n"
        "<tr>\n"
        "<th>sum:</th>\n"
        "<th>" << (snum_sum[instr_htype_hw] + snum_sum[instr_htype_sw]) << "</th>\n"
        "<th>" << snum_sum[instr_htype_hw] << "</th>\n"
        "<th>" << snum_sum[instr_htype_sw] << "</th>\n"
        "</tr>\n"
        "</tfoot>\n"
        "<tbody>\n";

    for (int subset = 0; subset < instr_subset_last; subset++) {
        out << "<tr>\n"
               "<td class=\"" << instr_subset_name[subset] << "\">"
            << instr_subset_name[subset] << "</td>\n"
               "<td class=\"cnt\">"
            << (snum[subset][instr_htype_hw] + snum[subset][instr_htype_sw]) << "</td>\n"
               "<td class=\"cnt\">" << snum[subset][instr_htype_hw] << "</td>\n"
               "<td class=\"cnt\">" << snum[subset][instr_htype_sw] << "</td>\n"
               "</tr>\n";
    }

    out << "</tbody>\n"
           "</table>\n"
           "<p></p>\n";

    /*****************************************************************************
    * extended opcode statistic
    *****************************************************************************/
    int allcodes = opcodes;
    for (const auto& data : opc_data) {
        allcodes += data.num;
    }

    out <<
        "<table width=\"60%\">\n"
        "<caption>statistic by instruction opcodes ("
        << (allcodes - sizearray(opc_data)) << " codes, "
        << sizearray(opc_data) << " groups):</caption>\n"
        "<thead>\n"
        "<tr>\n"
        "<th>subgroup</th>\n"
        "<th>num</th>\n"
        "</tr>\n"
        "</thead>\n"
        "<tbody>\n"
        "<tr>\n"
        "<td class=\"cnt\">primary opcodes</td>\n"
        "<td class=\"cnt\">" << opcodes << "</td>\n"
        "</tr>\n";

    for (const auto& data : opc_data) {
        out << "<tr>\n"
               "<td class=\"cnt\">" << data.op << "</td>\n"
               "<td class=\"cnt\">" << data.num << "</td>\n"
               "</tr>\n";
    }
    out << "</tbody>\n"
           "</table>\n";

    chaptertitle(out, chap_fixed_interrupts);
    generate_fixed_interrupts(out);

    out << "<p></p>\n"
           "<hr/>\n"
           "<p class=\"copyright\">" ARCH_NAME " virtual processor</p>\n"
           "<p class=\"copyright\">Instruction Set Architecture (ISA) reference manual.</p>\n"
           "<p class=\"copyright\">" ARCH_COPYRIGHT "</p>\n"
           "<p class=\"copyright\">This file was generated automatically.</p>\n"
           "</body>\n"
           "</html>\n";

    return 0;
}

} // namespace postrisc
