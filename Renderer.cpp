
#include "include/Renderer.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <random>
#include <thread>

namespace RT
{
    namespace
    {
        constexpr float kShadowEpsilon = 1e-3f;
        constexpr float kGamma         = 2.2f;

        float RandomUnitFloat()
        {
            // thread_local: each render worker gets its own generator, so
            // samples stay independent without any locking.
            thread_local std::mt19937 engine{ std::random_device{}() };
            thread_local std::uniform_real_distribution<float> distribution(0.0f, 1.0f);
            return distribution(engine);
        }
    }

    Vec3 Renderer::BackgroundColor(const Ray& ray)
    {
        const float t = 0.5f * (ray.Direction.y + 1.0f);
        return (1.0f - t) * Vec3(1.0f, 1.0f, 1.0f) + t * Vec3(0.5f, 0.7f, 1.0f);
    }

    Vec3 Renderer::TraceRay(const Ray& ray, const Scene& scene, int depth) const
    {
        if (depth <= 0)
            return BackgroundColor(ray);

        std::optional<HitRecord> closestHit;
        float closestDistance = std::numeric_limits<float>::infinity();

        for (const SceneObject& object : scene.GetObjects())
        {
            if (auto hit = object.Intersect(ray, closestDistance))
            {
                closestDistance = hit->Distance;
                closestHit = hit;
            }
        }

        if (!closestHit)
            return BackgroundColor(ray);

        const Material* material = scene.FindMaterial(closestHit->MaterialId);
        if (!material)
            return BackgroundColor(ray);

        const Vec3 toLight          = scene.LightPosition - closestHit->Point;
        const float lightDistanceSq = toLight.Dot(toLight);
        const Vec3 lightDir         = toLight.Normalized();

        // Shadow test: any sphere between the hit point and the light blocks it.
        float shadow = 1.0f;
        const Ray shadowRay(closestHit->Point + closestHit->Normal * kShadowEpsilon, lightDir);
        for (const SceneObject& object : scene.GetObjects())
        {
            if (auto shadowHit = object.Intersect(shadowRay, std::numeric_limits<float>::infinity()))
            {
                if (shadowHit->Distance * shadowHit->Distance < lightDistanceSq)
                {
                    shadow = 0.2f;
                    break;
                }
            }
        }

        const Vec3  ambient = 0.1f * material->Color;
        const float diffuse = std::max(0.0f, closestHit->Normal.Dot(lightDir));

        const Vec3  viewDir        = (ray.Origin - closestHit->Point).Normalized();
        const Vec3  reflectedLight = lightDir - 2.0f * closestHit->Normal * closestHit->Normal.Dot(lightDir);
        const float specularTerm   = std::pow(std::max(0.0f, viewDir.Dot(reflectedLight)), material->Shininess);
        const Vec3  specular       = Vec3(1.0f, 1.0f, 1.0f) * specularTerm * material->Specular;

        const Vec3 local = ambient + material->Color * diffuse * shadow + specular;

        if (material->Reflectivity <= 0.0f)
            return local;

        const Vec3 reflectDir = ray.Direction - 2.0f * closestHit->Normal * closestHit->Normal.Dot(ray.Direction);
        const Ray  reflectRay(closestHit->Point + closestHit->Normal * kShadowEpsilon, reflectDir);
        const Vec3 reflection = TraceRay(reflectRay, scene, depth - 1) * material->Reflectivity;

        return local * (1.0f - material->Reflectivity) + reflection;
    }

    std::vector<std::uint8_t> Renderer::Render(const Scene& scene, const RenderSettings& settings) const
    {
        std::vector<std::uint8_t> pixels(static_cast<std::size_t>(settings.Width) * settings.Height * 3);

        const auto renderRows = [&](int startRow, int endRow)
        {
            for (int y = startRow; y < endRow; ++y)
            {
                for (int x = 0; x < settings.Width; ++x)
                {
                    Vec3 color;
                    for (int s = 0; s < settings.SamplesPerPixel; ++s)
                    {
                        const float u = 2.0f * (x + RandomUnitFloat()) / static_cast<float>(settings.Width)  - 1.0f;
                        const float v = 1.0f - 2.0f * (y + RandomUnitFloat()) / static_cast<float>(settings.Height);
                        const Ray ray = scene.SceneCamera.GenerateRay(u, v);
                        color += TraceRay(ray, scene, settings.MaxDepth);
                    }
                    color = color / static_cast<float>(settings.SamplesPerPixel);

                    color.x = std::pow(std::clamp(color.x, 0.0f, 1.0f), 1.0f / kGamma);
                    color.y = std::pow(std::clamp(color.y, 0.0f, 1.0f), 1.0f / kGamma);
                    color.z = std::pow(std::clamp(color.z, 0.0f, 1.0f), 1.0f / kGamma);

                    const std::size_t index = (static_cast<std::size_t>(y) * settings.Width + x) * 3;
                    pixels[index + 0] = static_cast<std::uint8_t>(color.x * 255.0f + 0.5f);
                    pixels[index + 1] = static_cast<std::uint8_t>(color.y * 255.0f + 0.5f);
                    pixels[index + 2] = static_cast<std::uint8_t>(color.z * 255.0f + 0.5f);
                }
            }
        };

        // Split the image into row bands, one per hardware thread.
        const unsigned int threadCount  = std::max(1u, std::thread::hardware_concurrency());
        const int rowsPerThread = std::max(1, settings.Height / static_cast<int>(threadCount));

        std::vector<std::thread> workers;
        workers.reserve(threadCount);

        int row = 0;
        for (unsigned int i = 0; i < threadCount && row < settings.Height; ++i)
        {
            const int endRow = (i == threadCount - 1) ? settings.Height : std::min(settings.Height, row + rowsPerThread);
            workers.emplace_back(renderRows, row, endRow);
            row = endRow;
        }

        for (std::thread& worker : workers)
            worker.join();

        return pixels;
    }
}
