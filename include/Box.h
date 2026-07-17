
#pragma once

#include "Vec3.h"
#include "Ray.h"
#include "Hit.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace RT
{
    struct Box
    {
        Vec3 Min;
        Vec3 Max;

        // Classic slab method: intersect the ray against each pair of
        // axis-aligned planes and narrow [tMin, tMax] down to the overlap.
        [[nodiscard]] std::optional<LocalHit> Intersect(const Ray& ray, float closestSoFar) const
        {
            constexpr float kEpsilon = 1e-3f;

            float tMin = kEpsilon;
            float tMax = closestSoFar;

            const float origin[3]    = { ray.Origin.x, ray.Origin.y, ray.Origin.z };
            const float direction[3] = { ray.Direction.x, ray.Direction.y, ray.Direction.z };
            const float boundsMin[3] = { Min.x, Min.y, Min.z };
            const float boundsMax[3] = { Max.x, Max.y, Max.z };

            int  hitAxis    = -1;
            bool hitMaxFace = false;

            for (int axis = 0; axis < 3; ++axis)
            {
                if (std::fabs(direction[axis]) < 1e-8f)
                {
                    // Ray is parallel to this pair of slabs — must already be inside them.
                    if (origin[axis] < boundsMin[axis] || origin[axis] > boundsMax[axis])
                        return std::nullopt;
                    continue;
                }

                const float invDir = 1.0f / direction[axis];
                float tNear = (boundsMin[axis] - origin[axis]) * invDir;
                float tFar  = (boundsMax[axis] - origin[axis]) * invDir;

                bool nearIsMaxFace = false;
                if (invDir < 0.0f)
                {
                    std::swap(tNear, tFar);
                    nearIsMaxFace = true;
                }

                if (tNear > tMin)
                {
                    tMin       = tNear;
                    hitAxis    = axis;
                    hitMaxFace = nearIsMaxFace;
                }
                tMax = std::min(tMax, tFar);

                if (tMin > tMax)
                    return std::nullopt;
            }

            if (hitAxis == -1 || tMin >= closestSoFar)
                return std::nullopt;

            LocalHit hit;
            hit.Distance = tMin;
            hit.Point    = ray.At(tMin);

            Vec3 normal(0.0f, 0.0f, 0.0f);
            const float faceSign = hitMaxFace ? 1.0f : -1.0f;
            if (hitAxis == 0)      normal.x = faceSign;
            else if (hitAxis == 1) normal.y = faceSign;
            else                   normal.z = faceSign;
            hit.Normal = normal;

            return hit;
        }
    };
}
