#pragma once

namespace GESA
{
    class Engine;

    // Base interface representing the lifecycle of a system within the engine.
    class ISystem
    {
        public:
            virtual ~ISystem() = default;

            virtual void onInit() = 0;       //sets up the system
            virtual void onUpdate() = 0; // update internal state each frame
            virtual void onDestroy() = 0;    // release resources 
    };
}
