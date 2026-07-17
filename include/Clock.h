
#pragma once

#include <chrono>

namespace RT
{
    // Wall-clock delta-time source for the simulation loop.
    class Clock
    {
    public:
        Clock() : m_Last(std::chrono::steady_clock::now()) {}

        // Seconds elapsed since the last call to Tick().
        [[nodiscard]] float Tick()
        {
            const auto now = std::chrono::steady_clock::now();
            const float dt = std::chrono::duration<float>(now - m_Last).count();
            m_Last = now;
            return dt;
        }

    private:
        std::chrono::steady_clock::time_point m_Last;
    };
}
