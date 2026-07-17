
#include "Scene.h"
#include "Renderer.h"
#include "Physics.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <variant>

int main()
{
    using namespace RT;

    // --- Closest-hit correctness (any shape kind can win) ------------------
    {
        Scene scene;
        Material red;  red.Name = "TestRed";  red.Color = Vec3(1, 0, 0);
        Material blue; blue.Name = "TestBlue"; blue.Color = Vec3(0, 0, 1);
        const MaterialID redId  = scene.AddMaterial(red);
        const MaterialID blueId = scene.AddMaterial(blue);
        scene.AddSphere(Vec3(10, 0, 5), 1.0f, redId);   // far
        scene.AddSphere(Vec3(10, 0, 2), 1.0f, blueId);  // near -> should win

        Ray ray(Vec3(10, 0, -5), Vec3(0, 0, 1));
        std::optional<HitRecord> closest;
        float closestDist = std::numeric_limits<float>::infinity();
        for (const auto& object : scene.GetObjects())
            if (auto hit = object.Intersect(ray, closestDist)) { closestDist = hit->Distance; closest = hit; }

        assert(closest.has_value());
        const Material* hitMat = scene.FindMaterial(closest->MaterialId);
        assert(hitMat && hitMat->Name == "TestBlue");
        printf("PASS: closest-hit resolves to the nearer sphere\n");
    }

    // --- Material sharing correctness -----------------------------------
    {
        Scene scene;
        const MaterialID sharedId = scene.AddMaterial({ .Name = "Shared", .Color = Vec3(1, 1, 1) });
        const ObjectID a = scene.AddSphere(Vec3(0, 0, 0), 1.0f, sharedId);
        const ObjectID b = scene.AddBox(Vec3(2, -0.5f, -0.5f), Vec3(3, 0.5f, 0.5f), sharedId);

        Material* mat = scene.FindMaterial(sharedId);
        assert(mat);
        mat->Color = Vec3(0, 1, 0);

        const SceneObject* oa = scene.FindObject(a);
        const SceneObject* ob = scene.FindObject(b);
        assert(oa && ob);
        assert(scene.FindMaterial(oa->MaterialId)->Color.y == 1.0f);
        assert(scene.FindMaterial(ob->MaterialId)->Color.y == 1.0f);
        printf("PASS: editing a shared material updates every object using it (sphere AND box)\n");
    }

    // --- Remove-material fallback / stable IDs after removal -------------
    {
        Scene scene;
        const auto& mats = scene.GetMaterials();
        const MaterialID toRemove = mats.front().Id;
        const ObjectID objUsingIt = scene.AddSphere(Vec3(0, 0, 0), 1.0f, toRemove);

        scene.RemoveMaterial(toRemove);
        assert(scene.FindMaterial(toRemove) == nullptr);

        const SceneObject* obj = scene.FindObject(objUsingIt);
        assert(obj && obj->MaterialId != toRemove);
        assert(scene.FindMaterial(obj->MaterialId) != nullptr);
        printf("PASS: removing a material reassigns dependents to a valid fallback\n");
    }

    // --- Plane intersection -----------------------------------------------
    {
        Plane ground{ Vec3(0, -1, 0), Vec3(0, 1, 0) };
        Ray ray(Vec3(0, 5, 0), Vec3(0, -1, 0));
        auto hit = ground.Intersect(ray, std::numeric_limits<float>::infinity());
        assert(hit.has_value());
        assert(std::fabs(hit->Distance - 6.0f) < 1e-3f);
        assert(hit->Normal.y > 0.0f); // faces back up toward the ray
        printf("PASS: plane intersection at correct distance, normal facing the ray\n");
    }

    // --- Box intersection ---------------------------------------------------
    {
        Box box{ Vec3(-1, -1, -1), Vec3(1, 1, 1) };
        Ray ray(Vec3(0, 0, -5), Vec3(0, 0, 1));
        auto hit = box.Intersect(ray, std::numeric_limits<float>::infinity());
        assert(hit.has_value());
        assert(std::fabs(hit->Distance - 4.0f) < 1e-3f); // enters at z = -1
        assert(hit->Normal.z < 0.0f);                    // hit the -Z face
        printf("PASS: box intersection at correct distance and face normal\n");

        // Ray that misses entirely
        Ray missRay(Vec3(10, 10, -5), Vec3(0, 0, 1));
        assert(!box.Intersect(missRay, std::numeric_limits<float>::infinity()).has_value());
        printf("PASS: box correctly reports no hit for a missing ray\n");
    }

    // --- Full multithreaded render pipeline, mixed shape types -------------
    {
        Scene scene; // default scene now has a Sphere, a Box, and a ground Plane
        scene.SceneCamera = Camera(Vec3(0, 0, -5), 60.0f, 4.0f / 3.0f);
        Renderer renderer;
        RenderSettings settings;
        settings.Width = 160;
        settings.Height = 120;
        settings.SamplesPerPixel = 2;

        auto pixels = renderer.Render(scene, settings);
        assert(pixels.size() == static_cast<size_t>(settings.Width) * settings.Height * 3);
        printf("PASS: full render (sphere + box + plane) produced %zu bytes\n", pixels.size());
    }

    // --- Physics: gravity integration --------------------------------------
    {
        Scene scene;
        const MaterialID mat = scene.GetMaterials().front().Id;
        const ObjectID id = scene.AddSphere(Vec3(20.0f, 10.0f, 0.0f), 0.5f, mat);
        SceneObject* obj = scene.FindObject(id);
        obj->Body = Rigidbody{};

        PhysicsWorld physics;
        const float startY = obj->GetPosition().y;
        physics.Step(scene, 0.1f);
        obj = scene.FindObject(id);
        assert(obj->GetPosition().y < startY);          // fell
        assert(obj->Body->Velocity.y < 0.0f);            // gaining downward speed
        printf("PASS: gravity integration moves a dynamic sphere downward\n");
    }

    // --- Physics: static object never moves ---------------------------------
    {
        Scene scene;
        const MaterialID mat = scene.GetMaterials().front().Id;
        const ObjectID id = scene.AddSphere(Vec3(20.0f, 10.0f, 0.0f), 0.5f, mat);
        // No Rigidbody attached -> should be completely inert.
        PhysicsWorld physics;
        const Vec3 before = scene.FindObject(id)->GetPosition();
        for (int i = 0; i < 60; ++i) physics.Step(scene, 1.0f / 60.0f);
        const Vec3 after = scene.FindObject(id)->GetPosition();
        assert(before.x == after.x && before.y == after.y && before.z == after.z);
        printf("PASS: an object without a Rigidbody never moves\n");
    }

    // --- Physics: sphere bounces off a plane --------------------------------
    {
        Scene scene;
        const MaterialID mat = scene.GetMaterials().front().Id;
        const ObjectID groundId = scene.AddPlane(Vec3(20.0f, 0.0f, 0.0f), Vec3(0, 1, 0), mat);
        const ObjectID ballId   = scene.AddSphere(Vec3(20.0f, 0.55f, 0.0f), 0.5f, mat);
        (void)groundId;
        scene.FindObject(ballId)->Body = Rigidbody{ .Velocity = Vec3(0, -3, 0), .Restitution = 0.6f };

        PhysicsWorld physics;
        bool wentBelowThenBouncedUp = false;
        float minY = 1000.0f;
        for (int i = 0; i < 120; ++i)
        {
            physics.Step(scene, 1.0f / 60.0f);
            const SceneObject* ball = scene.FindObject(ballId);
            minY = std::min(minY, ball->GetPosition().y);
            // The sphere should never sink meaningfully through the ground (y == radius).
            assert(ball->GetPosition().y > 0.5f - 0.05f);
            if (ball->Body->Velocity.y > 0.0f)
                wentBelowThenBouncedUp = true;
        }
        assert(wentBelowThenBouncedUp); // it actually bounced back upward at some point
        printf("PASS: sphere collides with the ground plane and bounces, without tunneling through\n");
    }

    // --- Physics: sphere pushes a dynamic sphere apart ----------------------
    {
        Scene scene;
        const MaterialID mat = scene.GetMaterials().front().Id;
        const ObjectID a = scene.AddSphere(Vec3(20.0f, 5.0f, 0.0f), 0.5f, mat);
        const ObjectID b = scene.AddSphere(Vec3(20.9f, 5.0f, 0.0f), 0.5f, mat); // overlapping
        scene.FindObject(a)->Body = Rigidbody{};
        scene.FindObject(b)->Body = Rigidbody{};

        PhysicsWorld physics;
        physics.Step(scene, 1.0f / 60.0f);

        const float dist = (scene.FindObject(b)->GetPosition() - scene.FindObject(a)->GetPosition()).Length();
        assert(dist >= 0.99f); // pushed apart to (near) touching, not still overlapping
        printf("PASS: two overlapping dynamic spheres get separated\n");
    }

    // --- Physics: sphere pushed out of a static box -------------------------
    {
        Scene scene;
        const MaterialID mat = scene.GetMaterials().front().Id;
        scene.AddBox(Vec3(19.0f, 4.0f, -1.0f), Vec3(21.0f, 6.0f, 1.0f), mat); // static
        const ObjectID ballId = scene.AddSphere(Vec3(21.3f, 5.0f, 0.0f), 0.5f, mat);
        scene.FindObject(ballId)->Body = Rigidbody{};

        PhysicsWorld physics;
        for (int i = 0; i < 10; ++i) physics.Step(scene, 1.0f / 60.0f);

        const Sphere* geom = std::get_if<Sphere>(&scene.FindObject(ballId)->Geometry);
        assert(geom && geom->Center.x >= 21.0f + 0.5f - 0.05f); // pushed clear of the box face
        printf("PASS: sphere gets pushed out of a static box it was spawned overlapping\n");
    }

    // --- Raycast picking ----------------------------------------------------
    {
        Scene scene;
        const MaterialID mat = scene.GetMaterials().front().Id;
        const ObjectID id = scene.AddSphere(Vec3(30.0f, 0.0f, 0.0f), 1.0f, mat);
        const Ray ray(Vec3(30.0f, 0.0f, -10.0f), Vec3(0, 0, 1));
        const auto hit = scene.Raycast(ray);
        assert(hit.has_value());
        assert(hit->ObjectId == id);
        printf("PASS: Scene::Raycast reports which object was hit, for click-picking\n");
    }

    printf("ALL TESTS PASSED\n");
    return 0;
}
