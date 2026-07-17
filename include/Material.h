
#pragma once

#include "Types.h"
#include "Vec3.h"

#include <string>

namespace RT
{
    // Pure appearance data. A Material has no idea who is using it — objects
    // reference it by MaterialID, so editing one Material updates every
    // Sphere that points at it, with no manual propagation logic required.
    struct Material
    {
        MaterialID  Id = InvalidMaterialID;
        std::string Name;

        Vec3  Color        = Vec3(1.0f, 1.0f, 1.0f);
        float Reflectivity = 0.0f;
        float Specular     = 0.5f;
        float Shininess    = 32.0f;
    };
}
