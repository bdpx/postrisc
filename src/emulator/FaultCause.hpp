#pragma once

#include "Result.hpp"
#include "GeneralRegister.hpp"

namespace postrisc {

/***************************************************************************
* cause
***************************************************************************/
class FaultCause {
public:
    void set(u64 temp) {
        x = (temp >> 0) & 1;
        w = (temp >> 1) & 1;
        r = (temp >> 2) & 1;
        a = (temp >> 3) & 1;
        n = (temp >> 4) & 1;
        d = (temp >> 5) & 1;
        rs = (temp >> 6) & 1;
        ei = (temp >> 7) & util::makemask<u64>(bits_per_slot_num);
        code = (temp >> 32) & util::makemask<u64>(bits_per_call);
    }

    Result set(GeneralRegister value) {
        set(value.base());
        return Result::ok();
    }

    u64 get_as_imm(void) const {
        return (static_cast<u64>(x) << 0)
             | (static_cast<u64>(w) << 1)
             | (static_cast<u64>(r) << 2)
             | (static_cast<u64>(a) << 3)
             | (static_cast<u64>(n) << 4)
             | (static_cast<u64>(d) << 5)
             | (static_cast<u64>(rs) << 6)
             | (static_cast<u64>(ei) << 7)
             | (static_cast<u64>(code) << 32);
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        u64 temp = get_as_imm();
        ar & BOOST_SERIALIZATION_NVP(temp);
        if (Archive::is_loading::value) {
            set(temp);
        }
    }

    friend std::ostream& operator<<(std::ostream& out, const FaultCause& cause) {
        return out
        << fmt::hex(cause.get_as_imm())
        << " x=" << cause.x
        << " w=" << cause.w
        << " r=" << cause.r
        << " a=" << cause.a
        << " n=" << cause.n
        << " d=" << cause.d
        << " ei=" << cause.ei
        << " code=" << cause.code;
    }

public:
    u32 x   : 1; // execution
    u32 w   : 1; // write
    u32 r   : 1; // read
    u32 a   : 1; // access
    u32 n   : 1; // n
    u32 d   : 1; // dirty
    u32 rs  : 1; // register stack access
    u32 ei  : bits_per_slot_num;     // excepting instruction slot
    u32 code;
};

} // namespace postrisc
