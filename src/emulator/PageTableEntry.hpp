#pragma once

namespace postrisc {

/***************************************************************************
* translation entry in memory
***************************************************************************/
class PageTableEntry {
public:
    explicit PageTableEntry(u64 _data) : data(_data) {}
    explicit PageTableEntry(PhysAddress pa) : data(pa.get_address()) {}

    PhysAddress GetAddress(void) const {
        const u64 address = (data & VM_PAGE_PHYS_ADDRESS_MASK);
        return PhysAddress(address);
    }

    bool is_valid(void) const {
        return (data & VM_PAGE_FLAG_VALID) != 0;
    }

    void reset() {
        data = 0;
    }

    void dump(const DumpFormatter& out) const {
        out.dump_physical_address_ref(GetAddress().get_address());

        out << ' '
        << ((data & VM_PAGE_FLAG_VALID                 ) ? 'V' : 'v')
        << ((data & VM_PAGE_FLAG_SUPERPAGE             ) ? 'S' : 's')
        << ((data & VM_PAGE_FLAG_ACCESS                ) ? 'A' : 'a')
        << ((data & VM_PAGE_FLAG_DIRTY                 ) ? 'D' : 'd')
        << ((data & VM_PAGE_FLAG_GLOBAL                ) ? 'G' : 'g')
        << ((data & VM_PAGE_FLAG_PRESENTED             ) ? 'P' : 'p')
        ;

        out << ' '
        << ((data & VM_PAGE_RIGHT_READ                 ) ? 'R' : 'r')
        << ((data & VM_PAGE_RIGHT_WRITE                ) ? 'W' : 'w')
        << ((data & VM_PAGE_RIGHT_EXECUTE              ) ? 'X' : 'x')
        << ((data & VM_PAGE_RIGHT_BACKING_STORE        ) ? 'B' : 'b')
        << ((data & VM_PAGE_RIGHT_FINAL                ) ? 'F' : 'f')
        << ((data & VM_PAGE_RIGHT_PROMOTE              ) ? 'K' : 'k')
        ;

        out << ' '
        << ((data & VM_PAGE_ATTRIBUTE_CACHEABLE        ) ? 'C' : 'c')
        << ((data & VM_PAGE_ATTRIBUTE_WRITE_COALESCING ) ? 'O' : 'o')
        << ((data & VM_PAGE_ATTRIBUTE_WRITE_THROUGH    ) ? 'T' : 't')
        << ((data & VM_PAGE_ATTRIBUTE_RESIDENT         ) ? 'R' : 'r')
        ;
    }

private:
    u64   data;
};

} // namespace postrisc
