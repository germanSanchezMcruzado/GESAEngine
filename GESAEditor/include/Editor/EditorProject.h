#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Project data and serialization.
		/// Owns the in-memory representation of .gesa, engineConfig.json and source file list.
		/// save() writes the current state to disk. updateScenesConfig() merges runtime scene data
		/// into the config before saving.
		/// </summary>
		class EditorProject
		{
			public:
				EditorProject() = default;

				// Project lifecycle
				bool createProject(const std::string& projectFolder, const std::string& projectName);
				bool openProject(const std::string& gesaFilePath);
				bool isValid();

				// Serialization
				void save();
				void parseProjectFiles();
				void updateScenesConfig(const nlohmann::json& runtimeScenes);

				// Getters
				const std::string& getProjectFolder() const;
				const std::string& getProjectName() const;
				const nlohmann::json& getEngineConfig() const;

			private:
				static std::string readFile(const std::string& path);
				static bool writeFile(const std::string& path, const std::string& content);

				void createDefaultScaffold();
				void generateCMakeLists();
				nlohmann::json buildDefaultEngineConfig(const std::string& projectName);

				nlohmann::json _engineConfig;
				nlohmann::json _editorConfig;
				std::string _projectFolder;
				std::string _projectName;
				std::vector<std::string> _sourceCodeFiles;
				bool _init = false;
		};
	}
}
