
#pragma once

#include "Vec3.h"
#include "Ray.h"
#include "Hit.h"

#include <cmath>
#include <optional>

namespace RT
{
    // Pure geometry now — Id/Name/MaterialId live on SceneObject, which wraps
    // this (and Plane, and Box) behind a single stable-ID API.
    struct Sphere
    {
        Vec3  Center;
        float Radius = 1.0f;

        [[nodiscard]] std::optional<LocalHit> Intersect(const Ray& ray, float closestSoFar) const
        {
            constexpr float kEpsilon = 1e-3f;

            const Vec3  oc   = ray.Origin - Center;
            const float a    = ray.Direction.Dot(ray.Direction);
            const float b    = 2.0f * oc.Dot(ray.Direction);
            const float c    = oc.Dot(oc) - Radius * Radius;
            const float disc = b * b - 4.0f * a * c;

            if (disc < 0.0f)
                return std::nullopt;

            const float root = std::sqrt(disc);
            const float t1   = (-b - root) / (2.0f * a);
            const float t2   = (-b + root) / (2.0f * a);

            float t;
            if (t1 > kEpsilon)      t = t1;
            else if (t2 > kEpsilon) t = t2;
            else                    return std::nullopt;

            if (t >= closestSoFar)
                return std::nullopt;

            LocalHit hit;
            hit.Distance = t;
            hit.Point    = ray.At(t);
            hit.Normal   = (hit.Point - Center).Normalized();
            return hit;
        }
    };
}
