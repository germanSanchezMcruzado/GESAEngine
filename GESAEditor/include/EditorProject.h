#pragma once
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

				bool create(const std::string& folderPath, const std::string& projectName);
				bool open(const std::string& gesaFilePath);

				//dumps the configuration of the systems and managers to write the config file, does not save scenes or actual modifications
				//those parts must be saved apart
				bool save();

				void close();

				bool validate() const;
				bool isOpen() const;

				const std::string& getProjectName() const;
				const std::string& getProjectPath() const;
				const std::string& getEnginePath() const;
				const std::string& getConfigPath() const;

			private:

				bool copyTemplate(const std::string& destPath, const std::string& projectName);
				bool replacePlaceholders(const std::string& filePath, const std::string& projectName, const std::string& enginePath);
				std::string getEditorEnginePath() const;
				
				nlohmann::json getInputConfig();
				nlohmann::json getSceneConfig();
				nlohmann::json getLoggingConfig();
				nlohmann::json getWindowingConfig();

				Input::InputConfig _lastInputConfig; //depends on the last applied config
				Windowing::WindowingConfig _lastWindowingConfig; //depends on the last applied config

				std::string _projectName;
				std::string _projectPath;
				std::string _enginePath;
				std::string _configPath;
				std::string _gesaFilePath;
				bool _open;

				unsigned int _saveSID;
				unsigned int _settingsAppliedSID;
		};
	}
}
