#pragma once

/***************************************************************************
* this file contain all references to the
* virtual processor instruction set architecture (ISA)
***************************************************************************/

#include "util/common.hpp"
#include "instruction_fields.hpp"
#include "emulator/SoftFpu.hpp"

namespace postrisc {

/***************************************************************************
*
*  macrotable for common instruction field types
*  X(1, 2, 3)
*    1 - enum name (like inst_fieldtype_##name)
*    2 - css class-name (like opc,opx,gpr) for html documentation
*    3 - help description
*  used only for instruction format color highlighting
*
***************************************************************************/
#define DECLARE_INST_FIELD_TYPES(X) \
  X (opc,   "primary opcode") \
  X (opx,   "extended opcode") \
  X (gpr,   "general-purpose register number") \
  X (imm,   "immediate constant") \
  X (tdb,   "shift (bit count)") \
  X (mod,   "modifier") \
  X (res,   "reserved (must be zero)") \

enum EInstructionFieldKind : u8 {
#define INST_FIELDTYPE_ENUM_X(name, descr) inst_fieldtype_##name,
    DECLARE_INST_FIELD_TYPES(INST_FIELDTYPE_ENUM_X)
    inst_fieldtype_last
};

/***************************************************************************
*
*  macrotable for distinct instruction fields
*  X(1, 2, 3, 4, 5, 6)
*    1 - enum name
*    2 - size in bits
*    3 - displacement in bits (or some other if pseudofield)
*    4 - field type (like inst_fieldtype_##name)
*    5 - short description used for instruction format
*    6 - help description
*
***************************************************************************/
#define DECLARE_INSTRUCTION_FIELDS(X) \
  X (none,                     bits_per_unknown,                  disp_unknown,             opx,    "unknown",    "end-marker for field-list") \
  X (argsdelimiter,            bits_per_unknown,                  disp_unknown,             opx,    "",           "args delimiter") \
  X (comma,                    bits_per_unknown,                  disp_unknown,             opx,    ",",          "comma") \
  X (comma_opt,                bits_per_unknown,                  disp_unknown,             opx,    ",",          "optional comma") \
  X (lprefix,                  bits_per_unknown,                  disp_unknown,             opx,    "l",          "long prefix") \
  X (opcode,                   bits_per_opcode,                   disp_opcode,              opc,    "opcode",     "main opcode") \
  X (gpra,                     bits_per_register,                 disp_reg_a,               gpr,    "ra",         "general register in 1 position") \
  X (gprb,                     bits_per_register,                 disp_reg_b,               gpr,    "rb",         "general register in 2 position") \
  X (gprc,                     bits_per_register,                 disp_reg_c,               gpr,    "rc",         "general register in 3 position") \
  X (gprd,                     bits_per_register,                 disp_reg_d,               gpr,    "rd",         "general register in 4 position") \
  X (ldi,                      bits_per_call,                     disp_call,                imm,    "simm28",     "signed immediate for load in register") \
  X (fldid,                    bits_per_call,                     disp_call,                imm,    "fp64",       "f64 inline immediate") \
  X (fldis,                    bits_per_call,                     disp_call,                imm,    "fp32",       "f32 inline immediate") \
  X (bin_simm,                 bits_per_binimm,                   disp_binimm,              imm,    "simm21",     "signed immediate for binary") \
  X (bin_uimm,                 bits_per_binimm,                   disp_binimm,              imm,    "uimm21",     "unsigned immediate for binary") \
  X (res21,                    bits_per_binimm,                   disp_binimm,              res,    "0",          "reserved") \
  X (mid_bin_simm,             bits_per_mid_binimm,               disp_mid_binimm,          imm,    "simm14",     "signed immediate for binary") \
  X (mid_bin_uimm,             bits_per_mid_binimm,               disp_mid_binimm,          imm,    "uimm14",     "unsigned immediate for binary") \
  X (special_reg,              bits_per_mid_binimm,               disp_mid_binimm,          imm,    "uimm14",     "special_register") \
  X (indexed_disp,             bits_per_indexed_disp,             disp_indexed_disp,        imm,    "simm7",      "displacement for indexed addressing") \
  X (indexed_scale,            bits_per_indexed_scale,            disp_indexed_scale,       mod,    "scale",      "scale for indexed addressing") \
  X (indexed_opx,              bits_per_indexed_opx,              disp_indexed_opx,         opx,    "opx",        "indexed extended opcode") \
  X (rounding_mode,            bits_per_rounding_mode,            disp_rounding_mode,       mod,    "rm",         "fp rounding mode") \
  X (optional_memory_ordering, bits_per_memory_ordering,          disp_memory_ordering,     mod,    "mo",         "memory ordering") \
  X (memory_ordering,          bits_per_memory_ordering,          disp_memory_ordering,     mod,    "mo",         "memory ordering") \
  X (brc_simm,                 bits_per_brci_imm,                 disp_brci_imm,            imm,    "simm11",     "signed immediate for compare-and-branch") \
  X (brc_uimm,                 bits_per_brci_imm,                 disp_brci_imm,            imm,    "uimm11",     "unsigned immediate for compare-and-branch") \
  X (loop_stride,              bits_per_loop_stride,              disp_loop_stride,         imm,    "uimm6",      "loop stride (+1)") \
  X (loop_disp,                bits_per_loop_disp,                disp_loop_disp,           imm,    "simm11x16",  "loop disp") \
  X (rip_label,                bits_per_call,                     disp_call,                imm,    "uimm28",     "forward ip-relative displacement") \
  X (rip_string,               bits_per_call,                     disp_call,                imm,    "uimm28",     "label in rodata as string") \
  X (rip_float32,              bits_per_call,                     disp_call,                imm,    "fp32",       "forward ip-relative displacement (rodata immediate single)") \
  X (rip_float64,              bits_per_call,                     disp_call,                imm,    "fp64",       "forward ip-relative displacement (rodata immediate double)") \
  X (rip_float128,             bits_per_call,                     disp_call,                imm,    "fp128",      "forward ip-relative displacement (rodata immediate quadruple)") \
  X (call,                     bits_per_call,                     disp_call,                imm,    "simm28x16",  "call label text") \
  X (branch,                   bits_per_branch,                   disp_branch,              imm,    "simm17x16",  "middle branch label") \
  X (branch_opx,               bits_per_branch_opx,               disp_branch_opx,          opx,    "opx",        "extended opcode for branch (4 bit)") \
  X (branch_opx_res,           bits_per_branch_opx,               disp_branch_opx,          res,    "0",          "field should be zero") \
  X (ldarc,                    bits_per_call,                     disp_call,                imm,    "simm28x16",  "long label text+rodata") \
  X (framesize,                bits_per_framesize,                disp_framesize,           imm,    "framesize",  "register window frame size") \
  X (shamt_b,                  bits_per_shamt,                    disp_reg_b,               tdb,    "sb",         "shift value in 2 position") \
  X (shamt_c,                  bits_per_shamt,                    disp_reg_c,               tdb,    "sc",         "shift value in 3 position") \
  X (shamt_d,                  bits_per_shamt,                    disp_reg_d,               tdb,    "sd",         "shift value in 4 position") \
  X (shamt_e,                  bits_per_shamt,                    disp_reg_e,               tdb,    "se",         "shift value in 5 position") \
  X (mask_yes,                 bits_per_nullify_dist,             disp_nullify_dist_yes,    imm,    "dy",         "dist-yes") \
  X (mask_no,                  bits_per_nullify_dist,             disp_nullify_dist_no,     imm,    "dn",         "dist-not") \
  X (fused_opx,                bits_per_fused_opx,                disp_fused_opx,           opx,    "opx",        "extended opcode for fused (7)") \
  X (misc_opx,                 bits_per_misc_opx,                 disp_misc_opx,            opx,    "opx",        "extended opcode for misc (10)") \
  X (raopx,                    bits_per_register,                 disp_reg_a,               opx,    "opx",        "extended opcode for opx7 (raopx)") \
  X (fpclass,                  bits_per_update_stride_high,       disp_update_stride_high,  imm,    "uimm10",     "fp classify mask") \
  X (update_stride,            bits_per_update_stride_high,       disp_update_stride_high,  imm,    "simm10",     "signed immediate stride for base update") \
  X (update_stride_low,        bits_per_update_stride_low,        disp_update_stride_low,   imm,    "imm",        "low bits") \
  X (stride_uimm,              bits_per_update_stride_high,       disp_update_stride_high,  imm,    "uimm10",     "unsigned immediate for int") \
  X (stride_simm,              bits_per_update_stride_high,       disp_update_stride_high,  imm,    "simm10",     "signed immediate for base+update") \
  X (stride_simm_low,          bits_per_update_stride_low,        disp_update_stride_low,   imm,    "imm",        "low bits") \
  X (unused_reg,               bits_per_register,                 disp_unknown,             res,    "0",          "field should be zero") \
  X (misc_opx_null,            bits_per_misc_opx_null,            disp_misc_opx,            res,    "0",          "field should be zero") \
  X (misc_noarg,               bits_per_misc_noarg,               disp_indexed_scale,       res,    "0",          "field should be zero") \



enum EInstructionField : u8 {
#define INSTRUCTION_FIELD_ENUM_X(field, size, disp, fieldtype, inst_name, descr) cf_##field,
    DECLARE_INSTRUCTION_FIELDS(INSTRUCTION_FIELD_ENUM_X)
};

/***************************************************************************
*
* macros for embedding arrays in other macros
* cf_none is special end-marker for variable-size lists
*
***************************************************************************/
#define VARRAY(...) { __VA_ARGS__, cf_none }

/***************************************************************************
*
* assembler instructions syntax templates
*
* X(name, fields)
*    1 enumeration name (like asm_fmt_##name)
*    2 array of arguments and delimiters
*
****************************************************************************/
#define DECLARE_ASM_FORMATS(X) \
  X(ldi,          VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_ldi)) \
  X(fldis,        VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_fldis)) \
  X(fldid,        VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_fldid)) \
  X(nop,          VARRAY(cf_lprefix, cf_argsdelimiter, cf_ldi)) \
  X(cache_simm,   VARRAY(cf_lprefix, cf_argsdelimiter,                    cf_gprb, cf_comma, cf_bin_simm)) \
  X(retf,         VARRAY(cf_lprefix, cf_argsdelimiter,                                       cf_bin_uimm)) \
  X(bin_simm,     VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_bin_simm)) \
  X(bin_uimm,     VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_bin_uimm)) \
  X(mid_bin_simm, VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_mid_bin_simm)) \
  X(mid_bin_uimm, VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_mid_bin_uimm)) \
  X(br_eh,        VARRAY(cf_lprefix, cf_argsdelimiter,                    cf_gprb, cf_comma, cf_branch)) \
  X(br_rr,        VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_branch)) \
  X(br_rs,        VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_shamt_b, cf_comma, cf_branch)) \
  X(br_simm,      VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_brc_simm, cf_comma, cf_branch)) \
  X(br_uimm,      VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_brc_uimm, cf_comma, cf_branch)) \
  X(loop,         VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_loop_stride, cf_comma, cf_loop_disp)) \
  X(call,         VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_call)) \
  X(jmp,          VARRAY(cf_lprefix, cf_argsdelimiter,                    cf_call)) \
  X(ldarc,        VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_ldarc)) \
  X(memrel,       VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_rip_label)) \
  X(write,        VARRAY(cf_lprefix, cf_argsdelimiter,                    cf_rip_string)) \
  X(fldsr,        VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_rip_float32)) \
  X(flddr,        VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_rip_float64)) \
  X(fldqr,        VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_rip_float128)) \
  X(gmemx,        VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_gprc, cf_comma, cf_indexed_scale, cf_comma, cf_indexed_disp)) \
  X(r3scale,      VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_gprc, cf_comma, cf_indexed_scale)) \
  X(RbcScale,     VARRAY(            cf_argsdelimiter,                    cf_gprb, cf_comma, cf_gprc, cf_comma, cf_indexed_scale)) \
  X(fpclass,      VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_fpclass)) \
  X(special_reg,  VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_special_reg)) \
  X(gmemu,        VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_update_stride)) \
  X(RabS10,       VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_stride_simm)) \
  X(int,          VARRAY(cf_lprefix, cf_argsdelimiter,                    cf_gprb, cf_comma, cf_stride_uimm)) \
  X(r4,           VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_gprc,    cf_comma, cf_gprd)) \
  X(r3s1,         VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_gprc,    cf_comma, cf_shamt_d)) \
  X(r2s2,         VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_shamt_c, cf_comma, cf_shamt_d)) \
  X(r3s2,         VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_gprc,    cf_comma, cf_shamt_d, cf_comma, cf_shamt_e)) \
  X(r3,           VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_gprc)) \
  X(r2s1,         VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_shamt_c)) \
  X(r2,           VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb)) \
  X(Rbc,          VARRAY(            cf_argsdelimiter, cf_gprb, cf_comma, cf_gprc)) \
  X(r2rm,         VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_rounding_mode)) \
  X(r3rm,         VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_gprc, cf_rounding_mode)) \
  X(r4rm,         VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_gprc, cf_comma, cf_gprd, cf_rounding_mode)) \
  X(fence,        VARRAY(            cf_argsdelimiter, cf_memory_ordering)) \
  X(r2mo,         VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_optional_memory_ordering)) \
  X(r3mo,         VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_gprc, cf_optional_memory_ordering)) \
  X(r4mo,         VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb, cf_comma, cf_gprc, cf_comma, cf_gprd, cf_optional_memory_ordering)) \
  X(alloc,        VARRAY(            cf_argsdelimiter, cf_framesize)) \
  X(allocsp,      VARRAY(cf_lprefix, cf_argsdelimiter, cf_framesize, cf_comma, cf_bin_uimm)) \
  X(nul_simm,     VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_brc_simm, cf_comma, cf_mask_yes, cf_comma, cf_mask_no)) \
  X(nul_uimm,     VARRAY(cf_lprefix, cf_argsdelimiter, cf_gpra, cf_comma, cf_brc_uimm, cf_comma, cf_mask_yes, cf_comma, cf_mask_no)) \
  X(nul_rr,       VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_gprb,     cf_comma, cf_mask_yes, cf_comma, cf_mask_no)) \
  X(nul_rs,       VARRAY(            cf_argsdelimiter, cf_gpra, cf_comma, cf_shamt_b,  cf_comma, cf_mask_yes, cf_comma, cf_mask_no)) \
  X(noargs,       VARRAY(                              cf_none)) \


enum EInstructionAssemblerFormat : u8 {
#define ASM_FORMAT_ENUM_X(name, fields) asm_fmt_##name,
    DECLARE_ASM_FORMATS(ASM_FORMAT_ENUM_X)
    asm_fmt_last
};

extern const std::array<std::array<EInstructionField, 16>, asm_fmt_last> asm_fmt_field;

/***************************************************************************
*
*    mashine instruction formats macrotable
*
*    def_instr_fmt(name, extname, bit-string, fields-array, description)
*        1 format name enumeration (like inst_fmt_##name)
*        2 extended format name enumeration (like inst_fmt_ext_##name)
*        3 bits representation for binary dumping
*        4 array of fields
*        5 description
*
*    order of bits:
*        msb------------------------------------lsb
*        443333333333222222222211111111110000000000
*        109876543210987654321098765432109876543210
*        ooooooo___________________________________
*                    see table for this bits
*
***************************************************************************/
#define DECLARE_INSTRUCTION_FORMATS(X) \
  X(ldi,          ldi,       "oooooooaaaaaaaiiiiiiiiiiiiiiiiiiiiiiiiiiii", VARRAY(cf_gpra, cf_ldi), "load immediate") \
  X(call,         call,      "oooooooaaaaaaapppppppppppppppppppppppppppp", VARRAY(cf_gpra, cf_call), "call/load ip-relative address") \
  X(memrel,       memrel,    "oooooooaaaaaaaiiiiiiiiiiiiiiiiiiiiiiiiiiii", VARRAY(cf_gpra, cf_rip_label), "load/store ip-relative") \
  X(write,        memrel,    "oooooooxxxxxxxiiiiiiiiiiiiiiiiiiiiiiiiiiii", VARRAY(cf_raopx, cf_rip_label), "write") \
  X(jmp,          call,      "oooooooxxxxxxxiiiiiiiiiiiiiiiiiiiiiiiiiiii", VARRAY(cf_raopx, cf_call), "jump ip-relative") \
  X(nop,          ldi,       "oooooooxxxxxxxiiiiiiiiiiiiiiiiiiiiiiiiiiii", VARRAY(cf_raopx, cf_ldi), "br/write ip-relative") \
  X(alloc,        none,      "oooooooxxxxxxxfffffff---------------------", VARRAY(cf_raopx, cf_framesize, cf_res21), "alloc") \
  X(allocsp,      bin_imm,   "oooooooxxxxxxxfffffffiiiiiiiiiiiiiiiiiiiii", VARRAY(cf_raopx, cf_framesize, cf_bin_uimm), "allocsp") \
  X(retf,         bin_imm,   "oooooooxxxxxxx-------iiiiiiiiiiiiiiiiiiiii", VARRAY(cf_raopx, cf_unused_reg, cf_bin_uimm), "retf") \
  X(cache_simm,   bin_imm,   "oooooooxxxxxxxbbbbbbbiiiiiiiiiiiiiiiiiiiii", VARRAY(cf_raopx, cf_gprb, cf_bin_simm), "Rb with signed imm") \
  X(bin_simm,     bin_imm,   "oooooooaaaaaaabbbbbbbiiiiiiiiiiiiiiiiiiiii", VARRAY(cf_gpra, cf_gprb, cf_bin_simm), "binary register with signed imm") \
  X(bin_uimm,     bin_imm,   "oooooooaaaaaaabbbbbbbiiiiiiiiiiiiiiiiiiiii", VARRAY(cf_gpra, cf_gprb, cf_bin_uimm), "binary register with unsigned imm") \
  X(loop,         loop,      "oooooooxxxxxxxbbbbbbbxxxxiiiiiippppppppppp", VARRAY(cf_gpra, cf_gprb, cf_branch_opx, cf_loop_stride, cf_loop_disp), "loop") \
  X(br_eh,        br_rr,     "oooooooxxxxxxxbbbbbbb----ppppppppppppppppp", VARRAY(cf_raopx, cf_gprb, cf_branch_opx_res, cf_branch), "ehadj") \
  X(br_rr,        br_rr,     "oooooooaaaaaaabbbbbbbxxxxppppppppppppppppp", VARRAY(cf_gpra, cf_gprb, cf_branch_opx, cf_branch), "[inc/dec], compare registers, branch") \
  X(br_rs,        br_rr,     "oooooooaaaaaaasssssssxxxxppppppppppppppppp", VARRAY(cf_gpra, cf_shamt_b, cf_branch_opx, cf_branch), "compare bit and branch") \
  X(br_simm,      br_imm,    "oooooooaaaaaaaiiiiiiiiiiippppppppppppppppp", VARRAY(cf_gpra, cf_brc_simm, cf_branch), "compare register with signed imm and branch") \
  X(br_uimm,      br_imm,    "oooooooaaaaaaaiiiiiiiiiiippppppppppppppppp", VARRAY(cf_gpra, cf_brc_uimm, cf_branch), "compare register with unsigned imm and branch") \
  X(nul_simm,     nul_imm,   "oooooooaaaaaaaiiiiiiiiiiinnnnnyyyyyxxxxxxx", VARRAY(cf_gpra, cf_brc_simm, cf_mask_no, cf_mask_yes, cf_fused_opx), "cond reg-simm nullify") \
  X(nul_uimm,     nul_imm,   "oooooooaaaaaaaiiiiiiiiiiinnnnnyyyyyxxxxxxx", VARRAY(cf_gpra, cf_brc_uimm, cf_mask_no, cf_mask_yes, cf_fused_opx), "cond reg-uimm nullify") \
  X(nul_rs,       none,      "oooooooaaaaaaasssssssxxxxnnnnnyyyyyxxxxxxx", VARRAY(cf_gpra, cf_shamt_b, cf_branch_opx, cf_mask_no, cf_mask_yes, cf_fused_opx), "cond reg-shift nullify") \
  X(nul_rr,       none,      "oooooooaaaaaaabbbbbbbxxxxnnnnnyyyyyxxxxxxx", VARRAY(cf_gpra, cf_gprb, cf_branch_opx, cf_mask_no, cf_mask_yes, cf_fused_opx), "cond reg-reg nullify") \
  X(mid_bin_simm, mid_imm,   "oooooooaaaaaaabbbbbbbiiiiiiiiiiiiiixxxxxxx", VARRAY(cf_gpra, cf_gprb, cf_mid_bin_simm, cf_fused_opx), "binary register with signed imm") \
  X(mid_bin_uimm, mid_imm,   "oooooooaaaaaaabbbbbbbiiiiiiiiiiiiiixxxxxxx", VARRAY(cf_gpra, cf_gprb, cf_mid_bin_uimm, cf_fused_opx), "binary register with unsigned imm") \
  X(r4,           none,      "oooooooaaaaaaabbbbbbbcccccccdddddddxxxxxxx", VARRAY(cf_gpra, cf_gprb, cf_gprc, cf_gprd, cf_fused_opx), "add/subtract with carry out") \
  X(r3s1,         none,      "oooooooaaaaaaabbbbbbbcccccccdddddddxxxxxxx", VARRAY(cf_gpra, cf_gprb, cf_gprc, cf_shamt_d, cf_fused_opx), "shift variable and mask(clear)") \
  X(r2s2,         none,      "oooooooaaaaaaabbbbbbbcccccccdddddddxxxxxxx", VARRAY(cf_gpra, cf_gprb, cf_shamt_c, cf_shamt_d, cf_fused_opx), "shift fixed and mask(clear)") \
  X(r3s2,         none,      "oooooooaaaaaaabbbbbbbcccccccdddddddeeeeeee", VARRAY(cf_gpra, cf_gprb, cf_gprc, cf_shamt_d, cf_shamt_e), "bit-field insert") \
  X(r4rm,         none,      "oooooooaaaaaaabbbbbbbcccccccdddddddxxxxmmm", VARRAY(cf_gpra, cf_gprb, cf_gprc, cf_gprd, cf_indexed_opx, cf_rounding_mode), "fma") \
  X(r4mo,         none,      "oooooooaaaaaaabbbbbbbcccccccdddddddxxxxmmm", VARRAY(cf_gpra, cf_gprb, cf_gprc, cf_gprd, cf_indexed_opx, cf_memory_ordering), "cas") \
  X(gmemx,        gmemx,     "oooooooaaaaaaabbbbbbbccccccciiiiiiixxxxsss", VARRAY(cf_gpra, cf_gprb, cf_gprc, cf_indexed_disp, cf_indexed_opx, cf_indexed_scale), "scaled index load/store") \
  X(r3scale,      none,      "oooooooaaaaaaabbbbbbbcccccccxxxxxxxxxxxsss", VARRAY(cf_gpra, cf_gprb, cf_gprc, cf_misc_opx, cf_indexed_scale), "r3+scale") \
  X(RbcScale,     none,      "ooooooo-------bbbbbbbcccccccxxxxxxxxxxxsss", VARRAY(cf_unused_reg, cf_gprb, cf_gprc,  cf_misc_opx, cf_indexed_scale), "scaled indexed jump") \
  X(Rbc,          none,      "ooooooo-------bbbbbbbcccccccxxxxxxxxxxx---", VARRAY(cf_unused_reg, cf_gprb, cf_gprc,  cf_misc_opx, cf_misc_opx_null), "two args, no result") \
  X(r2,           none,      "oooooooaaaaaaabbbbbbb-------xxxxxxxxxxx---", VARRAY(cf_gpra, cf_gprb, cf_unused_reg,  cf_misc_opx, cf_misc_opx_null), "unary") \
  X(r2s1,         none,      "oooooooaaaaaaabbbbbbbsssssssxxxxxxxxxxx---", VARRAY(cf_gpra, cf_gprb, cf_shamt_c,     cf_misc_opx, cf_misc_opx_null), "binary with shift amount") \
  X(r3,           none,      "oooooooaaaaaaabbbbbbbcccccccxxxxxxxxxxx---", VARRAY(cf_gpra, cf_gprb, cf_gprc,        cf_misc_opx, cf_misc_opx_null), "binary register-register") \
  X(r2rm,         none,      "oooooooaaaaaaabbbbbbb-------xxxxxxxxxxxmmm", VARRAY(cf_gpra, cf_gprb, cf_unused_reg,  cf_misc_opx, cf_rounding_mode), "unary (rm)") \
  X(r3rm,         none,      "oooooooaaaaaaabbbbbbbcccccccxxxxxxxxxxxmmm", VARRAY(cf_gpra, cf_gprb, cf_gprc,        cf_misc_opx, cf_rounding_mode), "binary register-register (rm)") \
  X(r2mo,         none,      "oooooooaaaaaaabbbbbbb-------xxxxxxxxxxxmmm", VARRAY(cf_gpra, cf_gprb, cf_unused_reg,  cf_misc_opx, cf_memory_ordering), "unary (mo)") \
  X(r3mo,         none,      "oooooooaaaaaaabbbbbbbcccccccxxxxxxxxxxxmmm", VARRAY(cf_gpra, cf_gprb, cf_gprc,        cf_misc_opx, cf_memory_ordering), "binary register-register (mo)") \
  X(fpclass,      none,      "oooooooaaaaaaabbbbbbbiiiiiiixxxxxxxxxxxiii", VARRAY(cf_gpra, cf_gprb, cf_fpclass,     cf_misc_opx, cf_stride_simm_low), "general [base with update] load/store") \
  X(gmemu,        stride,    "oooooooaaaaaaabbbbbbbiiiiiiixxxxxxxxxxxiii", VARRAY(cf_gpra, cf_gprb, cf_stride_simm, cf_misc_opx, cf_stride_simm_low), "general [base with update] load/store") \
  X(int,          stride,    "ooooooo-------bbbbbbbiiiiiiixxxxxxxxxxxiii", VARRAY(cf_unused_reg, cf_gprb, cf_stride_uimm, cf_misc_opx, cf_stride_simm_low), "interrupt") \
  X(fence,        none,      "ooooooo---------------------xxxxxxxxxxxmmm", VARRAY(cf_misc_noarg, cf_misc_opx, cf_memory_ordering), "fence") \
  X(noargs,       none,      "ooooooo---------------------xxxxxxxxxxx---", VARRAY(cf_misc_noarg, cf_misc_opx, cf_misc_opx_null), "instruction without parameters") \

enum EInstructionFormat : u8 {
#define INSTRUCTION_FORMAT_ENUM_X(name, extname, descr, format, txt) inst_fmt_##name,
    DECLARE_INSTRUCTION_FORMATS(INSTRUCTION_FORMAT_ENUM_X)
    inst_fmt_last,
    // pseudo for alternate assembler formats
    inst_fmt_ldarc       = inst_fmt_call,
    inst_fmt_RabS10      = inst_fmt_gmemu,
    inst_fmt_fldis       = inst_fmt_ldi,
    inst_fmt_fldid       = inst_fmt_ldi,
    inst_fmt_fldsr       = inst_fmt_memrel,
    inst_fmt_flddr       = inst_fmt_memrel,
    inst_fmt_fldqr       = inst_fmt_memrel,
    inst_fmt_special_reg = inst_fmt_mid_bin_uimm,
};

/***************************************************************************
*
*    mashine extended instruction formats macrotable
*
*    X(name, bit-string, description)
*        1 enum name (like inst_ext_fmt_##name)
*        2 bits representation for binary dumping
*        3 description
*
***************************************************************************/
#define DECLARE_INSTRUCTION_EXTENSION_FORMATS(X) \
  X(none,     "------------------------------------------",  "no extension") \
  X(ldi,      "------iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii",  "64(28+36) bit ldi imm") \
  X(memrel,   "------pppppppppppppppppppppppppppppppppppp",  "64(28+36) bit relative forward offset") \
  X(call,     "----------pppppppppppppppppppppppppppppppp",  "60(28+32) bit relative offset") \
  X(bin_imm,  "iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii",  "63(21+42) bit imm") \
  X(mid_imm,  "iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii",  "56(14+42) bit imm") \
  X(gmemx,    "iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii",  "49(7+42) bit imm") \
  X(stride,   "iiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiii",  "52(10+42) bit imm") \
  X(br_imm,   "iiiiiiiiiiiiiiiiiiiiiiiiiiiiippppppppppppp",  "40(11+29) bit imm, 30(17+13) bit branch offset") \
  X(nul_imm,  "iiiiiiiiiiiiiiiiiiiiiiiiiiiii-------------",  "40(11+29) bit imm, no branch (nullification)") \
  X(br_rr,    "-----------------------------ppppppppppppp",  "no imm, 30(17+13) bit branch offset") \
  X(loop,     "iiiiiiiiiiiiiiiiiiiiiiippppppppppppppppppp",  "29(6+23) bit imm, 30(11+19) bit branch offset") \

enum EInstructionExtensionFormat : u8 {
#define INSTRUCTION_EXTENSION_FORMAT_ENUM_X(name, bitdescr, txt) inst_ext_fmt_##name,
    DECLARE_INSTRUCTION_EXTENSION_FORMATS(INSTRUCTION_EXTENSION_FORMAT_ENUM_X)
    inst_ext_fmt_last
};


/***************************************************************************
* macrotable for instruction subsets
***************************************************************************/
#define DECLARE_INSTRUCTION_SUBSETS(X) \
  X(base) \
  X(memory) \
  X(branch) \
  X(special) \
  X(privileged) \
  X(atomic) \
  X(i128) \
  X(f128) \
  X(f64) \
  X(f32) \
  X(f16) \
  X(mmx) \
  X(cipher) \
  X(group) \

enum EInstructionSubset : u8 {
#define INSTRUCTION_SUBSET_ENUM_X(name) instr_subset_##name,
    DECLARE_INSTRUCTION_SUBSETS(INSTRUCTION_SUBSET_ENUM_X)
    instr_subset_last
};

inline bool is_static_reg(u32 n) { return n >= base_rotate_regs + max_stacked_framesize; }
inline bool is_rotate_reg(u32 n) { return n <  base_rotate_regs + max_stacked_framesize; }

/***************************************************************************
* Special registers
***************************************************************************/
enum {
    SPECIAL_DEFAULT_OFFSET         = 0x0000,
    DATA_BREAKPOINTS_OFFSET        = 0x0040,
    INSTRUCTION_BREAKPOINTS_OFFSET = 0x0050,
    PIC_OFFSET                     = 0x0060, // 96
    MONITOR_REGISTERS_OFFSET       = 0x0080, // 128
    CPUID_REGISTERS_OFFSET         = 0x0200, // 512
    DEFAULT_SPECIAL_REGISTER_MAX   = 0x3fff  // 14 bit
};

#define DECLARE_SPECIAL_REGISTERS(X) \
    X(SPECIAL_DEFAULT_OFFSET         +  1,  ip,                      "instruction pointer") \
    X(SPECIAL_DEFAULT_OFFSET         +  2,  fpscr,                   "floating-point status and control register") \
    X(SPECIAL_DEFAULT_OFFSET         +  3,  process_env,             "process env block") \
    X(SPECIAL_DEFAULT_OFFSET         +  4,  thread_env,              "thread env block") \
    X(SPECIAL_DEFAULT_OFFSET         +  5,  stack_bottom,            "stack bottom") \
    X(SPECIAL_DEFAULT_OFFSET         +  6,  stack_top,               "stack top") \
    X(SPECIAL_DEFAULT_OFFSET         +  7,  backstore_ctrl,          "register stack backstore control register") \
    X(SPECIAL_DEFAULT_OFFSET         +  8,  backstore_pointer,       "register stack backstore pointer") \
    X(SPECIAL_DEFAULT_OFFSET         +  9,  backstore_bottom,        "register stack backstore bottom") \
    X(SPECIAL_DEFAULT_OFFSET         + 10,  backstore_top,           "register stack backstore top") \
    X(SPECIAL_DEFAULT_OFFSET         + 11,  program_status,          "program status register") \
    X(SPECIAL_DEFAULT_OFFSET         + 12,  page_table_ctrl,         "page table control register") \
    X(SPECIAL_DEFAULT_OFFSET         + 13,  cpu_env,                 "per-cpu env block") \
    X(SPECIAL_DEFAULT_OFFSET         + 16,  exc_ip,                  "exception instruction pointer") \
    X(SPECIAL_DEFAULT_OFFSET         + 17,  exc_ctrl,                "exception control context address") \
    X(SPECIAL_DEFAULT_OFFSET         + 18,  exc_rip,                 "exception returnable instruction pointer") \
    X(SPECIAL_DEFAULT_OFFSET         + 20,  cycle_counter,           "cycle counter") \
    X(SPECIAL_DEFAULT_OFFSET         + 21,  steady_counter,          "steady time counter") \
    X(SPECIAL_DEFAULT_OFFSET         + 22,  time_match,              "interval time match register") \
    X(SPECIAL_DEFAULT_OFFSET         + 24,  sc_ip,                   "syscall instruction pointer") \
    X(SPECIAL_DEFAULT_OFFSET         + 25,  sc_stack_bottom,         "syscall stack bottom") \
    X(SPECIAL_DEFAULT_OFFSET         + 26,  sc_stack_top,            "syscall stack top") \
    X(SPECIAL_DEFAULT_OFFSET         + 27,  sc_backstore_bottom,     "syscall register stack backstore bottom") \
    X(SPECIAL_DEFAULT_OFFSET         + 28,  sc_backstore_top,        "syscall register stack backstore top") \
    X(SPECIAL_DEFAULT_OFFSET         + 32,  int_vector_table,        "interruption vector table address") \
    X(SPECIAL_DEFAULT_OFFSET         + 33,  int_ip,                  "interruption instruction pointer") \
    X(SPECIAL_DEFAULT_OFFSET         + 34,  int_pip,                 "interruption previous instruction pointer") \
    X(SPECIAL_DEFAULT_OFFSET         + 35,  int_program_status,      "interruption program status") \
    X(SPECIAL_DEFAULT_OFFSET         + 36,  fault_cause,             "interruption cause register") \
    X(SPECIAL_DEFAULT_OFFSET         + 37,  fault_address,           "interruption faulting address") \
    X(SPECIAL_DEFAULT_OFFSET         + 38,  fault_bundle,            "interruption instruction bundle") \
    X(DATA_BREAKPOINTS_OFFSET        +  0,  breakpoint_data_0,       "data breakpoint #0") \
    X(DATA_BREAKPOINTS_OFFSET        +  1,  breakpoint_data_1,       "data breakpoint #1") \
    X(DATA_BREAKPOINTS_OFFSET        +  2,  breakpoint_data_2,       "data breakpoint #2") \
    X(DATA_BREAKPOINTS_OFFSET        +  3,  breakpoint_data_3,       "data breakpoint #3") \
    X(INSTRUCTION_BREAKPOINTS_OFFSET +  0,  breakpoint_code_0,       "instruction breakpoint #0") \
    X(INSTRUCTION_BREAKPOINTS_OFFSET +  1,  breakpoint_code_1,       "instruction breakpoint #1") \
    X(INSTRUCTION_BREAKPOINTS_OFFSET +  2,  breakpoint_code_2,       "instruction breakpoint #2") \
    X(INSTRUCTION_BREAKPOINTS_OFFSET +  3,  breakpoint_code_3,       "instruction breakpoint #3") \
    X(PIC_OFFSET                     +  0,  pic_id,                  "PIC identification") \
    X(PIC_OFFSET                     +  1,  pic_active_priorities,   "PIC active priorities mask") \
    X(PIC_OFFSET                     +  2,  pic_ctrl,                "PIC control register") \
    X(PIC_OFFSET                     +  3,  pic_status,              "PIC error status") \
    X(PIC_OFFSET                     +  4,  pic_trigger_mode,        "PIC trigger modes") \
    X(PIC_OFFSET                     +  5,  pic_enable,              "PIC enabled interrupts") \
    X(PIC_OFFSET                     +  6,  pic_pending,             "PIC pending interrupts") \
    X(PIC_OFFSET                     +  7,  pic_active,              "PIC active interrupts") \
    X(PIC_OFFSET                     + 16,  pic_priority_0,          "PIC interrupt priorities #0") \
    X(PIC_OFFSET                     + 17,  pic_priority_1,          "PIC interrupt priorities #1") \
    X(PIC_OFFSET                     + 18,  pic_priority_2,          "PIC interrupt priorities #2") \
    X(PIC_OFFSET                     + 19,  pic_priority_3,          "PIC interrupt priorities #3") \
    X(PIC_OFFSET                     + 20,  pic_priority_4,          "PIC interrupt priorities #4") \
    X(PIC_OFFSET                     + 21,  pic_priority_5,          "PIC interrupt priorities #5") \
    X(PIC_OFFSET                     + 22,  pic_priority_6,          "PIC interrupt priorities #6") \
    X(PIC_OFFSET                     + 23,  pic_priority_7,          "PIC interrupt priorities #7") \
    X(MONITOR_REGISTERS_OFFSET       +  0,  pm_runtime,              "performance monitor, runtime") \
    X(MONITOR_REGISTERS_OFFSET       +  1,  pm_sys_runtime,          "performance monitor, system time") \
    X(MONITOR_REGISTERS_OFFSET       +  2,  pm_fetched_bundle,       "performance monitor, fetched bundle") \
    X(MONITOR_REGISTERS_OFFSET       +  3,  pm_short_instruction,    "performance monitor, short instruction") \
    X(MONITOR_REGISTERS_OFFSET       +  4,  pm_long_instruction,     "performance monitor, long instruction") \
    X(MONITOR_REGISTERS_OFFSET       +  5,  pm_nop_instruction,      "performance monitor, nop instruction") \
    X(MONITOR_REGISTERS_OFFSET       +  6,  pm_nullified,            "performance monitor, nullified instructions") \
    X(MONITOR_REGISTERS_OFFSET       +  7,  pm_shadowed_slot,        "performance monitor, shadowed slot") \
    X(MONITOR_REGISTERS_OFFSET       +  8,  pm_register_spill,       "performance monitor, register spill") \
    X(MONITOR_REGISTERS_OFFSET       +  9,  pm_register_fill,        "performance monitor, register fill") \
    X(MONITOR_REGISTERS_OFFSET       + 10,  pm_l1i_cache_hit,        "performance monitor, instruction cache hit") \
    X(MONITOR_REGISTERS_OFFSET       + 11,  pm_l1i_cache_miss,       "performance monitor, instruction cache miss") \
    X(MONITOR_REGISTERS_OFFSET       + 12,  pm_l1d_cache_hit,        "performance monitor, data cache hit") \
    X(MONITOR_REGISTERS_OFFSET       + 13,  pm_l1d_cache_miss,       "performance monitor, data cache miss") \
    X(MONITOR_REGISTERS_OFFSET       + 14,  pm_code_tlb_hit,         "performance monitor, code TLB hit") \
    X(MONITOR_REGISTERS_OFFSET       + 15,  pm_code_tlb_miss,        "performance monitor, code TLB miss") \
    X(MONITOR_REGISTERS_OFFSET       + 16,  pm_data_tlb_hit,         "performance monitor, data TLB hit") \
    X(MONITOR_REGISTERS_OFFSET       + 17,  pm_data_tlb_miss,        "performance monitor, data TLB miss") \
    X(MONITOR_REGISTERS_OFFSET       + 18,  pm_backstore_tlb_hit,    "performance monitor, backstore TLB hit") \
    X(MONITOR_REGISTERS_OFFSET       + 19,  pm_backstore_tlb_miss,   "performance monitor, backstore TLB miss") \
    X(MONITOR_REGISTERS_OFFSET       + 20,  pm_unaligned_read,       "performance monitor, unaligned read") \
    X(MONITOR_REGISTERS_OFFSET       + 21,  pm_unaligned_write,      "performance monitor, unaligned write") \
    X(CPUID_REGISTERS_OFFSET         +  0,  id_size,                 "cpuid size") \
    X(CPUID_REGISTERS_OFFSET         +  1,  id_version,              "cpuid version") \
    X(CPUID_REGISTERS_OFFSET         +  2,  id_capabilities,         "cpuid capabilities") \
    X(CPUID_REGISTERS_OFFSET         +  3,  id_l1i,                  "cpuid L1 instruction cache info") \
    X(CPUID_REGISTERS_OFFSET         +  4,  id_l1d,                  "cpuid L1 data cache info") \
    X(CPUID_REGISTERS_OFFSET         +  5,  id_l2d,                  "cpuid L2 data cache info") \
    X(CPUID_REGISTERS_OFFSET         +  6,  id_l3d,                  "cpuid L3 data cache info") \
    X(CPUID_REGISTERS_OFFSET         +  7,  id_l1_itlb,              "cpuid L1 instruction TLB info") \
    X(CPUID_REGISTERS_OFFSET         +  8,  id_l1_dtlb,              "cpuid L1 data TLB info") \
    X(CPUID_REGISTERS_OFFSET         +  9,  id_l2_tlb,               "cpuid L2 data TLB info") \
    X(CPUID_REGISTERS_OFFSET         + 10,  id_perfmon_max,          "cpuid performane monitor size") \

enum {
    DATA_BREAKPOINTS_NUMBER = 4,
    INSTRUCTION_BREAKPOINTS_NUMBER = 4,
    CPUID_REGISTERS_NUMBER = 11,
    MONITOR_REGISTERS_NUMBER = 22,
};

#define SPECIAL_REGISTER_ASM_PREFIX "__sreg_"

enum ESpecialRegister : u32 {
#define SPECIAL_REGISTER_ENUM_X(value, name, descr) reg_##name = value,
    DECLARE_SPECIAL_REGISTERS(SPECIAL_REGISTER_ENUM_X)
#undef SPECIAL_REGISTER_ENUM_X
};
std::ostream& operator<<(std::ostream& out, ESpecialRegister eid);

static_assert(reg_pic_priority_1 == reg_pic_priority_0 + 1);
static_assert(reg_pic_priority_2 == reg_pic_priority_0 + 2);
static_assert(reg_pic_priority_3 == reg_pic_priority_0 + 3);
static_assert(reg_pic_priority_4 == reg_pic_priority_0 + 4);
static_assert(reg_pic_priority_5 == reg_pic_priority_0 + 5);
static_assert(reg_pic_priority_6 == reg_pic_priority_0 + 6);
static_assert(reg_pic_priority_7 == reg_pic_priority_0 + 7);

/***************************************************************************
* General registers
***************************************************************************/
#define STACKED_REGS(X)                                                   \
    X(  0) X(  1) X(  2) X(  3) X(  4) X(  5) X(  6) X(  7) X(  8) X(  9) \
    X( 10) X( 11) X( 12) X( 13) X( 14) X( 15) X( 16) X( 17) X( 18) X( 19) \
    X( 20) X( 21) X( 22) X( 23) X( 24) X( 25) X( 26) X( 27) X( 28) X( 29) \
    X( 30) X( 31) X( 32) X( 33) X( 34) X( 35) X( 36) X( 37) X( 38) X( 39) \
    X( 40) X( 41) X( 42) X( 43) X( 44) X( 45) X( 46) X( 47) X( 48) X( 49) \
    X( 50) X( 51) X( 52) X( 53) X( 54) X( 55) X( 56) X( 57) X( 58) X( 59) \
    X( 60) X( 61) X( 62) X( 63) X( 64) X( 65) X( 66) X( 67) X( 68) X( 69) \
    X( 70) X( 71) X( 72) X( 73) X( 74) X( 75) X( 76) X( 77) X( 78) X( 79) \
    X( 80) X( 81) X( 82) X( 83) X( 84) X( 85) X( 86) X( 87) X( 88) X( 89) \
    X( 90) X( 91) X( 92) X( 93) X( 94) X( 95) X( 96) X( 97) X( 98) X( 99) \
    X(100) X(101) X(102) X(103) X(104) X(105) X(106) X(107) X(108) X(109) \
    X(110) X(111) X(112) X(113) X(114) X(115) X(116) X(117) X(118) X(119) \

static_assert(num_static_regs == 8);

#define STATIC_REGS(X) X(g0) X(g1) X(g2) X(g3) X(tp) X(fp) X(sp) X(gz)

enum EGeneralRegister : u8 {
#define STACKED_NAME(NUM) reg_r ## NUM,
    STACKED_REGS(STACKED_NAME)
#undef STACKED_NAME
#define STATIC_NAME(NAME) reg_ ## NAME,
    STATIC_REGS(STATIC_NAME)
#undef STATIC_NAME
};

static_assert(reg_tp == 124); // TP - thread pointer
static_assert(reg_fp == 125); // FP - frame pointer
static_assert(reg_sp == 126); // SP - stack pointer
static_assert(reg_gz == 127); // GZ - zero register

std::ostream& operator<<(std::ostream& out, EGeneralRegister eid);

/***************************************************************************
* predefined instruction fields: rounding modes (fpu rounding modes extended by dynamic)
***************************************************************************/
enum class RoundingMode : u8 {
    RNE = static_cast<u8>(fpu::RoundingMode::RM_RNE), // Round to Nearest, ties to Even
    RDN = static_cast<u8>(fpu::RoundingMode::RM_RDN), // Round Down
    RUP = static_cast<u8>(fpu::RoundingMode::RM_RUP), // Round Up
    RTZ = static_cast<u8>(fpu::RoundingMode::RM_RTZ), // Round towards Zero
    RMM = static_cast<u8>(fpu::RoundingMode::RM_RMM), // Round to Nearest, ties to Max Magnitude
    RNO = static_cast<u8>(fpu::RoundingMode::RM_RNO), // Round to Nearest, ties to Odd
    RTO = static_cast<u8>(fpu::RoundingMode::RM_RTO), // Round to Odd (Von Neumann)
    DYN = 7, // dynamic mode
    Default = DYN
};

std::string_view RoundingMode2Str(RoundingMode value);
std::ostream& operator<<(std::ostream& out, RoundingMode value);

/***************************************************************************
* predefined instruction fields: memory ordering
***************************************************************************/
enum class MemoryOrdering : u8 {
    RELAXED = 0,
    ACQUIRE = 1,
    RELEASE = 2,
    ACQ_REL = 3,
    SEQ_CST = 7,
    Default = RELAXED
};

std::string_view MemoryOrdering2Str(MemoryOrdering value);
std::ostream& operator<<(std::ostream& out, MemoryOrdering value);

/***************************************************************************
* fixed interrupt numbers
***************************************************************************/
#define DECLARE_FIXED_INTERRUPT_TABLE(X) \
    X( 0, machine_check) \
    X( 1, nonmaskable_interrupt) \
    X( 2, divide_by_zero) \
    X( 3, breakpoint) \
    X( 4, external_interrupt) \
    X( 5, illegal_instruction) \
    X( 6, general_protection) \
    X( 7, invalid_parameter) \
    X( 8, unaligned_address) \
    X( 9, invalid_address) \
    X(10, page_fault) \
    X(11, halt) \
    X(12, floating_point_trap) \
    X(13, debug_trap)

enum EFixedInterrupt : u8 {
#define FIXED_INTERRUPT_X(value, name) fixed_int_ ## name = value,
    DECLARE_FIXED_INTERRUPT_TABLE(FIXED_INTERRUPT_X)
#undef FIXED_INTERRUPT_X
};

/***************************************************************************
* sys instruction commands
***************************************************************************/
#define DECLARE_SYSTEM_COMMANDS(X) \
    X(1, interrupt_acknowledge) \
    X(2, interrupt_drop) \
    X(3, interrupt_deactivate) \
    X(4, interrupt_disable) \

enum ESystemCommand : u32 {
#define X(value, name) sys_command_ ## name = value,
    DECLARE_SYSTEM_COMMANDS(X)
#undef X
};

} // namespace postrisc
