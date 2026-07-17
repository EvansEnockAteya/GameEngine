
#pragma once

#include "Scene.h"

namespace RT
{
    // Simple axis-aligned physics: gravity + drag integration, then
    // pairwise collision resolution (impulse-based, positional correction).
    // No rotation — matches the rest of the engine, where Sphere/Plane/Box
    // have no orientation concept either.
    class PhysicsWorld
    {
    public:
        Vec3 Gravity{ 0.0f, -9.81f, 0.0f };

        void Step(Scene& scene, float dt) const;

    private:
        static void Integrate(SceneObject& object, float dt, const Vec3& gravity);
        static void ResolveCollision(SceneObject& a, SceneObject& b);
    };
}
