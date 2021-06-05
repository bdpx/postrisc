#pragma once

namespace postrisc {

template<size_t LINESIZE>
class alignas(16) InstructionCacheLine {
public:
    const Bundle& GetBundle(u64 ip) const { return data[(ip / sizeof(Bundle)) % data.size()]; }

    template<typename Archive> void serialize(Archive & ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(data);
    }

private:
    std::array<Bundle, LINESIZE / sizeof(Bundle)> data;
};

} // namespace postrisc
