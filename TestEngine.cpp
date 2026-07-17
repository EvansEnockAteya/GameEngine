
#include "Scene.h"
#include "Renderer.h"

#include <cassert>
#include <cstdio>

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

    printf("ALL TESTS PASSED\n");
    return 0;
}
