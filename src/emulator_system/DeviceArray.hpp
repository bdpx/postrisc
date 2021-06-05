#pragma once

#include "emulator/Device.hpp"

namespace postrisc {

class TargetSystem;

/***********************************************************************
* the special device array device config space
************************************************************************/
class DeviceArrayConfigSpace {
public:
    explicit DeviceArrayConfigSpace(u32 max_config_space_size);
    void dump(const DumpFormatter& out) const;

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(header);
        ar & BOOST_SERIALIZATION_NVP(pci_did);
        ar & BOOST_SERIALIZATION_NVP(pci_cmd);
    }

public:
    ConfigSpaceHeader      header;
    u64                    pci_did = 0;
    u64                    pci_cmd = 0;
    u64                    device_array_address = 0;
    u64                    device_array_len = 0;
    u32                    max_size;
    u32                    pad = 0;
    space_filler<u64, 32 + 3> reserved;
};

static_assert(sizeof(DeviceArrayConfigSpace) <= DEVICE_CONFIG_SPACE_SIZE);
static_assert(std::is_standard_layout<DeviceArrayConfigSpace>::value);


/********************************************************************
* special device to control another devices in the system
* similar to PCI-Express memory-mapped config space (PCIE ECAM)
* 4KiB config space per device is available
********************************************************************/
class DeviceArray final : public Device {
public:
    DeviceArray(void);
    explicit DeviceArray(const std::string& name_, u32 max_config_space_size);
    ~DeviceArray() override;

    Result read(const DeviceOffset offset, u8& value) const override { return read(offset, sizeof(value), &value); }
    Result read(const DeviceOffset offset, u16& value) const override { return read(offset, sizeof(value), &value); }
    Result read(const DeviceOffset offset, u32& value) const override { return read(offset, sizeof(value), &value); }
    Result read(const DeviceOffset offset, u64& value) const override { return read(offset, sizeof(value), &value); }
    Result read(const DeviceOffset offset, u128& value) const override { return read(offset, sizeof(value), &value); }

    Result read(const DeviceOffset offset, size_t len, void *bytes) const override;

    Result write(const DeviceOffset offset, u8 value) override { return write(offset, sizeof(value), &value); }
    Result write(const DeviceOffset offset, u16 value) override { return write(offset, sizeof(value), &value); }
    Result write(const DeviceOffset offset, u32 value) override { return write(offset, sizeof(value), &value); }
    Result write(const DeviceOffset offset, u64 value) override { return write(offset, sizeof(value), &value); }
    Result write(const DeviceOffset offset, u128 value) override { return write(offset, sizeof(value), &value); }

    Result write(const DeviceOffset offset, size_t len, const void* bytes) override;
    Result read_config(const DeviceOffset addr, size_t len, void *bytes) const override;
    Result write_config(const DeviceOffset addr, size_t len, const void *bytes) override;
    Result complex_operation(const DeviceOffset addr, size_t len, MemoryOperation& op) override;

    u64 size(void) const override { return (1 + m_Devices.size()) * m_max_config_space_size; } // +1 for DeviceArray itself as the first device in device array
    u64 config_size(void) const override { return sizeof(config); }

    void dump_mapping(const PhysMemoryMapping& mapping, const DumpFormatter& out) const override;
    void dump_config(const PhysAddress pa, const DumpFormatter& out) const override {
        dump_config_raw(pa, reinterpret_cast<const std::byte*>(&config), sizeof(config), out);
    }
    void dump_statistic(const DumpFormatter& out) const override;

    void map(const PhysAddress address);
    Core *get_bootstrap_core(void) override;
    void FlushTranslationBuffer(void);
    void FlushTranslationBuffer(u64 address);

    Result broadcast_interrupt(Result vector) const;
    void activate_execution(TargetSystem& targetSystem) const;
    Result add_device(boost::intrusive_ptr<Device> device);

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_BASE_OBJECT_NVP(Device);
        ar & BOOST_SERIALIZATION_NVP(m_Devices);
    }

private:
    u32                                         m_max_config_space_size;
    std::vector<boost::intrusive_ptr<Device>>   m_Devices;
    DeviceArrayConfigSpace                      config;
};

} // namespace postrisc
