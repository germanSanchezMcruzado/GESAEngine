#pragma once
#include "IFileExtensionManager.h"

namespace GESA
{
    namespace Editor
    {
        /// <summary>
        /// Handles .comp virtual extension. A component is actually a (.h, .cpp) pair
        /// generated from templates with a placeholder replaced by the component name.
        /// Rename/move/remove operate on both files as a unit.
        /// </summary>
        class ComponentFileExtensionManager : public IFileExtensionManager
        {
            public:
                ComponentFileExtensionManager() = default;
                ~ComponentFileExtensionManager() = default;

                bool create(const std::filesystem::path& fileLocalPath) override;
                bool rename(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath) override;
                bool move(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath) override;
                bool open(const std::filesystem::path& fileLocalPath) override;
                bool remove(const std::filesystem::path& fileLocalPath) override;

            private:
                bool copyTemplateAndReplace(const std::filesystem::path& templatePath, const std::filesystem::path& destPath, const std::string& placeholder, const std::string& replacement);
        };
    }
}