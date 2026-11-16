#include <fstream>
#include <filesystem>
#include <sstream>
#include <nlohmann/json.hpp>

#ifdef _WIN32
    #include <windows.h>
#elif __linux__
    #include <unistd.h>
    #include <limits.h>
#elif __APPLE__
    #include <mach-o/dyld.h>
#endif

#include "EditorProject.h"
#include "interfaces/Log.h"
#include "GESA.h"

namespace GESA
{
	namespace Editor
	{
		EditorProject::EditorProject() : _open(false)
		{
		}

		bool EditorProject::create(const std::string& folderPath, const std::string& projectName)
		{
			std::string projectDir = folderPath + "/" + projectName;

			if (std::filesystem::exists(projectDir))
			{
				GESA_ERROR("Project directory already exists: " + projectDir);
				return false;
			}

			if (!copyTemplate(projectDir, projectName))
			{
				GESA_ERROR("Failed to copy template to: " + projectDir);
				return false;
			}

			std::string enginePath = getEditorEnginePath();
			if (enginePath.empty())
			{
				GESA_ERROR("Failed to resolve engine path");
				return false;
			}

			// Rename template .gesa file first
			std::string templateGesa = projectDir + "/TemplateProject.gesa";
			std::string gesaFile = projectDir + "/" + projectName + ".gesa";
			if (std::filesystem::exists(templateGesa))
			{
				std::filesystem::rename(templateGesa, gesaFile);
			}

			// Now replace placeholders in the renamed/existing files
			std::string cmakeFile = projectDir + "/CMakeLists.txt";
			std::string configFile = projectDir + "/engineConfig.json";

			replacePlaceholders(gesaFile, projectName, enginePath);
			replacePlaceholders(cmakeFile, projectName, enginePath);
			replacePlaceholders(configFile, projectName, enginePath);

			return open(gesaFile);
		}

		bool EditorProject::open(const std::string& gesaFilePath)
		{
			if (_open)
			{
				close();
			}

			if (!std::filesystem::exists(gesaFilePath))
			{
				GESA_ERROR("Project file does not exist: " + gesaFilePath);
				return false;
			}

			std::ifstream file(gesaFilePath);
			if (!file.is_open())
			{
				GESA_ERROR("Failed to open project file: " + gesaFilePath);
				return false;
			}

			std::stringstream buffer;
			buffer << file.rdbuf();
			file.close();

			nlohmann::json gesa;
			try
			{
				gesa = nlohmann::json::parse(buffer.str());
			}
			catch (nlohmann::json::parse_error& e)
			{
				GESA_ERROR("Failed to parse project file: " + std::string(e.what()));
				return false;
			}

			if (!gesa.contains("enginePath") || !gesa.contains("projectName"))
			{
				GESA_ERROR("Invalid .gesa file: missing enginePath or projectName");
				return false;
			}

			_gesaFilePath = gesaFilePath;
			_projectName = gesa["projectName"].get<std::string>();
			_enginePath = gesa["enginePath"].get<std::string>();
			_projectPath = std::filesystem::path(gesaFilePath).parent_path().string();
			_configPath = _projectPath + "/engineConfig.json";

			if (!validate())
			{
				return false;
			}

			_open = true;
			GESA_LOG("Project opened: " + _projectName);
			return true;
		}

		bool EditorProject::save()
		{
			if (!_open)
			{
				GESA_WARNING("No project open to save");
				return false;
			}

			// TODO: dump current engine state to engineConfig.json
			// via public API (dumpConfig from each system)

			GESA_LOG("Project saved: " + _projectName);
			return true;
		}

		void EditorProject::close()
		{
			if (!_open) return;

			GESA::shutdown();

			_projectName.clear();
			_projectPath.clear();
			_enginePath.clear();
			_configPath.clear();
			_gesaFilePath.clear();
			_open = false;

			GESA_LOG("Project closed");
		}

		bool EditorProject::validate() const
		{
			if (!std::filesystem::exists(_projectPath))
			{
				GESA_ERROR("Project path does not exist: " + _projectPath);
				return false;
			}

			if (!std::filesystem::exists(_configPath))
			{
				GESA_ERROR("Engine config not found: " + _configPath);
				return false;
			}

			if (!std::filesystem::exists(_enginePath))
			{
				GESA_ERROR("Engine path not found: " + _enginePath);
				return false;
			}

			std::string expectedEngine = getEditorEnginePath();
			for (size_t i = 0; i < expectedEngine.size(); i++)
			{
				if (expectedEngine[i] == '\\') expectedEngine[i] = '/';
			}
			if (!expectedEngine.empty() && _enginePath != expectedEngine)
			{
				GESA_ERROR("Project engine path differs from editor engine path");
				GESA_ERROR("  Project:  " + _enginePath);
				GESA_ERROR("  Editor:   " + expectedEngine);
				return false;
			}

			if (!std::filesystem::exists(_projectPath + "/src/main.cpp"))
			{
				GESA_ERROR("Missing src/main.cpp in project");
				return false;
			}

			if (!std::filesystem::exists(_projectPath + "/data"))
			{
				GESA_ERROR("Missing data/ directory in project");
				return false;
			}

			return true;
		}

		bool EditorProject::isOpen() const
		{
			return _open;
		}

		const std::string& EditorProject::getProjectName() const
		{
			return _projectName;
		}

		const std::string& EditorProject::getProjectPath() const
		{
			return _projectPath;
		}

		const std::string& EditorProject::getEnginePath() const
		{
			return _enginePath;
		}

		const std::string& EditorProject::getConfigPath() const
		{
			return _configPath;
		}

		bool EditorProject::copyTemplate(const std::string& destPath, const std::string& projectName)
		{
			std::string enginePath = getEditorEnginePath();
			if (enginePath.empty()) return false;

			std::string templatePath = enginePath + "/GESAEditor/resources/templates/TemplateProject";

			if (!std::filesystem::exists(templatePath))
			{
				GESA_ERROR("Template not found: " + templatePath);
				return false;
			}

			std::filesystem::copy(templatePath, destPath, std::filesystem::copy_options::recursive);

			std::filesystem::copy(std::filesystem::path(enginePath) / "vcpkg.json", std::filesystem::path(destPath)/"vcpkg.json",std::filesystem::copy_options::overwrite_existing);

			return true;
		}

		bool EditorProject::replacePlaceholders(const std::string& filePath, const std::string& projectName, const std::string& enginePath)
		{
			if (!std::filesystem::exists(filePath)) return false;

			std::ifstream inFile(filePath);
			if (!inFile.is_open()) return false;

			std::stringstream buffer;
			buffer << inFile.rdbuf();
			inFile.close();

			std::string content = buffer.str();

			// Normalize backslashes to forward slashes for JSON compatibility
			std::string normalizedEnginePath = enginePath;
			for (size_t i = 0; i < normalizedEnginePath.size(); i++)
			{
				if (normalizedEnginePath[i] == '\\') normalizedEnginePath[i] = '/';
			}

			// Replace ENGINE_PATH
			std::string enginePlaceholder = "ENGINE_PATH";
			size_t pos = content.find(enginePlaceholder);
			while (pos != std::string::npos)
			{
				content.replace(pos, enginePlaceholder.size(), normalizedEnginePath);
				pos = content.find(enginePlaceholder, pos + normalizedEnginePath.size());
			}

			// Replace PROJECT_NAME
			std::string namePlaceholder = "PROJECT_NAME";
			pos = content.find(namePlaceholder);
			while (pos != std::string::npos)
			{
				content.replace(pos, namePlaceholder.size(), projectName);
				pos = content.find(namePlaceholder, pos + projectName.size());
			}

			std::ofstream outFile(filePath);
			if (!outFile.is_open()) return false;

			outFile << content;
			outFile.close();
			return true;
		}

		std::string EditorProject::getEditorEnginePath() const
		{
			#ifdef _WIN32
				char buffer[MAX_PATH];
				GetModuleFileNameA(NULL, buffer, MAX_PATH);
			#elif __APPLE__
				char buffer[PATH_MAX];
				uint32_t bufSize = PATH_MAX;
				_NSGetExecutablePath(buffer, &bufSize);
			#elif __linux__
				char buffer[PATH_MAX];
				ssize_t len = readlink("/proc/self/exe", buffer, PATH_MAX);
				buffer[len] = '\0';
			#endif

			std::filesystem::path exePath(buffer);
			// Editor exe is in out/build/x64-Debug/GESAEditor/GESAEditor.exe
			// Engine root is ../../../../ from there
			std::filesystem::path engineRoot = exePath.parent_path().parent_path().parent_path().parent_path().parent_path();
			
			if (std::filesystem::exists(engineRoot / "GESAEngine"))
			{
				return engineRoot.string();
			}

			GESA_WARNING("Could not resolve engine path from exe location");
			return "";
		}
	}
}
