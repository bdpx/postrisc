#pragma once

namespace postrisc {

/***************************************************************************
* translation cache (TLB) entry
***************************************************************************/
class TranslationCacheEntry {
public:
    TranslationCacheEntry() : virt_address(invalid_tag), phys_address(0) {}
    void reset() { virt_address = invalid_tag; }

    template<typename Archive> void serialize(Archive & ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(virt_address);
        ar & BOOST_SERIALIZATION_NVP(phys_address);
    }

public:
    static const u64 invalid_tag = ~U64C(0);

public:
    u64 virt_address;
    u64 phys_address;
};

/***************************************************************************
* translation cache (TLB)
***************************************************************************/
template<size_t SIZE> class TranslationCache {
public:
    TranslationCache() {
        Flush();
    }

    TranslationCacheEntry& Find(u64 vpn) {
       return cache[static_cast<size_t>(vpn % cache.size())];
    }
    void Flush();
    void Flush(u64 virt_address, u32 bitsPerPageOffset);

    template<typename Archive> void serialize(Archive & ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(cache);
    }

private:
    std::array<TranslationCacheEntry, SIZE> cache;
};

template<size_t SIZE>
void
TranslationCache<SIZE>::Flush()
{
    for (auto& x : cache) {
        x.reset();
    }
}

template<size_t SIZE>
void
TranslationCache<SIZE>::Flush(u64 virt_address, u32 bitsPerPageOffset)
{
    const u64 vpn = virt_address >> bitsPerPageOffset;
    TranslationCacheEntry& tce = Find(vpn);

    if (tce.virt_address == vpn) {
        LOG_DEBUG(LOG_PAGETABLE) << "TLB flush: virt_address=" << fmt::hex(virt_address)
                                 << " phys_address=" << fmt::hex(tce.phys_address);
        tce.reset();
    }
}

using CCoreTranslationCache = TranslationCache<256>;

} // namespace postrisc
