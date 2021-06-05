#include "util/common.hpp"
#include "emulator/Result.hpp"
#include "DeviceMemory.hpp"
#include "PhysMemoryMapping.hpp"

namespace postrisc {

MemoryConfigSpace::MemoryConfigSpace()
    : header(0x0014, sizeof(MemoryConfigSpace))
{
}

void
MemoryConfigSpace::dump(const DumpFormatter& out) const
{
    header.dump(out);
}

DeviceMemory::DeviceMemory(void)
    : Device("")
{
    Init(Device::minimal_size_alignment);
    config.size = m_Data.size();
}

DeviceMemory::DeviceMemory(const std::string& name_, size_t size)
    : Device(name_)
{
    Init(util::roundup_pow2(size, Device::minimal_size_alignment));
    config.size = m_Data.size();
}

DeviceMemory::~DeviceMemory()
{
}

Result DeviceMemory::read(const DeviceOffset device_offset, size_t len, void* bytes) const
{
    LOG_DEBUG(LOG_PLATFORM) << "device_offset=" << device_offset << "len=" << len;
    const u64 offset = device_offset.get_offset();
    assert(offset + len <= m_Data.size());
    const std::byte *host_address = &m_Data[offset];
    LOG_DEBUG(LOG_PLATFORM) << "host_address=" << fmt::hex(host_address);
    memcpy(bytes, host_address, len);
    return Result::ok();
}

Result DeviceMemory::write(const DeviceOffset device_offset, size_t len, const void* bytes)
{
    LOG_DEBUG(LOG_PLATFORM) << "device_offset=" << device_offset << "len=" << len;
    const u64 offset = device_offset.get_offset();
    assert(offset + len <= m_Data.size());
    std::byte *host_address = &m_Data[offset];
    LOG_DEBUG(LOG_PLATFORM) << "host_address=" << fmt::hex(host_address);
    memcpy(host_address, bytes, len);
    return Result::ok();
}

Result DeviceMemory::complex_operation(const DeviceOffset device_offset, size_t len, MemoryOperation& op)
{
    LOG_DEBUG(LOG_PLATFORM) << "device_offset=" << device_offset << ' ' << len;
    const u64 offset = device_offset.get_offset();
    assert(offset + len <= m_Data.size());
    std::byte *host_address = &m_Data[offset];
    LOG_DEBUG(LOG_PLATFORM) << "host_address=" << fmt::hex(host_address);
    return op.complex_operation(host_address);
}

Result DeviceMemory::read_config(const DeviceOffset device_offset, size_t len, void *bytes) const
{
    return read_config_raw(device_offset, &config, sizeof(config), len, bytes);
}

Result DeviceMemory::write_config(const DeviceOffset device_offset, size_t len, const void *bytes)
{
    LOG_ERROR(LOG_PLATFORM) << "invalid: " << device_offset << ' ' << len;
    return write_config_raw(device_offset, &config, sizeof(config), len, bytes);
}

void DeviceMemory::dump_mapping(const PhysMemoryMapping& mapping, const DumpFormatter& out) const
{
    Device::dump_mapping(mapping, out);
    mapping.dump(m_Data.data(), m_Data.size(), out);
}

void DeviceMemory::dump_statistic(const DumpFormatter& out) const
{
    out << "memory: " << m_Data.size() << " bytes" << fmt::endl;
    Device::dump_statistic(out);
    config.dump(out);
}

void DeviceMemory::Init(u64 size)
{
    m_Data.assign(size, std::byte{0});
}

} // namespace postrisc
