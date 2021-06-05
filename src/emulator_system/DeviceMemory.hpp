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
class DeviceMemory final : public Device {
public:
    explicit DeviceMemory(void);
    explicit DeviceMemory(const std::string& name_, size_t size);
    ~DeviceMemory() override;

    template<typename TYPE> Result read_type(const DeviceOffset device_offset, TYPE& data) const {
        LOG_DEBUG(LOG_PLATFORM) << "device_offset=" << device_offset;
        const u64 offset = device_offset.get_offset();
        assert(offset + sizeof(TYPE) <= m_Data.size());
        const TYPE *host_address = reinterpret_cast<const TYPE *>(&m_Data[offset]);
        data = *host_address;
        return Result::ok();
    }

    Result read(const DeviceOffset offset, u8& value) const override { return read_type(offset, value); }
    Result read(const DeviceOffset offset, u16& value) const override { return read_type(offset, value); }
    Result read(const DeviceOffset offset, u32& value) const override { return read_type(offset, value); }
    Result read(const DeviceOffset offset, u64& value) const override { return read_type(offset, value); }
    Result read(const DeviceOffset offset, u128& value) const override { return read_type(offset, value); }

    template<typename TYPE> Result write_type(const DeviceOffset device_offset, TYPE data) {
        LOG_DEBUG(LOG_PLATFORM) << "device_offset=" << device_offset;
        const u64 offset = device_offset.get_offset();
        assert(offset + sizeof(TYPE) <= m_Data.size());
        TYPE *host_address = reinterpret_cast<TYPE *>(&m_Data[offset]);
        *host_address = data;
        return Result::ok();
    }

    Result write(const DeviceOffset offset, u8 value) override { return write_type(offset, value); }
    Result write(const DeviceOffset offset, u16 value) override { return write_type(offset, value); }
    Result write(const DeviceOffset offset, u32 value) override { return write_type(offset, value); }
    Result write(const DeviceOffset offset, u64 value) override { return write_type(offset, value); }
    Result write(const DeviceOffset offset, u128 value) override { return write_type(offset, value); }

    Result read(const DeviceOffset address, size_t len, void *bytes) const override;
    Result write(const DeviceOffset address, size_t len, const void* bytes) override;
    Result read_config(const DeviceOffset addr, size_t len, void *bytes) const override;
    Result write_config(const DeviceOffset addr, size_t len, const void *bytes) override;
    Result complex_operation(const DeviceOffset addr, size_t len, MemoryOperation& op) override;

    u64 size(void) const override { return m_Data.size(); }
    u64 config_size(void) const override { return sizeof(config); }

    void dump_mapping(const PhysMemoryMapping& mapping, const DumpFormatter& out) const override;
    void dump_config(const PhysAddress pa, const DumpFormatter& out) const override {
        dump_config_raw(pa, reinterpret_cast<const std::byte *>(&config), sizeof(config), out);
    }

    void dump_statistic(const DumpFormatter& out) const override;

    size_t ComputeAllocatedSize(void) const;
    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_BASE_OBJECT_NVP(Device);
        ar & BOOST_SERIALIZATION_NVP(m_Data);
    }

private:
    void Init(u64 size);

private:
    std::vector<std::byte, boost::alignment::aligned_allocator<std::byte, 64 * 1024>> m_Data;
    MemoryConfigSpace config;
};

} // namespace postrisc
