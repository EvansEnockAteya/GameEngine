
#pragma once

#include "scene.h"

#include <cstdint>
#include <vector>

namespace RT
{
    struct RenderSettings
    {
        int Width           = 800;
        int Height          = 600;
        int SamplesPerPixel = 4;
        int MaxDepth        = 5;
    };

    // Stateless with respect to scene data — takes a Scene, hands back RGB8
    // pixels. Knows nothing about Qt, so it's testable and reusable on its own.
    class Renderer
    {
    public:
        [[nodiscard]] std::vector<std::uint8_t> Render(const Scene& scene, const RenderSettings& settings) const;

    private:
        [[nodiscard]] Vec3 TraceRay(const Ray& ray, const Scene& scene, int depth) const;
        [[nodiscard]] static Vec3 BackgroundColor(const Ray& ray);
    };
}
