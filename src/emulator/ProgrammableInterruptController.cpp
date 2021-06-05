#include "util/common.hpp"
#include "ProgrammableInterruptController.hpp"

namespace postrisc {

void ProgrammableInterruptController::reset(u32 coreid)
{
    std::lock_guard<std::mutex> guard(lock);

    irr[0] = irr[1] = irr[2] = irr[3] = 0;
    in_service.fill(0);
    trigger_mode.fill(0);

    local_cmci.reset();
    local_timer.reset();
    local_thermal.reset();
    local_pmi.reset();
    local_error.reset();
    local_lint0.reset();
    local_lint1.reset();

    priority.set(255);
    priority_class.set(0);

    lid.set(coreid);
    m_IsInterruptRequest = false;
}

Result ProgrammableInterruptController::post_interrupt(Result event)
{
    std::lock_guard<std::mutex> guard(lock);

    const u32 vector = event.GetVector();
    const u32 index = (vector & 255) / 64;
    const u32 offset = vector & 63;

    LOG_DEBUG(LOG_EMULATOR) << "index=" << index << " offset=" << offset;
    irr[index] |= U64C(1) << offset;
    m_IsInterruptRequest = true;
    return Result::ok();
}

u32 ProgrammableInterruptController::read_vector()
{
    std::lock_guard<std::mutex> guard(lock);

    // search from highest priority
    for (int i = 3; i >= 0; --i) {
        if (irr[i] == 0) continue;

        const u32 bitpos = util::count_trailing_zeros::func(irr[i]);
        LOG_DEBUG(LOG_EMULATOR) << "index=" << i
                                << " irr=" << std::bitset<64>(irr[i])
                                << " offset=" << bitpos;

        const u64 flag = U64C(1) << bitpos;

        irr[i] &= ~flag; // clear irr
        in_service[i] |= flag;  // set in_service

        if (   irr[0] == U64C(0)
            && irr[1] == U64C(0)
            && irr[2] == U64C(0)
            && irr[3] == U64C(0)
           ) {
            m_IsInterruptRequest = false;
        }

        const u32 vector = i*64 + bitpos;
        return vector;
    }

    // spurious vector
    LOG_DEBUG(LOG_EMULATOR) << "spurious vector 0";
    return 0;
}

void ProgrammableInterruptController::EndOfInterrupt(u64 vector)
{
    std::lock_guard<std::mutex> guard(lock);

    const u32 index = (vector & 255) / 64;
    const u32 offset = vector & 63;

    in_service[index] &= ~(U64C(1) << offset);
}

} // namespace postrisc
