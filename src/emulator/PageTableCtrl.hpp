#pragma once

#include "AddressSpace.hpp"

namespace postrisc {

class PageTableCtrl {
public:
    explicit PageTableCtrl(void) { }

    u64 get(void) const {
        return (m_Valid ? 1U : 0U)
            | (static_cast<u64>(m_NumberOfPagingLevels) << 1)
            | (static_cast<u64>(m_BitsPerPageOffset)    << 5)
            | m_RootPageAddress.get_address();
    }

    Result set(u64 value) {
        m_Valid                = (value >> 0) & 1U;
        m_NumberOfPagingLevels = (value >> 1) & util::makemask<u64>(4);
        m_BitsPerPageOffset    = (value >> 5) & util::makemask<u64>(4);
        m_RootPageAddress      = PhysAddress(value & ~util::makemask<u64>(12));
        return Result::ok();
    }

    void SetPagingParameters(PhysAddress pta, u32 bitsPerPageOffset, u32 numberOfPagingLevels) {
        m_Valid                = true;
        m_RootPageAddress      = pta;
        m_NumberOfPagingLevels = numberOfPagingLevels;
        m_BitsPerPageOffset    = bitsPerPageOffset;
        m_BitsPerPageIndex     = bitsPerPageOffset - log_bytes_per_address;
    }

    PhysAddress GetPageTableRootAddress(void) const { return m_RootPageAddress; }
    u32 GetPageOffsetSize(void) const { return m_BitsPerPageOffset; }
    int GetNumberOfPagingLevels(void) const { return m_NumberOfPagingLevels; }
    u32 GetBitsPerPageIndex(void) const { return m_BitsPerPageIndex; }

    u32 GetVirtualAddressBits(void) const { return m_BitsPerPageOffset + m_NumberOfPagingLevels * m_BitsPerPageIndex; }

    u32 ComputePagingIndex(u64 address, u32 level) const {
        const u32 mask  = ((U32C(1) << m_BitsPerPageIndex) - 1);
        const u32 shift = m_BitsPerPageOffset + level * m_BitsPerPageIndex;
        const u32 index = (address >> shift) & mask;

        LOG_DEBUG(LOG_PAGETABLE)
            << "address=0x" << fmt::hex(address)
            << " level=" << level
            << " index=0x" << fmt::hex(index);

        return index;
    }

    u64 compute_canonical_address(u64 address) const {
        const u32 shift = 64 - GetVirtualAddressBits();
        const u64 canon = static_cast<i64>(address << shift) >> shift;
        return canon;
    }

    bool is_canonical(u64 address) const { return (address == compute_canonical_address(address)); }

    bool IsSamePage(u64 p1, u64 p2) const { return (p1 >> m_BitsPerPageOffset) == (p2 >> m_BitsPerPageOffset); }
    bool is_real_mode(void) const { return (m_NumberOfPagingLevels == 0); }
    u64 GetPageSize(void) const { return U64C(1) << m_BitsPerPageOffset; }
    u64 ComputePageOffset(u64 address) const { return address & (GetPageSize() - 1); }
    u64 ComputePageBase(u64 address) const { const u64 mask = ~ static_cast<u64>(GetPageSize() - 1); return address & mask; }
    u64 GetHighestUserAddress(void) const { return (U64C(1) << (GetVirtualAddressBits()-1)) - 1; }
    u64 GetLowestKernelAddress(void) const { return ~GetHighestUserAddress(); }

    static bool IsKernelAddress(u64 address) { return static_cast<i64>(address) < 0; }
    PhysAddress get_next_te_pa(u64 virt_address, PhysAddress pa, int level) const {
        const u32 idx = ComputePagingIndex(virt_address, level);
        const u64 curpta = (pa.get_address() & VM_PAGE_PHYS_ADDRESS_MASK) + (idx << log_bytes_per_address);
        LOG_DEBUG(LOG_PAGETABLE) << "curpta=" << fmt::hex(curpta);
        return PhysAddress(curpta);
    }

    friend std::ostream& operator<<(std::ostream& os, const PageTableCtrl& r) {
        return os
            << fmt::hex(r.get())
            << " v=" << (r.m_Valid ? '1' : '0')
            << " pta=" << r.GetPageTableRootAddress()
            << " pageoffset=" << r.m_BitsPerPageOffset
            << " nlevels=" << r.m_NumberOfPagingLevels;
    }

    template<typename Archive> void serialize(Archive & ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(m_RootPageAddress);
        ar & BOOST_SERIALIZATION_NVP(m_NumberOfPagingLevels);
        ar & BOOST_SERIALIZATION_NVP(m_BitsPerPageOffset);
        ar & BOOST_SERIALIZATION_NVP(m_BitsPerPageIndex);
        ar & BOOST_SERIALIZATION_NVP(m_Valid);
    }

private:
    PhysAddress m_RootPageAddress = PhysAddress(0);
    u32 m_NumberOfPagingLevels = 3;
    u32 m_BitsPerPageOffset = 13;
    u32 m_BitsPerPageIndex = 13 - log_bytes_per_address;
    bool m_Valid = false;
};

} // namespace postrisc
