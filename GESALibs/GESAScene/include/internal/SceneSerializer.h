// SceneSerializer.h
#pragma once

#include <nlohmann/json.hpp>

namespace GESA
{
    namespace Scene
    {
        class Scene;

        /// <summary>
        /// Class that handles the serializing and deserializing of Scenes.
        /// A scene must follow the following json structure:
        /// {
        ///     "bi": uint64,
        ///     "name": string,
        ///     "gameObjects": [
        ///         {
        ///             "name": string,
        ///             "id": uint64,
        ///             "components": [
        ///                 { "type": string, ...properties }
        ///             ]
        ///         }
        ///     ]
        /// }
        /// 
        /// Components are deserialized using Serial::deserialize for their specific properties.
        /// ResourceRef properties are stored as string paths and loaded via Resources on deserialization.
        /// </summary>
        class SceneSerializer
        {
            public:
                static void deserialize(const nlohmann::json& input, Scene* scene);
                static nlohmann::json serialize(Scene* scene); 

            private:
                friend class Scene;
        };
    }
}