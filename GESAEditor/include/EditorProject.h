#pragma once
#include <filesystem>
#include <nlohmann/json.hpp>

#include "interfaces/IInput.h"
#include "interfaces/IWindow.h"

namespace GESA
{
	namespace Editor
	{
		class EditorProject
		{
			public:

				EditorProject();
				~EditorProject();

				bool create(const std::filesystem::path& folderPath, const std::string& projectName);
				bool open(const std::filesystem::path& gesaFilePath);

				//dumps the configuration of the systems and managers to write the config file, does not save scenes or actual modifications
				//those parts must be saved apart
				bool save();

				void close();

				bool validate() const;
				bool isOpen() const;

				const std::string& getProjectName() const;
				const std::filesystem::path& getProjectPath() const;
				const std::filesystem::path& getEnginePath() const;
				const std::filesystem::path& getConfigPath() const;

			private:

				bool copyTemplate(const std::filesystem::path& destPath, const std::string& projectName);
				bool replacePlaceholders(const std::filesystem::path& filePath, const std::string& projectName, const std::filesystem::path& enginePath);
				std::filesystem::path getEditorEnginePath() const;

				nlohmann::json getInputConfig();
				nlohmann::json getSceneConfig();
				nlohmann::json getLoggingConfig();
				nlohmann::json getWindowingConfig();

				Input::InputConfig _lastInputConfig; //depends on the last applied config
				Windowing::WindowingConfig _lastWindowingConfig; //depends on the last applied config

				std::string _projectName;
				std::filesystem::path _projectPath;
				std::filesystem::path _enginePath;
				std::filesystem::path _configPath;
				std::filesystem::path _gesaFilePath;
				bool _open;

				unsigned int _saveSID;
				unsigned int _settingsAppliedSID;
		};
	}
}