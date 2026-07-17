
#pragma once

#include "Vec3.h"

namespace RT
{
    // Purely geometric — no material info. SceneObject attaches MaterialId
    // once it knows which shape actually got hit.
    struct LocalHit
    {
        float Distance = 0.0f;
        Vec3  Point;
        Vec3  Normal;
    };
}
