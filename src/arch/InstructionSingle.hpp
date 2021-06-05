#pragma once

#include "util/common.hpp"
#include "instruction_fields.hpp"
#include "opcode.hpp"

namespace postrisc {

/***************************************************************************
* sign or zero field-extraction functions
***************************************************************************/

// constexpr inline u64 get_ubf(u64 cmd, unsigned int disp, unsigned int size, disp, size) const { return (src << (64-disp-size)) >> (64-size); }

constexpr ALWAYS_INLINE u64 get_ubitfield(u64 src, u32 disp, u32 size)
{
    return (src >> disp) & util::makemask<u64>(size);
}

constexpr ALWAYS_INLINE i64 get_sbitfield(i64 src, u32 disp, u32 size)
{
    return (src << (64-disp-size)) >> (64-size);
}

/***************************************************************************
* single-slot instruction
***************************************************************************/
class InstructionSingle {
public:
    static const int SlotsNum = 1;

    constexpr explicit InstructionSingle(u64 c) : cmd(c) {}

    EInstructionID decode(void) const;

    u64 GetRaw(void) const { return cmd; }

    EInstructionOpcode GetOpcode(void) const {
        return static_cast<EInstructionOpcode>(get_u(disp_opcode, bits_per_opcode));
    }
    void SetOpcode(u32 opcode) {
        set_u(opcode, disp_opcode, bits_per_opcode);
    }

    u32 ra(void) const { return GetRegister(disp_reg_a); }
    u32 rb(void) const { return GetRegister(disp_reg_b); }
    u32 rc(void) const { return GetRegister(disp_reg_c); }
    u32 rd(void) const { return GetRegister(disp_reg_d); }

    // special register
    u32 rs(void) const { return GetRegister(disp_reg_c); }

    void set_ra(u32 regnum) { SetRegister(regnum, disp_reg_a); }
    void set_rb(u32 regnum) { SetRegister(regnum, disp_reg_b); }
    void set_rc(u32 regnum) { SetRegister(regnum, disp_reg_c); }
    void set_rd(u32 regnum) { SetRegister(regnum, disp_reg_d); }

    // special register
    void set_rs(u32 regnum) { SetRegister(regnum, disp_reg_c); }

    u32 get_shamt_b(void) const { return GetShiftAmount(disp_reg_b); }
    u32 get_shamt_c(void) const { return GetShiftAmount(disp_reg_c); }
    u32 get_shamt_d(void) const { return GetShiftAmount(disp_reg_d); }
    u32 get_shamt_e(void) const { return GetShiftAmount(disp_reg_e); }

    void set_shamt_b(u32 shamt) { SetShiftAmount(shamt, disp_reg_b); }
    void set_shamt_c(u32 shamt) { SetShiftAmount(shamt, disp_reg_c); }
    void set_shamt_d(u32 shamt) { SetShiftAmount(shamt, disp_reg_d); }
    void set_shamt_e(u32 shamt) { SetShiftAmount(shamt, disp_reg_e); }

    // nullification distances
    u64 get_nullify_yes(void) const { return get_u(disp_nullify_dist_yes, bits_per_nullify_dist); }
    u64 get_nullify_not(void) const { return get_u(disp_nullify_dist_no , bits_per_nullify_dist); }

    void set_nullify_yes(u64 mask) { set_u(mask, disp_nullify_dist_yes, bits_per_nullify_dist); }
    void set_nullify_not(u64 mask) { set_u(mask, disp_nullify_dist_no, bits_per_nullify_dist);  }

    RoundingMode GetRoundingMode(void) const {
        return static_cast<RoundingMode>(get_u(disp_rounding_mode, bits_per_rounding_mode));
    }
    void SetRoundingMode(RoundingMode rm) {
        set_u(static_cast<u64>(rm), disp_rounding_mode, bits_per_rounding_mode);
    }

    MemoryOrdering GetMemoryOrdering(void) const {
        return static_cast<MemoryOrdering>(get_u(disp_memory_ordering, bits_per_memory_ordering));
    }
    void SetMemoryOrdering(MemoryOrdering ordering) {
        set_u(static_cast<u64>(ordering), disp_memory_ordering, bits_per_memory_ordering);
    }

    i64 GetIndexedDisplacement(void) const {
        return get_s(disp_indexed_disp, bits_per_indexed_disp);
    }
    void SetIndexedDisplacement(i64 disp) {
        set_s(disp, disp_indexed_disp, bits_per_indexed_disp);
    }

    u32 GetIndexedScale(void) const {
        return static_cast<u32>(get_u(disp_indexed_scale, bits_per_indexed_scale));
    }
    void SetIndexedScale(u32 scale) {
        set_u(scale, disp_indexed_scale, bits_per_indexed_scale);
    }

    i64 GetStrideSimm(void) const {
        return (get_s(disp_update_stride_high, bits_per_update_stride_high) << bits_per_update_stride_low)
               | get_u(disp_update_stride_low, bits_per_update_stride_low);
    }
    u64 GetStrideUimm(void) const {
        return (get_u(disp_update_stride_high, bits_per_update_stride_high) << bits_per_update_stride_low)
               | get_u(disp_update_stride_low, bits_per_update_stride_low);
    }

    void SetStrideSimm(i64 stride) {
        set_u(stride, disp_update_stride_low, bits_per_update_stride_low);
        set_s(stride >> bits_per_update_stride_low, disp_update_stride_high, bits_per_update_stride_high);
    }
    void SetStrideUimm(u64 stride) {
        set_u(stride, disp_update_stride_low, bits_per_update_stride_low);
        set_u(stride >> bits_per_update_stride_low, disp_update_stride_high, bits_per_update_stride_high);
    }

    u64 GetFpClassifyMask(void) const { return GetStrideUimm(); }
    void SetFpClassifyMask(u64 stride) { SetStrideUimm(stride); }

    i64 get_bin_simm(void) const { return get_s(disp_binimm, bits_per_binimm); }
    u64 get_bin_uimm(void) const { return get_u(disp_binimm, bits_per_binimm); }
    void set_bin_simm(i64 imm) { set_s(imm, disp_binimm, bits_per_binimm); }
    void set_bin_uimm(u64 imm) { set_u(imm, disp_binimm, bits_per_binimm); }

    i64 get_mid_bin_simm(void) const { return get_s(disp_mid_binimm, bits_per_mid_binimm); }
    u64 get_mid_bin_uimm(void) const { return get_u(disp_mid_binimm, bits_per_mid_binimm); }
    void set_mid_bin_simm(i64 imm) { set_s(imm, disp_mid_binimm, bits_per_mid_binimm); }
    void set_mid_bin_uimm(u64 imm) { set_u(imm, disp_mid_binimm, bits_per_mid_binimm); }

    u64 getSpecialRegisterImmediate(void) const {
        return get_mid_bin_uimm();
    }
    void setSpecialRegisterImmediate(u64 imm) {
        return set_mid_bin_uimm(imm);
    }

    i64 get_brc_simm(void) const { return get_s(disp_brci_imm, bits_per_brci_imm); }
    u64 get_brc_uimm(void) const { return get_u(disp_brci_imm, bits_per_brci_imm); }
    void set_brc_simm(i64 imm) { set_s(imm, disp_brci_imm, bits_per_brci_imm); }
    void set_brc_uimm(u64 imm) { set_u(imm, disp_brci_imm, bits_per_brci_imm); }

    i64 get_ldi(void) const {
        return get_s(disp_call, bits_per_call);
    }
    void set_ldi(i64 imm) {
        set_s(imm, disp_call, bits_per_call);
    }

    i64 GetJumpDisplacement(void) const {
        return get_s(disp_call, bits_per_call);
    }
    void SetJumpDisplacement(i64 branch) {
        set_s(branch, disp_call, bits_per_call);
    }

    u64 GetLoopStride(void) const {
        return get_u(disp_loop_stride, bits_per_loop_stride);
    }
    void SetLoopStride(u64 stride) {
        set_u(stride, disp_loop_stride, bits_per_loop_stride);
    }

    // alloc/alloc.sp framesize
    u32 GetFrameSize(void) const {
        return static_cast<u32>(get_u(disp_framesize, bits_per_framesize));
    }
    void SetFrameSize(u32 frameSize) {
        set_u(frameSize, disp_framesize, bits_per_framesize);
    }

    u64 GetForwardBranch(void) const {
        return get_u(disp_call, bits_per_call);
    }
    void SetForwardBranch(u64 branch) {
        set_u(branch, disp_call, bits_per_call);
    }


    i64 GetBranchDisplacement(void) const {
        return get_s(disp_branch, bits_per_branch);
    }
    void SetBranchDisplacement(i64 branch) {
        set_s(branch, disp_branch, bits_per_branch);
    }

    i64 GetLoopDisplacement(void) const {
        return get_s(disp_loop_disp, bits_per_loop_disp);
    }
    void SetLoopDisplacement(i64 branch) {
        set_s(branch, disp_loop_disp, bits_per_loop_disp);
    }

    // various computation helpers
    u64 ComputeForwardRelative(u64 ip) const { return ip + forward_offset_alignment * GetForwardBranch(); }
    u64 ComputeJumpRelative   (u64 ip) const { return ip + bytes_per_bundle * GetJumpDisplacement(); }
    u64 ComputeBranchRelative (u64 ip) const { return ip + bytes_per_bundle * GetBranchDisplacement(); }
    u64 ComputeLoopRelative   (u64 ip) const { return ip + bytes_per_bundle * GetLoopDisplacement(); }

    // opx
    u32 GetMiscOpx   (void) const { return static_cast<u32>(get_u(disp_misc_opx, bits_per_misc_opx));  }
    u32 GetFusedOpx  (void) const { return static_cast<u32>(get_u(disp_fused_opx, bits_per_fused_opx)); }
    u32 GetRaOpx     (void) const { return static_cast<u32>(GetRegister(disp_reg_a)); }
    u32 GetBranchOpx (void) const { return static_cast<u32>(get_u(disp_branch_opx, bits_per_branch_opx)); }
    u32 GetIndexedOpx(void) const { return static_cast<u32>(get_u(disp_indexed_opx, bits_per_indexed_opx)); }

    friend std::ostream& operator<<(std::ostream& out, const InstructionSingle insn) {
        return out << fmt::hex<u64, nibbles_per_slot>(insn.GetRaw());
    }

protected:
    i64 get_s(EInstructionOffset disp, EInstructionSize size) const {
        return get_sbitfield(cmd, static_cast<u32>(disp), static_cast<u32>(size));
    }
    u64 get_u(EInstructionOffset disp, EInstructionSize size) const {
        return get_ubitfield(cmd, static_cast<u32>(disp), static_cast<u32>(size));
    }

    void set_s(i64 value, EInstructionOffset disp, EInstructionSize size) {
        value &= util::makemask<u64>(size);
        cmd |= value << disp;
    }

    void set_u(u64 value, EInstructionOffset disp, EInstructionSize size) {
        value &= util::makemask<u64>(size);
        cmd |= value << disp;
    }

private:
    // get register number in various positions
    u32 GetRegister(const EInstructionOffset disp) const {
        return static_cast<u32>(get_u(disp, bits_per_register));
    }
    void SetRegister(u32 regnum, const EInstructionOffset disp) {
        set_u(regnum, disp, bits_per_register);
    }

    // get shift amounts in various positions
    u32 GetShiftAmount(const EInstructionOffset disp) const {
        return static_cast<u32>(get_u(disp, bits_per_shamt));
    }
    void SetShiftAmount(u32 shamt, const EInstructionOffset disp) {
        set_u(shamt, disp, bits_per_shamt);
    }

protected:
    u64  cmd;
};


ALWAYS_INLINE EInstructionID InstructionSingle::decode(void) const
{
    u32 opx;
    const EInstructionOpcode opcode = GetOpcode();

    switch (opcode) {
        case EInstructionOpcode::opcode_misc:
            return Encoding::opx_misc[ GetMiscOpx() ];

        case EInstructionOpcode::opcode_fused:
            opx = GetFusedOpx();
            switch (opx) {
                case opcode_nulh: return Encoding::opx_nulh[ GetBranchOpx() ];
                case opcode_nulw: return Encoding::opx_nulw[ GetBranchOpx() ];
                case opcode_nuld: return Encoding::opx_nuld[ GetBranchOpx() ];
                case opcode_nulq: return Encoding::opx_nulq[ GetBranchOpx() ];
                default:
                    return Encoding::opx_fused[opx];
            }
            break;

        case EInstructionOpcode::opcode_raopx: return Encoding::opx_raopx[ GetRaOpx() ];

        case EInstructionOpcode::opcode_brh: return Encoding::opx_brh[ GetBranchOpx() ];
        case EInstructionOpcode::opcode_brw: return Encoding::opx_brw[ GetBranchOpx() ];
        case EInstructionOpcode::opcode_brd: return Encoding::opx_brd[ GetBranchOpx() ];
        case EInstructionOpcode::opcode_brq: return Encoding::opx_brq[ GetBranchOpx() ];

        case EInstructionOpcode::opcode_loop:   return Encoding::opx_loop  [ GetBranchOpx() ];

        case EInstructionOpcode::opcode_memxsd: return Encoding::opx_memxsd[ GetIndexedOpx() ];
        case EInstructionOpcode::opcode_memxud: return Encoding::opx_memxud[ GetIndexedOpx() ];
        case EInstructionOpcode::opcode_memxsw: return Encoding::opx_memxsw[ GetIndexedOpx() ];
        case EInstructionOpcode::opcode_memxuw: return Encoding::opx_memxuw[ GetIndexedOpx() ];

        case EInstructionOpcode::opcode_fmah: return Encoding::opx_fmah[ GetIndexedOpx() ];
        case EInstructionOpcode::opcode_fmas: return Encoding::opx_fmas[ GetIndexedOpx() ];
        case EInstructionOpcode::opcode_fmad: return Encoding::opx_fmad[ GetIndexedOpx() ];
        case EInstructionOpcode::opcode_fmaq: return Encoding::opx_fmaq[ GetIndexedOpx() ];

        default:
            assert(opcode < Encoding::opx_opcode.size());
            return Encoding::opx_opcode[opcode];
    }
}

} // namespace postrisc
