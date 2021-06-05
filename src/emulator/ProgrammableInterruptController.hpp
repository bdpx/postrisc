#pragma once

#include "Result.hpp"
#include "GeneralRegister.hpp"
#include "FixedCounter.hpp"

// programmable interrupts controller

namespace postrisc {

enum TriggerMode : u8 {
    Edge = 0, Level = 1
};
enum PinPolarity : u8 {
    None = 0, Low = 0, High = 1
};

/***************************************************************************
*
***************************************************************************/
class InterruptCtrl {
public:
    u64 get(void) const { return threshold; }
    void set_threshold(u8 v) { threshold = v; }

    Result set(const GeneralRegister& v) {
        const u128 x = v.scalar<u128>();
        if (unlikely((x & util::makemask<u128>(bits_per_interrupt_priority)) != x)) {
            LOG_ERROR(LOG_EXCEPTION) << "invalid interrupt control value: " << fmt::hex(x);
            return Result::invalid_parameter;
        }
        threshold = static_cast<u8>(x);
        return Result::ok();
    }

    Result dump(std::ostream& out) const {
        out << fmt::hex(get()) << " threshold=" << +threshold;
        return Result::ok();
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(threshold);
    }

private:
    u8 threshold = util::makemask<u8>(bits_per_interrupt_priority); // idle
};

/***************************************************************************
* main PIC class
***************************************************************************/
class ProgrammableInterruptController {
friend class Core;
public:
    void reset(u32 coreid) {
        std::lock_guard<std::mutex> guard(lock);

        active_priorities = 0;
        ctrl.set_threshold(63);
        lid.set(coreid);
        m_IsInterruptRequest = false;
    }

    Result post_interrupt(Result event) {
        std::lock_guard<std::mutex> guard(lock);

        const u32 vector = event.GetVector();
        const u32 offset = vector & 127;

        LOG_DEBUG(LOG_EMULATOR) << " offset=" << offset;
        pending |= static_cast<u128>(1) << offset;
        m_IsInterruptRequest = true;
        return Result::ok();
    }

    u32 read_vector() {
        std::lock_guard<std::mutex> guard(lock);

        // search from highest priority
        if (!pending) {
           // spurious vector
           LOG_DEBUG(LOG_EMULATOR) << "spurious vector 0";
           return 0;
        }

        const u32 bitpos = util::count_trailing_zeros::func(pending);
        LOG_DEBUG(LOG_EMULATOR) << " pending=" << fmt::hex(pending)
                                << " offset=" << bitpos;

        const u128 flag = static_cast<u128>(1) << bitpos;
        pending &= ~flag; // clear irr
        active |= flag;  // set in_service

        if (!pending) {
            m_IsInterruptRequest = false;
        }

        const u32 vector = bitpos;
        return vector;
    }

    Result EndOfInterrupt(u64 vector) {
        std::lock_guard<std::mutex> guard(lock);

        const u32 offset = vector & 127;
        active &= ~(static_cast<u128>(1) << offset);
        return Result::ok();
    }

    bool IsInterruptRequest(void) const { return m_IsInterruptRequest; }

    u128 get_priorities(u32 index) const {
        u128 value = 0;
        for (u32 i = 0; i < 16; i++) {
            value |= static_cast<u128>(priorities[16*index + i]) << (8*i);
        }
        return value;
    }

    Result set_priorities(u128 value, u32 index) {
        for (u32 i = 0; i < 16; i++) {
            priorities[16*index + i] = value & util::makemask<u8>(bits_per_interrupt_priority);
            value >>= 8;
        }
        return Result::ok();
    }

    Result dump_priorities(std::ostream& out, u32 index) const {
        out << fmt::hex(get_priorities(index));
        for (u32 i = 0; i < 16; i++) {
            const u32 vector = 16*index + i;
            out << ' ' << fmt::hex(priorities[vector]);
        }
        return Result::ok();
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(enable);
        ar & BOOST_SERIALIZATION_NVP(trigger_mode);
        ar & BOOST_SERIALIZATION_NVP(active);
        ar & BOOST_SERIALIZATION_NVP(pending);

        for (auto& x : priorities) {
            ar & BOOST_SERIALIZATION_NVP(x);
        }

        ar & BOOST_SERIALIZATION_NVP(lid);
        ar & BOOST_SERIALIZATION_NVP(status);
        ar & BOOST_SERIALIZATION_NVP(active_priorities);
        ar & BOOST_SERIALIZATION_NVP(ctrl);

        ar & BOOST_SERIALIZATION_NVP(m_IsInterruptRequest);
    }

private:
    u128 enable{};
    u128 trigger_mode{};
    u128 active{};
    u128 pending{};
    u8 priorities[128]{};

    u32 status{};
    u32 ipi{};
    u32 self{};
    u32 active_priorities{};

    FixedAddress<bits_per_processor_id, u32, util::makemask<u128>(bits_per_processor_id)> lid; // processor identification

    InterruptCtrl ctrl;

    bool m_IsInterruptRequest{};
    std::mutex lock;
};

} // namespace postrisc
