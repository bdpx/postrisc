#pragma once

#include "util/common.hpp"
#include "disassembler/Decoder.hpp"

namespace postrisc {

/***************************************************************************
* flags for disassembling mods
***************************************************************************/
enum class [[clang::flag_enum]] DumpFormatterOptions {
    none        = 0,
    html        = 1,
    whole_data  = 2,
};
DEFINE_ENUM_FLAG_OPERATOR_SET(DumpFormatterOptions)

enum [[clang::flag_enum]] dump_page_flags {
    dump_page_mmio       = 0,
    dump_page_memory     = 1,
    dump_page_allocated  = 2,
};
DEFINE_ENUM_FLAG_OPERATOR_SET(dump_page_flags)

class DumpFormatter {
public:
    DumpFormatter(const Decoder& decoder_, std::ostream& out_, DumpFormatterOptions dumpFormatterOptions = DumpFormatterOptions::html)
        : m_dumpFormatterOptions(dumpFormatterOptions), decoder(decoder_), out(out_) {}

    void chapter(std::string_view title) const;
    void start_dump(void) const;
    void finish_dump(void) const;
    void dump_byte(u8 byte) const;
    void dump_utf8(u32 codepoint) const;
    void dump_physical_address_ref(u64 address) const;
    void dump_physical_address(u64 address) const;
    void dump_virtual_address(u64 address) const;
    void start_device(std::string_view name) const;
    void finish_device(std::string_view name) const;
    void start_page(u64 address, dump_page_flags flags) const;
    void finish_page(u64 address) const;
    void start_section(void) const;
    void finish_section(void) const;
    void dump_page(u64 address, const std::byte *base, size_t page_size) const;

    bool is_html(void) const { return (m_dumpFormatterOptions & DumpFormatterOptions::html) != DumpFormatterOptions::none; }
    bool is_whole_data(void) const { return (m_dumpFormatterOptions & DumpFormatterOptions::whole_data) != DumpFormatterOptions::none; }

    template <typename T>
    const DumpFormatter& operator<<(const T &x) const {
        out << x;
        return *this;
    }
    template <typename T>
    const DumpFormatter& operator<<(const T&& x) const {
        out << x;
        return *this;
    }
    // manipulators like std::endl
    const DumpFormatter& operator<<(std::ostream& (*manip)(std::ostream&)) const
    {
        out << manip;
        return *this;
    }

    const Decoder& get_decoder(void) const { return decoder; }
    std::ostream& get_stream(void) const { return out; }

protected:
    DumpFormatterOptions m_dumpFormatterOptions = DumpFormatterOptions::none;
    const Decoder&  decoder;
    std::ostream&   out;
};

} // namespace postrisc
