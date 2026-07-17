
#pragma once

#include "Types.h"
#include "Sphere.h"
#include "Plane.h"
#include "Box.h"
#include "Rigidbody.h"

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
        ObjectID   ObjectId   = InvalidObjectID; // which SceneObject was hit — used for click-picking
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

        // No Rigidbody (default) = static/immovable geometry, e.g. the ground.
        // Present = dynamic: falls under gravity, collides, gets pushed.
        std::optional<Rigidbody> Body;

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
            hit.ObjectId   = Id;
            return hit;
        }

        // A single representative position, regardless of shape kind — used
        // by physics and by "spawn near this point" UI actions.
        [[nodiscard]] Vec3 GetPosition() const
        {
            return std::visit([](auto&& shape) -> Vec3
            {
                using T = std::decay_t<decltype(shape)>;
                if constexpr (std::is_same_v<T, Sphere>) return shape.Center;
                else if constexpr (std::is_same_v<T, Plane>) return shape.Point;
                else return (shape.Min + shape.Max) * 0.5f; // Box centroid
            }, Geometry);
        }

        // Moves the geometry by delta, whatever shape it happens to be.
        void Translate(const Vec3& delta)
        {
            std::visit([&delta](auto&& shape)
            {
                using T = std::decay_t<decltype(shape)>;
                if constexpr (std::is_same_v<T, Sphere>) shape.Center += delta;
                else if constexpr (std::is_same_v<T, Plane>) shape.Point += delta;
                else { shape.Min += delta; shape.Max += delta; }
            }, Geometry);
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
