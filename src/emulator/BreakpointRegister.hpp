#pragma once

#include "Result.hpp"
#include "GeneralRegister.hpp"

/***************************************************************************
* data breakpoint register
***************************************************************************/

namespace postrisc {

class DataBreakpointRegister {
public:
    DataBreakpointRegister(void) : address(0), mask(0) {}

    GeneralRegister get(void) const {
        return GeneralRegister(address, mask);
    }

    Result set(GeneralRegister value) {
        address = value.high();
        mask = value.low();
        return Result::ok();
    }

    void reset(void) {
        address = 0;
        mask = 0;
    }

    friend std::ostream& operator<<(std::ostream& out, const DataBreakpointRegister& r)
    {
        return out << fmt::hex(r.address) << '_' << fmt::hex(r.mask);
    }

    template<u32 number> Result dump(std::ostream& out) const {
        out << *this;
        return Result::ok();
    }

    template<typename Archive> void serialize(Archive & ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(address);
        ar & BOOST_SERIALIZATION_NVP(mask);
    }

private:
    u64 address;
    u64 mask;
};

/***************************************************************************
* instruction breakpoint register
***************************************************************************/
class InstructionBreakpointRegister {
public:
    InstructionBreakpointRegister(void) : address(0), mask(0) {}

    GeneralRegister get(void) const {
        return GeneralRegister(address, mask);
    }

    Result set(GeneralRegister value) {
        address = value.high();
        mask = value.low();
        return Result::ok();
    }

    void reset(void) {
       address = 0;
       mask = 0;
    }

    friend std::ostream& operator<<(std::ostream& out, const InstructionBreakpointRegister& r)
    {
        return out << fmt::hex(r.address) << '_' << fmt::hex(r.mask);
    }

    template<u32 number> Result dump(std::ostream& out) const {
        out << *this;
        return Result::ok();
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(address);
        ar & BOOST_SERIALIZATION_NVP(mask);
    }

private:
    u64 address;
    u64 mask;
};

} // namespace postrisc
