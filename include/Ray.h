
#pragma once

#include "vec3.h"

namespace RT
{
    struct Ray
    {
        Vec3 Origin;
        Vec3 Direction; // always kept normalized

        Ray() = default;
        Ray(const Vec3& origin, const Vec3& direction)
            : Origin(origin), Direction(direction.Normalized()) {}

        [[nodiscard]] Vec3 At(float t) const { return Origin + Direction * t; }
    };
}
