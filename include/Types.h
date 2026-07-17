
#pragma once

#include <cstdint>

namespace RT
{
    // Stable identifiers for scene entities. Deliberately NOT vector indices —
    // indices shift when something earlier in the list is removed, which is
    // exactly the kind of bug that bit the previous version of this app.
    using ObjectID   = std::int32_t;
    using MaterialID = std::int32_t;

    inline constexpr ObjectID   InvalidObjectID   = -1;
    inline constexpr MaterialID InvalidMaterialID = -1;
}
