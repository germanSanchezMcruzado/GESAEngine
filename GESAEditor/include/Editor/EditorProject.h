#pragma once
#include <nlohmann/json.hpp>
namespace GESA
{
	namespace Editor
	{
		class EditorProject
		{
			public:
				EditorProject() = default;

				bool openProject(const std::string& gesaFilePath);
				bool createProject(const std::string& projectFolder, const std::string& projectName);

				//checks scenes validation, engine last dir and actual dir and folder configuration
				bool isValid();


				void regenerateProjectFiles();
				void parseProjectFiles();

				const std::string& getProjectFolder();

			private:
				nlohmann::json _engineConfig;
				nlohmann::json _editorConfig;
				std::string _projectFolder;
				std::string _projectName;
				std::vector<std::string> _sourceCodeFiles;
				std::vector<std::string> _scenesFiles;

				bool _init = false;
		};
	}
}