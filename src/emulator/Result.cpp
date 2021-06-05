#include "Result.hpp"
#include "util/common.hpp"

namespace postrisc {

std::string_view Result::GetInterruptionName(void) const
{
    switch (m_Code) {
        case taken_branch:       return "taken_branch";
        case continue_execution: return "continue_execution";
#define NAME_X(name) case name: return #name;
    DECLARE_INTERRUPTION_VECTORS(NAME_X)
#undef NAME_X
        case last: break;
    }
    return "unknown interruption";
}

} // namespace postrisc
