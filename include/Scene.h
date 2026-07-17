
#pragma once

#include "Types.h"
#include "Material.h"
#include "SceneObject.h"
#include "Camera.h"

#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace RT
{
    class Scene
    {
    public:
        Scene() { LoadDefaultScene(); }

        // --- Materials -------------------------------------------------
        MaterialID AddMaterial(Material material)
        {
            material.Id = m_NextMaterialID++;
            if (material.Name.empty())
                material.Name = "Material " + std::to_string(material.Id + 1);
            m_Materials.push_back(std::move(material));
            return m_Materials.back().Id;
        }

        void RemoveMaterial(MaterialID id)
        {
            if (m_Materials.size() <= 1)
                return; // an object always needs a valid material to point at

            const auto it = std::find_if(m_Materials.begin(), m_Materials.end(),
                                          [id](const Material& m) { return m.Id == id; });
            if (it == m_Materials.end())
                return;

            m_Materials.erase(it);

            const MaterialID fallback = m_Materials.front().Id;
            for (SceneObject& object : m_Objects)
                if (object.MaterialId == id)
                    object.MaterialId = fallback;
        }

        [[nodiscard]] Material* FindMaterial(MaterialID id)
        {
            auto it = std::find_if(m_Materials.begin(), m_Materials.end(),
                                    [id](const Material& m) { return m.Id == id; });
            return it != m_Materials.end() ? &*it : nullptr;
        }

        [[nodiscard]] const Material* FindMaterial(MaterialID id) const
        {
            auto it = std::find_if(m_Materials.begin(), m_Materials.end(),
                                    [id](const Material& m) { return m.Id == id; });
            return it != m_Materials.end() ? &*it : nullptr;
        }

        [[nodiscard]] const std::vector<Material>& GetMaterials() const { return m_Materials; }

        // --- Objects -----------------------------------------------------
        ObjectID AddObject(Shape shape, MaterialID materialId, std::string name = "")
        {
            SceneObject object;
            object.Id = m_NextObjectID++;
            object.Name = name.empty()
                ? std::string(SceneObject::KindName(shape)) + " " + std::to_string(object.Id + 1)
                : std::move(name);
            object.MaterialId = materialId;
            object.Geometry = std::move(shape);
            m_Objects.push_back(std::move(object));
            return m_Objects.back().Id;
        }

        ObjectID AddSphere(const Vec3& center, float radius, MaterialID materialId, std::string name = "")
        {
            return AddObject(Sphere{ center, radius }, materialId, std::move(name));
        }

        ObjectID AddPlane(const Vec3& point, const Vec3& normal, MaterialID materialId, std::string name = "")
        {
            return AddObject(Plane{ point, normal.Normalized() }, materialId, std::move(name));
        }

        ObjectID AddBox(const Vec3& min, const Vec3& max, MaterialID materialId, std::string name = "")
        {
            return AddObject(Box{ min, max }, materialId, std::move(name));
        }

        void RemoveObject(ObjectID id)
        {
            std::erase_if(m_Objects, [id](const SceneObject& o) { return o.Id == id; });
        }

        [[nodiscard]] SceneObject* FindObject(ObjectID id)
        {
            auto it = std::find_if(m_Objects.begin(), m_Objects.end(),
                                    [id](const SceneObject& o) { return o.Id == id; });
            return it != m_Objects.end() ? &*it : nullptr;
        }

        [[nodiscard]] const std::vector<SceneObject>& GetObjects() const { return m_Objects; }

        // Physics (and nothing else) needs to mutate objects in bulk each
        // frame; kept separate from FindObject so read-only callers (the
        // renderer, the UI list) can't accidentally reach for it.
        [[nodiscard]] std::vector<SceneObject>& GetObjectsMutable() { return m_Objects; }

        // Closest hit in the whole scene, or nullopt. Shared by the renderer
        // (primary rays) and the UI (click-to-pick), so there's exactly one
        // place that knows how to walk the object list for a hit test.
        [[nodiscard]] std::optional<HitRecord> Raycast(const Ray& ray) const
        {
            std::optional<HitRecord> closest;
            float closestDistance = std::numeric_limits<float>::infinity();
            for (const SceneObject& object : m_Objects)
                if (auto hit = object.Intersect(ray, closestDistance))
                {
                    closestDistance = hit->Distance;
                    closest = hit;
                }
            return closest;
        }

        // True if anything blocks the ray before maxDistance — used for shadow tests.
        [[nodiscard]] bool RaycastAny(const Ray& ray, float maxDistance) const
        {
            for (const SceneObject& object : m_Objects)
                if (auto hit = object.Intersect(ray, maxDistance))
                    return true;
            return false;
        }

        // --- Light & camera --------------------------------------------------
        Vec3   LightPosition{ 5.0f, 10.0f, -3.0f };
        Camera SceneCamera;

    private:
        void LoadDefaultScene()
        {
            const MaterialID red   = AddMaterial({ .Name = "Red",   .Color = Vec3(1.0f, 0.2f, 0.2f), .Reflectivity = 0.1f, .Specular = 0.5f, .Shininess = 32.0f });
            const MaterialID green = AddMaterial({ .Name = "Green", .Color = Vec3(0.2f, 1.0f, 0.2f), .Reflectivity = 0.0f, .Specular = 0.3f, .Shininess = 16.0f });
            const MaterialID blue  = AddMaterial({ .Name = "Blue",  .Color = Vec3(0.8f, 0.8f, 1.0f), .Reflectivity = 0.5f, .Specular = 0.8f, .Shininess = 64.0f });
            const MaterialID gray  = AddMaterial({ .Name = "Gray",  .Color = Vec3(0.9f, 0.9f, 0.9f), .Reflectivity = 0.3f, .Specular = 0.4f, .Shininess = 24.0f });

            AddSphere(Vec3(0.0f, -0.5f, 0.0f), 1.0f,  red,   "Sphere 1");
            AddSphere(Vec3(1.5f, 0.0f, 1.0f),  0.6f,  green, "Sphere 2");

            AddBox(Vec3(-2.1f, -1.0f, 0.5f), Vec3(-0.9f, 0.2f, 1.7f), blue, "Box 1");
            AddBox(Vec3(2.1f, 1.0f, -0.5f), Vec3(0.9f, -0.2f, -1.7f), green, "Box 2");

            AddPlane(Vec3(0.0f, -1.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f), gray, "Ground");
        }

        std::vector<SceneObject> m_Objects;
        std::vector<Material>    m_Materials;
        ObjectID   m_NextObjectID   = 0;
        MaterialID m_NextMaterialID = 0;
    };
}
