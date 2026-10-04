#pragma once
#include <chrono>
#include <cstdint>

namespace GESA
{
    class Engine;

    namespace Time
    {
        class Time
        {
            public:
                static double deltaTime() { return _deltaTime; }
                static double fixedDeltaTime() { return _fixedDeltaTime; }
                static double elapsedTime() { return _elapsedTime; }
                static uint64_t frameCount() { return _frameCount; }

            private:
                friend class GESA::Engine;

                static void onUpdate()
                {
                    std::chrono::high_resolution_clock::time_point now = std::chrono::high_resolution_clock::now();
                    _deltaTime = std::chrono::duration<double>(now - _lastTime).count();
                    _lastTime = now;
                    _elapsedTime += _deltaTime;
                    _frameCount++;
                }

                static inline std::chrono::high_resolution_clock::time_point _lastTime = std::chrono::high_resolution_clock::now();
                static inline double _deltaTime = 0.0;
                static inline double _elapsedTime = 0.0;
                static inline double _fixedDeltaTime = 1.0 / 60.0;
                static inline uint64_t _frameCount = 0;
        };
    }
}