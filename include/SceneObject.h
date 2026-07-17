
#pragma once

#include "Types.h"
#include "Sphere.h"
#include "Plane.h"
#include "Box.h"

#include <optional>
#include <string>
#include <type_traits>
#include <variant>

namespace RT
{
    struct HitRecord
    {
        float      Distance = 0.0f;
        Vec3       Point;
        Vec3       Normal;
        MaterialID MaterialId = InvalidMaterialID;
    };

    // Adding a new primitive later means: write ItsGeometry.h with an
    // Intersect(Ray, float) -> optional<LocalHit>, then add it here. No
    // virtual dispatch, no heap allocation per object — same data-oriented
    // shape the rest of the engine uses.
    using Shape = std::variant<Sphere, Plane, Box>;

    struct SceneObject
    {
        ObjectID    Id = InvalidObjectID;
        std::string Name;
        MaterialID  MaterialId = InvalidMaterialID;
        Shape       Geometry;

        [[nodiscard]] std::optional<HitRecord> Intersect(const Ray& ray, float closestSoFar) const
        {
            const std::optional<LocalHit> localHit = std::visit(
                [&](const auto& shape) { return shape.Intersect(ray, closestSoFar); }, Geometry);

            if (!localHit)
                return std::nullopt;

            HitRecord hit;
            hit.Distance   = localHit->Distance;
            hit.Point      = localHit->Point;
            hit.Normal     = localHit->Normal;
            hit.MaterialId = MaterialId;
            return hit;
        }

        [[nodiscard]] static const char* KindName(const Shape& shape)
        {
            return std::visit([](auto&& s) -> const char*
            {
                using T = std::decay_t<decltype(s)>;
                if constexpr (std::is_same_v<T, Sphere>) return "Sphere";
                else if constexpr (std::is_same_v<T, Plane>) return "Plane";
                else return "Box";
            }, shape);
        }
    };
}
