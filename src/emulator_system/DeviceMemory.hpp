#pragma once

#include "emulator/Device.hpp"

namespace postrisc {

/***********************************************************************
* the memory device config space
************************************************************************/
class MemoryConfigSpace {
public:
    MemoryConfigSpace();
    void dump(const DumpFormatter& out) const;

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(header);
        ar & BOOST_SERIALIZATION_NVP(size);
    }

public:
    ConfigSpaceHeader       header;
    u64                     size = 0;
    space_filler<u64, 23>   reserved;
};

static_assert(sizeof(MemoryConfigSpace) <= DEVICE_CONFIG_SPACE_SIZE);
static_assert(std::is_standard_layout<MemoryConfigSpace>::value);


/***********************************************************************
* the memory device
************************************************************************/
template<typename T>
using
aligned_vector = std::vector<T, boost::alignment::aligned_allocator<T, 64 * 1024>>;

class DeviceMemory final : public Device {
public:
    explicit DeviceMemory(void);
    explicit DeviceMemory(const std::string& name_, size_t size);
    ~DeviceMemory() override;

    STANDARD_DEVICE_INTERFACE

    size_t ComputeAllocatedSize(void) const;
    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_BASE_OBJECT_NVP(Device);
        ar & BOOST_SERIALIZATION_NVP(m_Data);
    }

private:
    void Init(u64 size);

private:
    aligned_vector<std::byte>  m_Data;
    MemoryConfigSpace          config;
};

} // namespace postrisc
