#pragma once

#include "Result.hpp"
#include "disassembler/Decoder.hpp"

namespace postrisc {

/***************************************************************************
* typed wrapper for physical address
***************************************************************************/
class PhysAddress {
public:
    explicit PhysAddress(void) : m_address(0) {}
    explicit PhysAddress(u64 address) : m_address(address) {}

    u64 get_address(void) const { return m_address; }
    PhysAddress rounddown_pow2(u64 size) const {
        return PhysAddress(util::rounddown_pow2<u64>(m_address, size));
    }

    friend std::ostream& operator<<(std::ostream& out, const PhysAddress& r) {
        return out << fmt::hex(r.m_address);
    }
    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(m_address);
    }

private:
    u64 m_address;
};

/***************************************************************************
* typed wrapper for virtual address
***************************************************************************/
class VirtAddress {
public:
    explicit VirtAddress(void) : m_address(0) {}
    explicit VirtAddress(u64 address) : m_address(address) {}
    u64 get_address(void) const { return m_address; }
    VirtAddress rounddown_pow2(u64 size) const {
        return VirtAddress(util::rounddown_pow2<u64>(m_address, size));
    }

    friend std::ostream& operator<<(std::ostream& out, const VirtAddress& r) {
        return out << fmt::hex(r.m_address);
    }
    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(m_address);
    }

private:
    u64 m_address;
};

// interface for complex memory operations (not simple read/write)
class MemoryOperation {
public:
    virtual ~MemoryOperation() {};
    virtual Result complex_operation(void *address) = 0;
};

class Core;
class DumpFormatter;

/***************************************************************************
* interface to emulate address space
***************************************************************************/
class AddressSpace
// boost::intrusive_ref_counter<AddressSpace, boost::thread_safe_counter>
{
public:
    AddressSpace(u32 bits_per_page_offset)
        : m_page_bits(bits_per_page_offset)
    {}

    virtual ~AddressSpace(void) {}

    // raw physical interface
    virtual Result phys_read(const PhysAddress pa, u8& value) const = 0;
    virtual Result phys_read(const PhysAddress pa, u16& value) const = 0;
    virtual Result phys_read(const PhysAddress pa, u32& value) const = 0;
    virtual Result phys_read(const PhysAddress pa, u64& value) const = 0;
    virtual Result phys_read(const PhysAddress pa, u128& value) const = 0;
    virtual Result phys_read(const PhysAddress pa, size_t len, void *data) const = 0;

    virtual Result phys_write(const PhysAddress pa, u8 value) = 0;
    virtual Result phys_write(const PhysAddress pa, u16 value) = 0;
    virtual Result phys_write(const PhysAddress pa, u32 value) = 0;
    virtual Result phys_write(const PhysAddress pa, u64 value) = 0;
    virtual Result phys_write(const PhysAddress pa, u128 value) = 0;
    virtual Result phys_write(const PhysAddress pa, size_t len, const void *data) = 0;

    virtual Result phys_complex_operation(const PhysAddress pa, size_t len, MemoryOperation& op) = 0;

    // virt-memmory interface.
    // AddressSpace may be implemented as whole-system or single-app:
    // for the whole-system we need call back per-core TLB,
    // so we pass core parameter to all virt_* functions
    virtual Result virt_fetch_code(Core& core, const VirtAddress va, size_t len, void *data) const = 0;

    virtual Result virt_read(Core& core, const VirtAddress va, u8& value) const = 0;
    virtual Result virt_read(Core& core, const VirtAddress va, u16& value) const = 0;
    virtual Result virt_read(Core& core, const VirtAddress va, u32& value) const = 0;
    virtual Result virt_read(Core& core, const VirtAddress va, u64& value) const = 0;
    virtual Result virt_read(Core& core, const VirtAddress va, u128& value) const = 0;

    virtual Result virt_write(Core& core, const VirtAddress va, u8 value) = 0;
    virtual Result virt_write(Core& core, const VirtAddress va, u16 value) = 0;
    virtual Result virt_write(Core& core, const VirtAddress va, u32 value) = 0;
    virtual Result virt_write(Core& core, const VirtAddress va, u64 value) = 0;
    virtual Result virt_write(Core& core, const VirtAddress va, u128 value) = 0;

    virtual Result virt_read_finalized(Core& core, const VirtAddress va, u32& value) const = 0;
    virtual Result virt_read_finalized(Core& core, const VirtAddress va, u64& value) const = 0;

    virtual Result virt_read_backing_store(Core& core, const VirtAddress va, size_t len, void *data) const = 0;
    virtual Result virt_write_backing_store(Core& core, const VirtAddress va, size_t len, const void *data) = 0;
    virtual Result virt_complex_operation(Core& core, const VirtAddress va, size_t len,
        u64 requested_rights, u64 unexpected_rights, MemoryOperation& op) = 0;
    virtual std::expected<PhysAddress, Result> virt_translate(Core& core, const VirtAddress va) const = 0;
    // TODO: TLB/cache interfaces

    virtual void dump_mapping(const DumpFormatter& out) const = 0;

    virtual int DoSyscall(unsigned UNUSED(code), u64 & UNUSED(result),
                  u64 UNUSED(r1), u64 UNUSED(r2), u64 UNUSED(r3),
                  u64 UNUSED(r4), u64 UNUSED(r5), u64 UNUSED(r6)) { return -1; }

    // helpers for signed types
    Result virt_read(Core& core, const VirtAddress va,   i8& value) const { return virt_read(core, va, reinterpret_cast<u8  &>(value)); }
    Result virt_read(Core& core, const VirtAddress va,  i16& value) const { return virt_read(core, va, reinterpret_cast<u16 &>(value)); }
    Result virt_read(Core& core, const VirtAddress va,  i32& value) const { return virt_read(core, va, reinterpret_cast<u32 &>(value)); }
    Result virt_read(Core& core, const VirtAddress va,  i64& value) const { return virt_read(core, va, reinterpret_cast<u64 &>(value)); }
    Result virt_read(Core& core, const VirtAddress va, i128& value) const { return virt_read(core, va, reinterpret_cast<u128&>(value)); }

    Result virt_write(Core& core, const VirtAddress va,   i8 value) { return virt_write(core, va, static_cast<  u8>(value)); }
    Result virt_write(Core& core, const VirtAddress va,  i16 value) { return virt_write(core, va, static_cast< u16>(value)); }
    Result virt_write(Core& core, const VirtAddress va,  i32 value) { return virt_write(core, va, static_cast< u32>(value)); }
    Result virt_write(Core& core, const VirtAddress va,  i64 value) { return virt_write(core, va, static_cast< u64>(value)); }
    Result virt_write(Core& core, const VirtAddress va, i128 value) { return virt_write(core, va, static_cast<u128>(value)); }

    // misc
    size_t get_page_size(void) const { return U64C(1) << m_page_bits; }
    void set_bits_per_page_offset(u32 bits_per_page_offset) { m_page_bits = bits_per_page_offset; }

    const Decoder& get_decoder(void) const { return m_decoder; }
    Decoder& get_decoder(void) { return m_decoder; }

    u32 get_page_bits(void) const { return m_page_bits; }
    u64 get_page_number(u64 address) const { return address >> m_page_bits; }

private:
    u32 m_page_bits;
    Decoder m_decoder; // for address/names database
};

/***************************************************************************
* various consts
***************************************************************************/
enum {
    bits_per_absolute_address = 60,
};

const u64 PHYS_ADDRESS_MASK = util::makemask<u64>(bits_per_absolute_address);

/***************************************************************************
* const to use with mmu interface (rights)
***************************************************************************/
enum : u64 {
    // low bits (minimal supported 12-bit page offset)
    VM_PAGE_FLAG_VALID                 = U64C(0x0000000000000001),   // translation is valid, page is reserved
    VM_PAGE_FLAG_SUPERPAGE             = U64C(0x0000000000000002),   // stop walking, super-page found
    VM_PAGE_FLAG_PRESENTED             = U64C(0x0000000000000004),   // page is committed
    VM_PAGE_FLAG_ACCESS                = U64C(0x0000000000000008),   // some access occurs
    VM_PAGE_FLAG_DIRTY                 = U64C(0x0000000000000010),   // writes occurs
    VM_PAGE_FLAG_GLOBAL                = U64C(0x0000000000000020),   // global page (not flushed on context switch)
    // rights
    VM_PAGE_RIGHT_READ                 = U64C(0x0000000000000040),   // can read data
    VM_PAGE_RIGHT_WRITE                = U64C(0x0000000000000080),   // can write data
    VM_PAGE_RIGHT_EXECUTE              = U64C(0x0000000000000100),   // can execute code
    VM_PAGE_RIGHT_BACKING_STORE        = U64C(0x0000000000000200),   // can backstore registers
    VM_PAGE_RIGHT_FINAL                = U64C(0x0000000000000400),   // finalized page (not changed protection)
    VM_PAGE_RIGHT_PROMOTE              = U64C(0x0000000000000800),   // kernel rights promotion

    // high bits (in unimplemented physical address bits)
    VM_PAGE_ATTRIBUTE_CACHEABLE        = U64C(0x1000000000000000),   // enable caching
    VM_PAGE_ATTRIBUTE_WRITE_COALESCING = U64C(0x2000000000000000),   // enable write combining
    VM_PAGE_ATTRIBUTE_WRITE_THROUGH    = U64C(0x4000000000000000),   // write mode
    VM_PAGE_ATTRIBUTE_RESIDENT         = U64C(0x8000000000000000),   // reserved

    VM_PAGE_RIGHT_MASK =
          VM_PAGE_RIGHT_READ
        | VM_PAGE_RIGHT_WRITE
        | VM_PAGE_RIGHT_EXECUTE
        | VM_PAGE_RIGHT_BACKING_STORE
        | VM_PAGE_RIGHT_FINAL
        | VM_PAGE_RIGHT_PROMOTE,

    VM_PAGE_RIGHT_NONE = U64C(0x0),

    VM_PAGE_ATTRIBUTES_MASK =
          VM_PAGE_ATTRIBUTE_CACHEABLE
        | VM_PAGE_ATTRIBUTE_WRITE_COALESCING
        | VM_PAGE_ATTRIBUTE_WRITE_THROUGH
        | VM_PAGE_ATTRIBUTE_RESIDENT,

    VM_PAGE_FLAGS_ALL =
          VM_PAGE_FLAG_VALID
        | VM_PAGE_FLAG_SUPERPAGE
        | VM_PAGE_FLAG_ACCESS
        | VM_PAGE_FLAG_DIRTY
        | VM_PAGE_FLAG_GLOBAL
        | VM_PAGE_FLAG_PRESENTED
        | VM_PAGE_RIGHT_MASK
        | VM_PAGE_ATTRIBUTES_MASK,

    VM_PAGE_PHYS_ADDRESS_MASK = PHYS_ADDRESS_MASK & ~VM_PAGE_FLAGS_ALL,  // U64C(0x0fffffffffffc000)
};

} // namespace postrisc
