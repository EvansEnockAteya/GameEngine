
#include "include/Physics.h"

#include <algorithm>
#include <cmath>
#include <variant>

namespace RT
{
    namespace
    {
        template<class... Ts> struct Overloaded : Ts... { using Ts::operator()...; };
        template<class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>;

        constexpr float kMinDistance = 1e-6f;

        // Support point of an AABB in a given direction — the box's own
        // vertex furthest along `direction`. Used for box-vs-plane penetration.
        Vec3 AabbSupportPoint(const Vec3& min, const Vec3& max, const Vec3& direction)
        {
            return Vec3(
                direction.x >= 0.0f ? max.x : min.x,
                direction.y >= 0.0f ? max.y : min.y,
                direction.z >= 0.0f ? max.z : min.z);
        }

        // Pushes `a` and `b` apart along normalAtoB (pointing from A toward
        // B) by `penetration`, split by inverse mass, then applies a
        // standard impulse-based bounce along the same normal. Either side
        // being static (no Body) just means its inverse mass is zero, so it
        // doesn't move — no special-casing needed beyond that.
        void SeparateAndBounce(SceneObject& a, SceneObject& b, const Vec3& normalAtoB, float penetration)
        {
            const bool aDynamic = a.Body.has_value();
            const bool bDynamic = b.Body.has_value();
            if (!aDynamic && !bDynamic)
                return;

            const float invMassA = aDynamic ? 1.0f / std::max(a.Body->Mass, 0.0001f) : 0.0f;
            const float invMassB = bDynamic ? 1.0f / std::max(b.Body->Mass, 0.0001f) : 0.0f;
            const float invMassSum = invMassA + invMassB;
            if (invMassSum <= 0.0f)
                return;

            // Positional correction: separate along the connecting normal.
            const Vec3 correction = normalAtoB * (penetration / invMassSum);
            if (aDynamic) a.Translate(correction * -invMassA);
            if (bDynamic) b.Translate(correction *  invMassB);

            // Velocity response (standard normal-impulse formula).
            const Vec3  velA = aDynamic ? a.Body->Velocity : Vec3();
            const Vec3  velB = bDynamic ? b.Body->Velocity : Vec3();
            const Vec3  relativeVelocity   = velB - velA;
            const float velocityAlongNormal = relativeVelocity.Dot(normalAtoB);
            if (velocityAlongNormal > 0.0f)
                return; // already separating, don't add energy

            const float restitution = std::min(aDynamic ? a.Body->Restitution : 1.0f,
                                                bDynamic ? b.Body->Restitution : 1.0f);
            const float impulseMag = -(1.0f + restitution) * velocityAlongNormal / invMassSum;
            const Vec3  impulse    = normalAtoB * impulseMag;

            if (aDynamic) a.Body->Velocity = a.Body->Velocity - impulse * invMassA;
            if (bDynamic) b.Body->Velocity += impulse * invMassB;
        }

        void SolveSphereSphere(SceneObject& a, const Sphere& sa, SceneObject& b, const Sphere& sb)
        {
            const Vec3  delta      = sb.Center - sa.Center; // A -> B
            const float dist       = delta.Length();
            const float radiusSum  = sa.Radius + sb.Radius;
            if (dist >= radiusSum)
                return;

            const Vec3 normal = dist > kMinDistance ? delta / dist : Vec3(0.0f, 1.0f, 0.0f);
            SeparateAndBounce(a, b, normal, radiusSum - dist);
        }

        void SolveSpherePlane(SceneObject& sphereObj, const Sphere& sphere, SceneObject& planeObj, const Plane& plane)
        {
            const float distance = (sphere.Center - plane.Point).Dot(plane.Normal);
            if (distance >= sphere.Radius)
                return; // sphere is above/away from the plane, not touching

            const float penetration  = sphere.Radius - distance;
            const Vec3  normalToPlane = -plane.Normal; // sphere(A) -> plane(B)
            SeparateAndBounce(sphereObj, planeObj, normalToPlane, penetration);
        }

        void SolveSphereBox(SceneObject& sphereObj, const Sphere& sphere, SceneObject& boxObj, const Box& box)
        {
            const Vec3 closest(
                std::clamp(sphere.Center.x, box.Min.x, box.Max.x),
                std::clamp(sphere.Center.y, box.Min.y, box.Max.y),
                std::clamp(sphere.Center.z, box.Min.z, box.Max.z));

            const Vec3  delta = sphere.Center - closest; // box surface -> sphere
            const float dist  = delta.Length();
            if (dist >= sphere.Radius)
                return;

            const Vec3 boxToSphere = dist > kMinDistance ? delta / dist : Vec3(0.0f, 1.0f, 0.0f);
            SeparateAndBounce(sphereObj, boxObj, -boxToSphere, sphere.Radius - dist); // sphere(A) -> box(B)
        }

        void SolveBoxBox(SceneObject& a, const Box& ba, SceneObject& b, const Box& bb)
        {
            const float overlapX = std::min(ba.Max.x, bb.Max.x) - std::max(ba.Min.x, bb.Min.x);
            const float overlapY = std::min(ba.Max.y, bb.Max.y) - std::max(ba.Min.y, bb.Min.y);
            const float overlapZ = std::min(ba.Max.z, bb.Max.z) - std::max(ba.Min.z, bb.Min.z);
            if (overlapX <= 0.0f || overlapY <= 0.0f || overlapZ <= 0.0f)
                return;

            const Vec3 centerA = (ba.Min + ba.Max) * 0.5f;
            const Vec3 centerB = (bb.Min + bb.Max) * 0.5f;

            Vec3  normal(0.0f, 0.0f, 0.0f);
            float penetration;
            if (overlapX <= overlapY && overlapX <= overlapZ)
            {
                normal.x = (centerB.x - centerA.x) >= 0.0f ? 1.0f : -1.0f;
                penetration = overlapX;
            }
            else if (overlapY <= overlapZ)
            {
                normal.y = (centerB.y - centerA.y) >= 0.0f ? 1.0f : -1.0f;
                penetration = overlapY;
            }
            else
            {
                normal.z = (centerB.z - centerA.z) >= 0.0f ? 1.0f : -1.0f;
                penetration = overlapZ;
            }

            SeparateAndBounce(a, b, normal, penetration);
        }

        void SolveBoxPlane(SceneObject& boxObj, const Box& box, SceneObject& planeObj, const Plane& plane)
        {
            const Vec3  support  = AabbSupportPoint(box.Min, box.Max, -plane.Normal);
            const float distance = (support - plane.Point).Dot(plane.Normal);
            if (distance >= 0.0f)
                return; // deepest corner is still above the plane

            SeparateAndBounce(boxObj, planeObj, -plane.Normal, -distance);
        }
    }

    void PhysicsWorld::Integrate(SceneObject& object, float dt, const Vec3& gravity)
    {
        if (!object.Body)
            return;

        Rigidbody& body = *object.Body;
        body.Velocity += gravity * dt;
        body.Velocity  = body.Velocity * std::clamp(1.0f - body.Drag * dt, 0.0f, 1.0f);
        object.Translate(body.Velocity * dt);
    }

    void PhysicsWorld::ResolveCollision(SceneObject& a, SceneObject& b)
    {
        std::visit(Overloaded{
            [&](Sphere& sa, Sphere& sb) { SolveSphereSphere(a, sa, b, sb); },
            [&](Sphere& sa, Plane&  pb) { SolveSpherePlane(a, sa, b, pb); },
            [&](Plane&  pa, Sphere& sb) { SolveSpherePlane(b, sb, a, pa); },
            [&](Sphere& sa, Box&    bb) { SolveSphereBox(a, sa, b, bb); },
            [&](Box&    ba, Sphere& sb) { SolveSphereBox(b, sb, a, ba); },
            [&](Box&    ba, Box&    bb) { SolveBoxBox(a, ba, b, bb); },
            [&](Box&    ba, Plane&  pb) { SolveBoxPlane(a, ba, b, pb); },
            [&](Plane&  pa, Box&    bb) { SolveBoxPlane(b, bb, a, pa); },
            [&](Plane&, Plane&) { /* both static — nothing to resolve */ }
        }, a.Geometry, b.Geometry);
    }

    void PhysicsWorld::Step(Scene& scene, float dt) const
    {
        if (dt <= 0.0f)
            return;
        dt = std::min(dt, 0.05f); // clamp so a stall (e.g. window drag) can't cause a huge jump

        std::vector<SceneObject>& objects = scene.GetObjectsMutable();

        for (SceneObject& object : objects)
            Integrate(object, dt, Gravity);

        for (std::size_t i = 0; i < objects.size(); ++i)
            for (std::size_t j = i + 1; j < objects.size(); ++j)
                if (objects[i].Body || objects[j].Body)
                    ResolveCollision(objects[i], objects[j]);
    }
}