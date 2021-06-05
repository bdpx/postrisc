#pragma once

namespace postrisc {

class SoftExceptionState {
public:
    SoftExceptionState(void)
        : context(0), exc_ip(0), exc_rip(0) {}

    Result RaiseException(u64 address) {
        context = address;
        return Result::ok();
    }

    bool IsException(void) const { return (context != 0); }

    Result SetEBS(u64 new_val);

    u64 get_exc_ip(void) const {
        assert((exc_ip & 0xf) == 0);
        return exc_ip;
    }

    u64 get_rip(void) const {
        assert((exc_rip & 0xf) == 0);
        return exc_rip;
    }

    void set_exc_ip(u64 new_exc_ip) {
        assert((new_exc_ip & 0xf) == 0);
        exc_ip = new_exc_ip;
    }

    void set_rip(u64 new_exc_rip) {
        assert((new_exc_rip & 0xf) == 0);
        exc_rip = new_exc_rip;
    }

    void SetContext(u64 value) {
        context = value;
    }

    u64 GetContext(void) const { return context; }

    void reset(void) {
        exc_ip = 0;
    }

    friend std::ostream& operator<<(std::ostream& out, const SoftExceptionState& r) {
        return out << "exc_ip=" << fmt::hex(r.get_exc_ip())
                   << " context=" << fmt::hex(r.GetContext());
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        ar & BOOST_SERIALIZATION_NVP(context);
        ar & BOOST_SERIALIZATION_NVP(exc_ip);
        ar & BOOST_SERIALIZATION_NVP(exc_rip);
    }

private:
    u64 context;
    u64 exc_ip;
    u64 exc_rip;
};

} // namespace postrisc
