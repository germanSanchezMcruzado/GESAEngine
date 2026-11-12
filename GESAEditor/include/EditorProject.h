#pragma once

#include <string>

namespace GESA
{
	namespace Editor
	{
		class EditorProject
		{
			public:

				EditorProject();
				~EditorProject() = default;

				bool create(const std::string& folderPath, const std::string& projectName);
				bool open(const std::string& gesaFilePath);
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

				std::string _projectName;
				std::string _projectPath;
				std::string _enginePath;
				std::string _configPath;
				std::string _gesaFilePath;
				bool _open;
		};
	}
}
