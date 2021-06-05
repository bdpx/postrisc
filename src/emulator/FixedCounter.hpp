#pragma once

#include "arch/isa.hpp" // for ESpecialRegister
#include "Result.hpp"
#include "GeneralRegister.hpp"

namespace postrisc {

class Core;

class FixedCounter {
public:
    FixedCounter(void) : m_count(0) {}

    void report_event(void) { ++m_count; }
    void report_event(u64 inc) { m_count += inc; }
    u64 get(void) const { return m_count; }
    void set(u64 value) { m_count = value; }
    void reset(void) { m_count = 0; }

    Result get(GeneralRegister& value) const {
        value = get();
        return Result::ok();
    }

    Result set(const GeneralRegister& value) {
        set(value.base());
        return Result::ok();
    }

    friend std::ostream& operator<<(std::ostream& out, const FixedCounter& r) {
        return out << fmt::hex(r.m_count) << ' ' << r.m_count;
    }

    template<ESpecialRegister> Result dump(std::ostream& out, const Core& core) const;

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(m_count);
    }
private:
    u64 m_count = 0;
};

template<u32 nbits, typename TYPE = u64, u128 mask = ~util::makemask<u128>(nbits), TYPE defaultValue = 0>
class FixedAddress {
public:
    FixedAddress(void) : m_value(defaultValue) {}
    explicit FixedAddress(TYPE value) : m_value(value) {}

    TYPE get(void) const { return m_value; }
    void set(TYPE value) { m_value = value; }
    void reset(void) { m_value = defaultValue; }

    Result get(GeneralRegister& value) const {
        value = get();
        return Result::ok();
    }

    Result set(const GeneralRegister& value) {
        const u128 new_value = value.scalar<u128>();
        if (new_value & ~mask) {
           LOG_ERROR(LOG_EXCEPTION) << "Invalid value: " << fmt::hex(new_value);
           return Result::invalid_parameter;
        }
        set(static_cast<TYPE>(new_value));
        return Result::ok();
    }

    friend std::ostream& operator<<(std::ostream& out, const FixedAddress& r) {
        return out << fmt::hex(r.m_value);
    }

    Result dump(std::ostream& out) const {
        out << fmt::hex(m_value);
        return Result::ok();
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(m_value);
    }

private:
    TYPE m_value{};
};

} // namespace postrisc
