
#pragma once

#include "types.h"
#include "vec3.h"
#include "ray.h"

#include <cmath>
#include <limits>
#include <optional>
#include <string>

namespace RT
{
    
    struct Cube
    {
        ObjectID    Id = InvalidObjectID;
        std::string Name;

        Vec3       Center;
        Vec3       Extents    = Vec3{1.0f, 1.0f, 1.0f};
        Vec3       Size       = Vec3{2.0f, 2.0f, 2.0f};
        MaterialID MaterialId = InvalidMaterialID;

        

        // Returns a hit only if it exists AND is strictly closer than
        // closestSoFar. This is what fixes the "wrong cube renders in front" bug: the caller drives the closest-hit comparison across
        // the whole scene instead of each cube blindly overwriting a shared output parameter.

        [[nodiscard]] std::optional<HitRecord> Intersect(const Ray& ray, float closestSoFar) const
        {
            constexpr float kEpsilon = 1e-3f;

            const Vec3 minPoint = Center - Extents;
            const Vec3 maxPoint = Center + Extents;

            auto slab = [&](float originComp, float dirComp, float minComp, float maxComp, float& t0, float& t1) -> bool
            {
                if (std::abs(dirComp) < kEpsilon)
                {
                    if (originComp < minComp || originComp > maxComp)
                        return false;

                    t0 = -std::numeric_limits<float>::infinity();
                    t1 =  std::numeric_limits<float>::infinity();
                    return true;
                }

                const float invD = 1.0f / dirComp;
                t0 = (minComp - originComp) * invD;
                t1 = (maxComp - originComp) * invD;

                if (t0 > t1)
                {
                    const float temp = t0;
                    t0 = t1;
                    t1 = temp;
                }

                return true;
            };

            float txMin, txMax, tyMin, tyMax, tzMin, tzMax;
            if (!slab(ray.Origin.x, ray.Direction.x, minPoint.x, maxPoint.x, txMin, txMax) ||
                !slab(ray.Origin.y, ray.Direction.y, minPoint.y, maxPoint.y, tyMin, tyMax) ||
                !slab(ray.Origin.z, ray.Direction.z, minPoint.z, maxPoint.z, tzMin, tzMax))
            {
                return std::nullopt;
            }

            float tMin = txMin;
            if (tyMin > tMin) tMin = tyMin;
            if (tzMin > tMin) tMin = tzMin;

            float tMax = txMax;
            if (tyMax < tMax) tMax = tyMax;
            if (tzMax < tMax) tMax = tzMax;

            if (tMax < tMin || tMax < kEpsilon)
                return std::nullopt;

            const float t = (tMin > kEpsilon) ? tMin : tMax;
            if (t >= closestSoFar)
                return std::nullopt;

            const Vec3 point = ray.At(t);

            Vec3 normal{0.0f, 0.0f, 0.0f};
            if (std::abs(point.x - minPoint.x) < kEpsilon)
                normal = Vec3{-1.0f, 0.0f, 0.0f};
            else if (std::abs(point.x - maxPoint.x) < kEpsilon)
                normal = Vec3{1.0f, 0.0f, 0.0f};
            else if (std::abs(point.y - minPoint.y) < kEpsilon)
                normal = Vec3{0.0f, -1.0f, 0.0f};
            else if (std::abs(point.y - maxPoint.y) < kEpsilon)
                normal = Vec3{0.0f, 1.0f, 0.0f};
            else if (std::abs(point.z - minPoint.z) < kEpsilon)
                normal = Vec3{0.0f, 0.0f, -1.0f};
            else if (std::abs(point.z - maxPoint.z) < kEpsilon)
                normal = Vec3{0.0f, 0.0f, 1.0f};

            HitRecord hit;
            hit.Distance   = t;
            hit.Point      = point;
            hit.Normal     = normal;
            hit.MaterialId = MaterialId;
            return hit;
        }
    };
}
