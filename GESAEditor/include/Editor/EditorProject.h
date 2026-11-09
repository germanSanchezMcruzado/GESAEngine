#pragma once
#include <nlohmann/json.hpp>
namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Structure that contains the information of the project organization.
		/// It is responsible of loading the project from a folder,and saving it to the system again
		/// The regenerateProjectFiles dumps those states onto the different files ( to be sure everything is ok you should call parseFirst)
		/// parseProjectFiles reads all the actual generates files and all te files information to the update the structure.
		/// </summary>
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
				const nlohmann::json& getEngineConfig() const;

			private:
				nlohmann::json _engineConfig;
				nlohmann::json _editorConfig;
				std::string _projectFolder;
				std::string _projectName;
				std::vector<std::string> _sourceCodeFiles;

				bool _init = false;
		};
	}
}