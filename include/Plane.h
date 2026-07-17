
#pragma once

#include "Vec3.h"
#include "Ray.h"
#include "Hit.h"

#include <cmath>
#include <optional>

namespace RT
{
    struct Plane
    {
        Vec3 Point;   // any point on the plane
        Vec3 Normal;  // expected normalized

        [[nodiscard]] std::optional<LocalHit> Intersect(const Ray& ray, float closestSoFar) const
        {
            constexpr float kParallelEpsilon = 1e-6f;
            constexpr float kEpsilon = 1e-3f;

            const float denom = Normal.Dot(ray.Direction);
            if (std::fabs(denom) < kParallelEpsilon)
                return std::nullopt; // ray runs parallel to the plane

            const float t = (Point - ray.Origin).Dot(Normal) / denom;
            if (t < kEpsilon || t >= closestSoFar)
                return std::nullopt;

            LocalHit hit;
            hit.Distance = t;
            hit.Point    = ray.At(t);
            // Face the normal back toward the ray so shading always sees the
            // "front" side, regardless of which way Normal was authored.
            hit.Normal   = denom < 0.0f ? Normal : -Normal;
            return hit;
        }
    };
}
