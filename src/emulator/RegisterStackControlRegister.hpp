#pragma once

/*
initial state:         UUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUU
1 frame:               11111111UUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUU
2 frame:               111111112222222222222222222UUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUUU
3 frame:               1111111122222222222222222223333333333333333333333333UUUUUUUUUUUU
4 frame (16 spilled):  44SSSSSSSSSSSSSS222222222223333333333333333333333333444444444444
5 frame (16 spilled):  445555555555SSSS222222222223333333333333333333333333444444444444
6 frame (32 spilled):  44555555555566666666SSSSSSSSSSSS33333333333333333333444444444444
*/

namespace postrisc {

/***************************************************************************
* Register rotate and frame state: rsc
***************************************************************************/
class RegisterStackControlRegister {
    enum {
         nbits         = 8,
         sof_offset    = 0 * nbits,
         bof_offset    = 1 * nbits,
         soc_offset    = 2 * nbits,
         ndirty_offset = 3 * nbits,
    };

public:
    // number of the one spilling/filling batch for rotating general registers
    static const u32 BatchGranularity = 1 << log_bytes_per_batch_granularity; // 16 * 4 bytes

public:
    Result set(u64 value) {
        if (unlikely((value & util::makemask<u64>(bits_per_register)) != value)) {
            LOG_ERROR(LOG_EXCEPTION) << "Invalid backstore_ctrl write value: " << fmt::hex(value);
            return Result::invalid_parameter;
        }

        const u64 mask = util::makemask<u64>(nbits);

        m_SizeOfFrame  = static_cast<u32>((value >>    sof_offset) & mask);
        SetBottomOfFrame(static_cast<u32>((value >>    bof_offset) & mask));
        m_SizeOfClear  = static_cast<u32>((value >>    soc_offset) & mask);
        m_SizeOfDirty  = static_cast<u32>((value >> ndirty_offset) & mask);

        return Result::ok();
    }


    u64 get(void) const {
        return (static_cast<u64>(m_SizeOfFrame)    <<    sof_offset) |
               (static_cast<u64>(m_BottomOfFrame)  <<    bof_offset) |
               (static_cast<u64>(m_SizeOfClear)    <<    soc_offset) |
               (static_cast<u64>(m_SizeOfDirty)    << ndirty_offset);
    }

    void SetBottomOfFrame(u32 newBottomOfFrame) { m_BottomOfFrame = newBottomOfFrame; }
    u32 GetSizeOfFrame(void) const { return m_SizeOfFrame; }
    bool inFrame(u32 r) const { return r < base_rotate_regs + m_SizeOfFrame; }
    bool IsOutOfFrame(u32 regnum) const { return regnum >= m_SizeOfFrame; }

    u32 rotate(u32 regnum) const {
        assert(m_SizeOfFrame <= max_stacked_framesize);
        assert(m_BottomOfFrame < phys_stacked_regs);
        return (regnum + m_BottomOfFrame) % phys_stacked_regs;
    }

    u32 get_bod(void) const {
        // return gpr[-sod] position
        const u32 result = rotate(phys_stacked_regs - m_SizeOfDirty);
        assert(result % BatchGranularity == 0);
        return result;
    }

    u32 GetFillEntry(void) const {
        return rotate(phys_stacked_regs - BatchGranularity - m_SizeOfDirty);
    }

    static u32 RegStaticToPhys(u32 regnum) {
        return regnum + (phys_stacked_regs - max_stacked_framesize);
    }

    static bool IsStaticPhysical(u32 regnum) { return regnum > phys_stacked_regs; }

    u32 PhysicalToLogical(u32 regnum) {
        if (IsStaticPhysical(regnum))
            return regnum - (phys_stacked_regs - max_stacked_framesize);
        else
            return (regnum + phys_stacked_regs - m_BottomOfFrame) % phys_stacked_regs;
    }

    bool CanAllocateFrame(u32 newSizeOfFrame) const {
        assert(newSizeOfFrame <= 120);
        return newSizeOfFrame + m_SizeOfDirty <= phys_stacked_regs;
    }

    void ShrinkDirtySection(u32 count) { m_SizeOfDirty -= count; }
    bool CanRestoreFrame(u32 sizeOfFrame) const { return m_SizeOfDirty >= sizeOfFrame; }

    void EnhanceDirtySection(u32 count) {
        m_SizeOfDirty += count;
    }

    // update register stack, mark numregs registers as dirty
    void AllocateFrame(u32 newSizeOfFrame) {
        assert(newSizeOfFrame <= max_stacked_framesize);
        // extend but not shrink
        LOG_DEBUG(LOG_REGISTER_ROTATION) << "old sof=" << m_SizeOfFrame;
        m_SizeOfFrame = std::max(m_SizeOfFrame, newSizeOfFrame);
        LOG_DEBUG(LOG_REGISTER_ROTATION) << "new sof=" << m_SizeOfFrame;
    }

    Result ShrinkFrame(u32 newSizeOfFrame) {
        assert(m_SizeOfFrame <= max_stacked_framesize);
        // shrink during subroutine return can't be more than current frame
        if (newSizeOfFrame > m_SizeOfFrame) {
            LOG_ERROR(LOG_REGISTER_ROTATION) << "newSizeOfFrame=" << newSizeOfFrame;
            return Result::invalid_parameter;
        }
        LOG_DEBUG(LOG_REGISTER_ROTATION) << "sof: old=" << m_SizeOfFrame << " new=" <<newSizeOfFrame;
        m_SizeOfFrame = newSizeOfFrame;
        return Result::ok();
    }

    void RestoreOnReturn(u32 prevSizeOfFrame, u32 framesize) {
        assert(m_SizeOfDirty >= prevSizeOfFrame);
        m_SizeOfDirty -= prevSizeOfFrame;
        SetBottomOfFrame(rotate(phys_stacked_regs - prevSizeOfFrame));
        // AllocateFrame(prevSizeOfFrame + framesize);
        assert(prevSizeOfFrame + framesize <= max_stacked_framesize);
        LOG_DEBUG(LOG_REGISTER_ROTATION) << "old sof=" << m_SizeOfFrame;
        m_SizeOfFrame = prevSizeOfFrame + framesize;
        LOG_DEBUG(LOG_REGISTER_ROTATION) << "new sof=" << m_SizeOfFrame;
    }

    u32 PreserveFrame(u32 numregs) {
        assert(numregs <= m_SizeOfFrame);
        SetBottomOfFrame((m_BottomOfFrame + numregs) % phys_stacked_regs);
        m_SizeOfDirty += numregs;
        assert(m_SizeOfDirty <= phys_stacked_regs);
        LOG_DEBUG(LOG_REGISTER_ROTATION) << "old sof=" << m_SizeOfFrame;
        m_SizeOfFrame -= numregs;
        LOG_DEBUG(LOG_REGISTER_ROTATION) << "new sof=" << m_SizeOfFrame;
        return m_SizeOfFrame;
    }

    void CoverFrame(void) { PreserveFrame(m_SizeOfFrame); }

    void reset(void) {
        // after reset all stacked registers are available
        m_SizeOfFrame = 0; //max_stacked_framesize;
        LOG_DEBUG(LOG_REGISTER_ROTATION) << "sof=" << m_SizeOfFrame;
        SetBottomOfFrame(0);
        m_SizeOfClear = 0;
        m_SizeOfDirty = 0;
    }

    friend std::ostream& operator<<(std::ostream& out, const RegisterStackControlRegister& rsc) {
        return out << fmt::hex(rsc.get())
               << " sof=" << rsc.m_SizeOfFrame
               << " bof=" << rsc.m_BottomOfFrame
               << " soc=" << rsc.m_SizeOfClear
               << " ndirty=" << rsc.m_SizeOfDirty
               << " bod=" << rsc.get_bod();
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(m_BottomOfFrame);
        ar & BOOST_SERIALIZATION_NVP(m_SizeOfFrame);
        ar & BOOST_SERIALIZATION_NVP(m_SizeOfClear);
        ar & BOOST_SERIALIZATION_NVP(m_SizeOfDirty);
    }

private:
    u32 m_BottomOfFrame{};  // bottom of frame
    u32 m_SizeOfFrame{};    // size of frame
    u32 m_SizeOfClear{};    // size of clean
    u32 m_SizeOfDirty{};    // size of dirty
};

} // namespace postrisc
