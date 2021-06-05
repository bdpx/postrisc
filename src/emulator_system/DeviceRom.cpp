#include "util/common.hpp"
#include "DeviceRom.hpp"
#include "PhysMemoryMapping.hpp"

namespace postrisc {

RomConfigSpace::RomConfigSpace()
    : header(0x0013, sizeof(RomConfigSpace))
{
}

void
RomConfigSpace::dump(const DumpFormatter& out) const
{
    header.dump(out);
}

DeviceRom::DeviceRom(void)
    : Device(""), m_data()
{
    m_data.resize(util::roundup_pow2(m_data.size(), Device::minimal_size_alignment), std::byte{0xff});
    m_config.size = m_data.size();
}

DeviceRom::DeviceRom(const std::string& name_, const std::vector<std::byte>& _data)
    : Device(name_), m_data(_data)
{
    m_data.resize(util::roundup_pow2(m_data.size(), Device::minimal_size_alignment), std::byte{0xff});
    m_config.size = m_data.size();
}

DeviceRom::~DeviceRom()
{
}

void DeviceRom::dump_mapping(const PhysMemoryMapping& mapping, const DumpFormatter& out) const
{
    Device::dump_mapping(mapping, out);
    mapping.dump(m_data.data(), m_data.size(), out);
}

void DeviceRom::dump_statistic(const DumpFormatter& out) const
{
    out << "rom" << fmt::endl;
    Device::dump_statistic(out);
    m_config.dump(out);
}

Result DeviceRom::read(const DeviceOffset device_offset, size_t len, void *bytes) const
{
    const u64 offset = device_offset.get_offset();
    if (unlikely(offset + len > m_data.size())) {
        LOG_ERROR(LOG_PLATFORM)
            << "invalid read: " << device_offset
            << " size=" << len;

        return Result::device_error;
    }

    memcpy(bytes, &m_data[offset], len);
    return Result::ok();
}

Result DeviceRom::write(const DeviceOffset device_offset, size_t len, const void *UNUSED(bytes))
{
    LOG_WARNING(LOG_PLATFORM)
        << "write: " << device_offset
        << " size=" << len;

    return Result::ok();
}

Result DeviceRom::complex_operation(const DeviceOffset device_offset, size_t len, MemoryOperation& UNUSED(op))
{
    LOG_ERROR(LOG_PLATFORM) << "offset=" << device_offset
                            << " len=" << len;
    return Result::device_error;
}

Result DeviceRom::read_config(const DeviceOffset device_offset, size_t len, void *bytes) const
{
    return read_config_raw(device_offset, &m_config, sizeof(m_config), len, bytes);
}

Result DeviceRom::write_config(const DeviceOffset device_offset, size_t len, const void *bytes)
{
    // TODO
    LOG_ERROR(LOG_PLATFORM) << "invalid: " << device_offset << ' ' << len;
    return write_config_raw(device_offset, &m_config, sizeof(m_config), len, bytes);
}

} // namespace postrisc
