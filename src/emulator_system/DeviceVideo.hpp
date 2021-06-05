#pragma once

#include "emulator/Device.hpp"

namespace postrisc {

/***********************************************************************
* the video device config space
************************************************************************/
class VideoConfigSpace {
public:
    VideoConfigSpace();
    void dump(const DumpFormatter& out) const;

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(header);
        ar & BOOST_SERIALIZATION_NVP(width);
        ar & BOOST_SERIALIZATION_NVP(height);
        ar & BOOST_SERIALIZATION_NVP(clear);
        ar & BOOST_SERIALIZATION_NVP(redraw);
    }

public:
    ConfigSpaceHeader       header;
    u32                     width = 0;
    u32                     height = 0;
    u32                     clear = 0;
    u32                     redraw = 0;
    u32                     foreground_color = 0;
    u32                     background_color = 0;
    u32                     character_pos_x = 0;
    u32                     character_pos_y = 0;
    u32                     character_value = 0;
    u32                     pad = 0;
    space_filler<u64, 11>   reserved;
};

static_assert(sizeof(VideoConfigSpace) <= DEVICE_CONFIG_SPACE_SIZE);
static_assert(std::is_standard_layout<VideoConfigSpace>::value);

/***********************************************************************
* the video device
************************************************************************/
class DeviceVideo final : public Device {
public:
    explicit DeviceVideo(void);
    explicit DeviceVideo(const std::string& name_, size_t width, size_t height);
    ~DeviceVideo(void) override;

    template<typename TYPE> Result read_type(const DeviceOffset device_offset, TYPE& data) const {
        LOG_DEBUG(LOG_PLATFORM) << "address=" << device_offset;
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

    Result read(const DeviceOffset offset, size_t len, void *bytes) const override;

    template<typename TYPE> Result write_type(const DeviceOffset device_offset, TYPE data) {
        LOG_DEBUG(LOG_PLATFORM) << "offset=" << device_offset;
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

    Result write(const DeviceOffset address, size_t len, const void* bytes) override;
    Result read_config(const DeviceOffset addr, size_t len, void *bytes) const override;
    Result write_config(const DeviceOffset addr, size_t len, const void *bytes) override;
    Result complex_operation(const DeviceOffset addr, size_t len, MemoryOperation& op) override;

    u64 size(void) const override { return m_Data.size(); }
    u64 config_size(void) const override { return sizeof(config); }

    void dump_mapping(const PhysMemoryMapping& mapping, const DumpFormatter& out) const override;
    void dump_config(const PhysAddress pa, const DumpFormatter& out) const override {
        dump_config_raw(pa, reinterpret_cast<const std::byte*>(&config), sizeof(config), out);
    }
    void dump_statistic(const DumpFormatter& out) const override;

    size_t width(void) const { return m_Width; }
    size_t height(void) const { return m_Height; }
    const std::byte *data(void) const { return m_Data.data(); }
    void CheckRedraw(size_t &width, size_t &height);

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_BASE_OBJECT_NVP(Device);
        ar & BOOST_SERIALIZATION_NVP(m_Width);
        ar & BOOST_SERIALIZATION_NVP(m_Height);
        ar & BOOST_SERIALIZATION_NVP(m_Data);
    }

private:
    void clear(u32 color);
    void redraw(void);

private:
    size_t                   m_Width{};
    size_t                   m_Height{};
    std::vector<std::byte>   m_Data;
    std::atomic<u32>         m_Redraw;
    VideoConfigSpace         config;
};

} // namespace postrisc
