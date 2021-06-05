#pragma once

#include "emulator/Device.hpp"

namespace postrisc {

/***********************************************************************
* the rom device config space
************************************************************************/
class RomConfigSpace {
public:
    RomConfigSpace();
    void dump(const DumpFormatter& out) const;

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(header);
        ar & BOOST_SERIALIZATION_NVP(size);
    }

public:
    ConfigSpaceHeader       header;
    u64                     size = 0;
    space_filler<u64, 15>   reserved;
};

static_assert(sizeof(RomConfigSpace) <= DEVICE_CONFIG_SPACE_SIZE);
static_assert(std::is_standard_layout<RomConfigSpace>::value);


/***********************************************************************
* the rom device
************************************************************************/
class DeviceRom final : public Device {
public:
    explicit DeviceRom(void);
    explicit DeviceRom(const std::string& name_, const std::vector<std::byte>& data);
    ~DeviceRom(void) override;

    STANDARD_DEVICE_INTERFACE

    const std::vector<std::byte>& contents(void) { return m_data; }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_BASE_OBJECT_NVP(Device);
        ar & BOOST_SERIALIZATION_NVP(m_data);
    }

private:
    std::vector<std::byte>  m_data;
    RomConfigSpace          m_config;
};

} // namespace postrisc
