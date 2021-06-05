#pragma once

#include "Result.hpp"
#include "GeneralRegister.hpp"
#include "FixedCounter.hpp"

// programmable interrupts controller

namespace postrisc {

/***************************************************************************
* icr
*
* 3210987654321098765432109876543210987654321098765432109876543210
* pppppppppppppppppppppppppppppppp-----------------ddd----vvvvvvvv
*
***************************************************************************/
class InterruptionControlRegister {
public:
    static const u64 MASK_VALID_ICR =   (
        (util::makemask<u64>(bits_per_processor_id)  << 32) |
        (util::makemask<u64>(bits_per_int_vector)    << 0) |
        (util::makemask<u64>(bits_per_delivery_mode) << (bits_per_int_vector+4)));

    friend std::ostream& operator<<(std::ostream& out, const InterruptionControlRegister& r) {
        return out << fmt::hex(U64C(0))
                   << " pid=" << r.pid
                   << " dm=" << r.dm
                   << " h=" << r.h
                   << " vector=" << r.vector;
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(vector);
        ar & BOOST_SERIALIZATION_NVP(dm);
        ar & BOOST_SERIALIZATION_NVP(h);
        ar & BOOST_SERIALIZATION_NVP(pid);
    }

private:
    u8 vector;
    u8 dm;
    u8 h;
    u32 pid;
};

/***************************************************************************
* control for interrupt to vector
***************************************************************************/
class EventRedirector {
public:
    EventRedirector(void) : vector(0), mask(1) {}

    u64 get(void) const {
        return static_cast<u64>(vector) | (static_cast<u64>(mask) << 15);
    }

    void set(u64 value) {
        vector = value & 255;
        mask = (value >> 15) & 1;
    }

    Result set(const GeneralRegister& value) {
        set(value.base());
        return Result::ok();
    }

    void reset() {
        mask = 1;
        vector = 0;
    }

    friend std::ostream& operator<<(std::ostream& out, const EventRedirector& rr) {
        return out << fmt::hex(rr.get())
                   << " vector=" << +rr.vector
                   << " mask=" << +rr.mask;
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(vector);
        ar & BOOST_SERIALIZATION_NVP(mask);
    }

private:
    u8 vector{};
    u8 mask{};
};

/***************************************************************************
* control for local-pin interrupts
***************************************************************************/
class LocalPinRedirector {
public:
    LocalPinRedirector(void) : vector(0), mask(1) {}
    u64 get(void) const {
        return static_cast<u64>(vector) | (static_cast<u64>(mask) << 15);
    }
    void set(u64 value) {
        vector = value & 255;
        mask = (value >> 15) & 1;
    }

    Result set(const GeneralRegister& value) {
        set(value.base());
        return Result::ok();
    }

    void reset() {
        mask = 1;
        vector = 0;
    }

    friend std::ostream& operator<<(std::ostream& out, const LocalPinRedirector& rr) {
        return out << fmt::hex(rr.get())
                   << " vector=" << +rr.vector
                   << " mask=" << +rr.mask;
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(vector);
        ar & BOOST_SERIALIZATION_NVP(mask);
        ar & BOOST_SERIALIZATION_NVP(trigger_mode);
        ar & BOOST_SERIALIZATION_NVP(delivery_mode);
        ar & BOOST_SERIALIZATION_NVP(pin_polarity);
    }

private:
    u8 vector{};
    u8 mask{};
    u8 trigger_mode{};
    u8 delivery_mode{};
    u8 pin_polarity{};
};

class InterruptPriority {
public:
    u64 get(void) const { return value; }
    void set(u8 v) { value = v; }

    Result set(const GeneralRegister& v) {
        const u128 x = v.scalar<u128>();
        if (unlikely((x & util::makemask<u128>(bits_per_int_vector)) != x)) {
            LOG_ERROR(LOG_EXCEPTION) << "invalid interrupt priority value: " << fmt::hex(x);
            return Result::invalid_parameter;
        }
        value = static_cast<u8>(x);
        return Result::ok();
    }

    Result dump(std::ostream& out) const {
        out << fmt::hex(get()) << " vector=" << +value;
        return Result::ok();
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(value);
    }

private:
    u8 value{};
};


class InterruptPriorityClass {
public:
    u64 get(void) const { return value; }
    void set(u8 v) { value = v; }

    Result set(const GeneralRegister& v) {
        const u128 x = v.scalar<u128>();
        if (unlikely((x & util::makemask<u128>(bits_per_priority_class)) != x)) {
            LOG_ERROR(LOG_EXCEPTION) << "invalid interrupt priority class: " << fmt::hex(x);
            return Result::invalid_parameter;
        }
        value = static_cast<u8>(x);
        return Result::ok();
    }

    Result dump(std::ostream& out) const {
        out << fmt::hex(get()) << " class=" << +value;
        return Result::ok();
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(value);
    }

private:
    u8 value{};
};

/***************************************************************************
* main PIC class
***************************************************************************/
class ProgrammableInterruptController {
friend class Core;
public:
    void reset(u32 coreid);
    Result post_interrupt(Result vector_index);
    u32 read_vector();
    void EndOfInterrupt(u64 value);
    bool IsInterruptRequest(void) const { return m_IsInterruptRequest; }

    template<typename Archive> void serialize(Archive & ar, const unsigned int version);

private:
    static const u32 map_size = (1 << bits_per_int_vector) / 64;

private:
    u32 status{};
    u32 ipi{};
    u32 self{};

    EventRedirector local_cmci;
    EventRedirector local_timer;
    EventRedirector local_thermal;
    EventRedirector local_pmi;
    EventRedirector local_error;
    LocalPinRedirector local_lint0;
    LocalPinRedirector local_lint1;

    std::array<std::atomic<u64>, 4> irr; // 256 bit interrupt requests registers (pending interrupts)
                                         // possible writes from different threads
    std::array<u64, 4> in_service; // 256 bit interrupt serviced registers (acknowledged interrupts)
    std::array<u64, 4> trigger_mode;

    FixedAddress<bits_per_processor_id, u32, util::makemask<u128>(bits_per_processor_id)> lid; // processor identification

    InterruptPriority priority;
    InterruptPriorityClass priority_class;

    bool m_IsInterruptRequest{};
    std::mutex lock;
};

template<typename Archive>
void ProgrammableInterruptController::serialize(Archive& ar, const unsigned int UNUSED(version))
{
    ar & BOOST_SERIALIZATION_NVP(local_cmci);
    ar & BOOST_SERIALIZATION_NVP(local_timer);
    ar & BOOST_SERIALIZATION_NVP(local_thermal);
    ar & BOOST_SERIALIZATION_NVP(local_pmi);
    ar & BOOST_SERIALIZATION_NVP(local_error);
    ar & BOOST_SERIALIZATION_NVP(local_lint0);
    ar & BOOST_SERIALIZATION_NVP(local_lint1);

    // ar & BOOST_SERIALIZATION_NVP(irr);
    for (auto& x : irr) {
        auto value = x.load();
        ar & value;
        x.store(value);
    }

    ar & BOOST_SERIALIZATION_NVP(in_service);
    ar & BOOST_SERIALIZATION_NVP(trigger_mode);
    ar & BOOST_SERIALIZATION_NVP(lid);
    ar & BOOST_SERIALIZATION_NVP(priority);
    ar & BOOST_SERIALIZATION_NVP(priority_class);

    ar & BOOST_SERIALIZATION_NVP(m_IsInterruptRequest);
}

} // namespace postrisc
