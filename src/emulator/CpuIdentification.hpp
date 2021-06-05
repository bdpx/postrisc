#pragma once

#include "DumpFormatter.hpp"

namespace postrisc {

class Cpuid_CacheInfo {
public:
    explicit Cpuid_CacheInfo(u32 _rowsize, u32 _associativity, u32 _size)
        : rowsize(_rowsize)
        , size(_size)
        , associativity(_associativity)
    {}

    u64 get(void) const {
        return (static_cast<u64>(rowsize)       <<  0)
             | (static_cast<u64>(associativity) <<  8)
             | (static_cast<u64>(size)          << 16);
    }


    friend std::ostream& operator<<(std::ostream& out, const Cpuid_CacheInfo& r) {
        return out << fmt::hex(r.get())
            << " rowsize=" << r.rowsize
            << " assoc=" << r.associativity
            << " size=" << r.size;
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(rowsize);
        ar & BOOST_SERIALIZATION_NVP(size);
        ar & BOOST_SERIALIZATION_NVP(associativity);
    }

private:
    u32 rowsize;
    u32 size;
    u32 associativity;
};

class Cpuid_TLB {
public:
    explicit Cpuid_TLB(u32 _size) : size(_size) {}

    u64 get(void) const { return size; }

    friend std::ostream& operator<<(std::ostream& out, const Cpuid_TLB& r) {
        return out << fmt::hex(r.get()) << " size=" << r.size;
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(size);
    }

private:
    u32 size;
};

} // namespace postrisc
