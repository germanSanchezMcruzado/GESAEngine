#pragma once
#include <unordered_map>
#include <typeindex>
#include <functional>

#include "Panels/EditorPanel.h"

namespace GESA
{
    namespace Editor
    {
        /// <summary>
        /// Class that stores foreach std::type of panel a function that creates a new one, this is not used in a factory as the editor wont know all the panels
        /// that exist (if the user modifies the editor with this  he does not need to touch anything)
        /// these funcs are stored in a dict.
        /// </summary>
        class PanelsRegistry
        {
            public:
                template <typename T>
                static bool registerPanel();

                static std::unordered_map<std::type_index, std::function<EditorPanel*()>>& getRegistry();

            private:
                PanelsRegistry() = delete;
        };


        inline std::unordered_map<std::type_index, std::function<EditorPanel*()>>& PanelsRegistry::getRegistry()
        {
            static std::unordered_map<std::type_index, std::function<EditorPanel*()>> registry;
            return registry;
        }

        template <typename T>
        bool PanelsRegistry::registerPanel()
        {
            std::type_index type = std::type_index(typeid(T));
            if (getRegistry().find(type) != getRegistry().end())
            {
                return false;
            }
            getRegistry()[type] = []() -> EditorPanel* { return new T(); };
            return true;
        }
    }
}

#define REGISTER_EDITOR_PANEL(ClassName) \
    static inline bool _reg_panel_##ClassName = []() { \
        return GESA::Editor::PanelsRegistry::registerPanel<ClassName>(); \
    }();