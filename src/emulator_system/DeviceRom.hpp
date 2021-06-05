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
    u64                     size{};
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

    template<typename TYPE> Result read_type(const DeviceOffset device_offset, TYPE& data) const {
        LOG_DEBUG(LOG_PLATFORM) << "device_offset=" << device_offset;
        const u64 offset = device_offset.get_offset();
        assert(offset + sizeof(TYPE) <= m_data.size());
        const TYPE *host_address = reinterpret_cast<const TYPE *>(&m_data[offset]);
        data = *host_address;
        return Result::ok();
    }

    Result read(const DeviceOffset offset, u8& value) const override { return read_type(offset, value); }
    Result read(const DeviceOffset offset, u16& value) const override { return read_type(offset, value); }
    Result read(const DeviceOffset offset, u32& value) const override { return read_type(offset, value); }
    Result read(const DeviceOffset offset, u64& value) const override { return read_type(offset, value); }
    Result read(const DeviceOffset offset, u128& value) const override { return read_type(offset, value); }

    Result read(const DeviceOffset offset, size_t len, void *bytes) const override;

    // ROM ignores any writes
    Result write_type(const DeviceOffset device_offset) {
        LOG_WARNING(LOG_PLATFORM) << "device_offset=" << device_offset;
        return Result::ok();
    }

    Result write(const DeviceOffset offset, u8 UNUSED(value)) override { return write_type(offset); }
    Result write(const DeviceOffset offset, u16 UNUSED(value)) override { return write_type(offset); }
    Result write(const DeviceOffset offset, u32 UNUSED(value)) override { return write_type(offset); }
    Result write(const DeviceOffset offset, u64 UNUSED(value)) override { return write_type(offset); }
    Result write(const DeviceOffset offset, u128 UNUSED(value)) override { return write_type(offset); }

    Result write(const DeviceOffset address, size_t len, const void* bytes) override;
    Result read_config(const DeviceOffset addr, size_t len, void *bytes) const override;
    Result write_config(const DeviceOffset addr, size_t len, const void *bytes) override;
    Result complex_operation(const DeviceOffset addr, size_t len, MemoryOperation& op) override;

    u64 size(void) const override { return m_data.size(); }
    u64 config_size(void) const override { return sizeof(m_config); }

    void dump_mapping(const PhysMemoryMapping& mapping, const DumpFormatter& out) const override;
    void dump_config(const PhysAddress pa, const DumpFormatter& out) const override {
        dump_config_raw(pa, reinterpret_cast<const std::byte*>(&m_config), sizeof(m_config), out);
    }
    void dump_statistic(const DumpFormatter& out) const override;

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
