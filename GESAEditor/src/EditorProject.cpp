#include <fstream>
#include <sstream>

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
#include "interfaces/EventBus.h"
#include "EditorEvents.h"
#include "GESA.h"

#include "Scenes.h"

namespace GESA
{
	namespace Editor
	{
		EditorProject::EditorProject() : _open(false)
		{
			_saveSID = GESA::Event::EventBus::subscribe<GESA::Editor::Event::ProjectSavedEvent>( std::function<void(const GESA::Editor::Event::ProjectSavedEvent&)>([this](const GESA::Editor::Event::ProjectSavedEvent& e) {
				save();
				GESA_LOG("Project saved!");
			}));

			_settingsAppliedSID = GESA::Event::EventBus::subscribe<GESA::Editor::Event::SettingsAppliedEvent>( std::function<void(const GESA::Editor::Event::SettingsAppliedEvent&)>([this](const GESA::Editor::Event::SettingsAppliedEvent& e) {
				_lastInputConfig = e.inputConfig;
				_lastWindowingConfig = e.windowingConfig;
				GESA_LOG("Configuration applied");
			}));
		}

		EditorProject::~EditorProject()
		{
			GESA::Event::EventBus::unsubscribe<GESA::Editor::Event::ProjectSavedEvent>(_saveSID);
			GESA::Event::EventBus::unsubscribe<GESA::Editor::Event::SettingsAppliedEvent>(_settingsAppliedSID);
		}

		bool EditorProject::create(const std::filesystem::path& folderPath, const std::string& projectName)
		{
			std::filesystem::path projectDir = folderPath / projectName;

			if (std::filesystem::exists(projectDir))
			{
				GESA_ERROR("Project directory already exists: " + projectDir.string());
				return false;
			}

			if (!copyTemplate(projectDir, projectName))
			{
				GESA_ERROR("Failed to copy template to: " + projectDir.string());
				return false;
			}

			std::filesystem::path enginePath = getEditorEnginePath();
			if (enginePath.empty())
			{
				GESA_ERROR("Failed to resolve engine path");
				return false;
			}

			// Rename template .gesa file first
			std::filesystem::path templateGesa = projectDir / "TemplateProject.gesa";
			std::filesystem::path gesaFile = projectDir / (projectName + ".gesa");
			if (std::filesystem::exists(templateGesa))
			{
				std::filesystem::rename(templateGesa, gesaFile);
			}

			// Now replace placeholders in the renamed/existing files
			std::filesystem::path cmakeFile = projectDir / "CMakeLists.txt";
			std::filesystem::path configFile = projectDir / "engineConfig.json";

			replacePlaceholders(gesaFile, projectName, enginePath);
			replacePlaceholders(cmakeFile, projectName, enginePath);
			replacePlaceholders(configFile, projectName, enginePath);

			return open(gesaFile);
		}

		bool EditorProject::open(const std::filesystem::path& gesaFilePath)
		{
			if (_open)
			{
				close();
			}

			if (!std::filesystem::exists(gesaFilePath))
			{
				GESA_ERROR("Project file does not exist: " + gesaFilePath.string());
				return false;
			}

			std::ifstream file(gesaFilePath);
			if (!file.is_open())
			{
				GESA_ERROR("Failed to open project file: " + gesaFilePath.string());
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

			_gesaFilePath = gesaFilePath.lexically_normal();
			_projectName = gesa["projectName"].get<std::string>();
			_enginePath = std::filesystem::path(gesa["enginePath"].get<std::string>()).lexically_normal();
			_projectPath = gesaFilePath.parent_path().lexically_normal();
			_configPath = (_projectPath / "engineConfig.json").lexically_normal();

			if (!validate())
			{
				return false;
			}

			_open = true;
			GESA_LOG("Project opened: " + _projectName);
			return true;
		}

		//when we want to save the project we need to save the config file, as the main managers contains the truth of the editor project
		//saving does not compile or modify the .gesa file, nor the cmake files.
		bool EditorProject::save()
		{
			if (!_open)
			{
				GESA_WARNING("No project open to save");
				return false;
			}

			nlohmann::json engineConfig;

			engineConfig["engine"] = nlohmann::json();

			//we get the systems config
			engineConfig["engine"]["input"] = getInputConfig();
			engineConfig["engine"]["logging"] = getLoggingConfig();
			engineConfig["engine"]["rendering"] = getWindowingConfig();
			engineConfig["engine"]["scenes"] = getSceneConfig();

			//now we must save them
			std::ofstream oFileStream(_configPath, std::ofstream::out | std::ofstream::trunc);

			if (!oFileStream.is_open())
			{
				GESA_WARNING("EditorProject::save - could not save project, config file does not exist");
			}

			oFileStream << engineConfig.dump(4);

			oFileStream.close();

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
				GESA_ERROR("Project path does not exist: " + _projectPath.string());
				return false;
			}

			if (!std::filesystem::exists(_configPath))
			{
				GESA_ERROR("Engine config not found: " + _configPath.string());
				return false;
			}

			if (!std::filesystem::exists(_enginePath))
			{
				GESA_ERROR("Engine path not found: " + _enginePath.string());
				return false;
			}

			std::filesystem::path expectedEngine = getEditorEnginePath().lexically_normal();

			if (!expectedEngine.empty() && _enginePath != expectedEngine)
			{
				GESA_ERROR("Project engine path differs from editor engine path");
				GESA_ERROR("  Project:  " + _enginePath.string());
				GESA_ERROR("  Editor:   " + expectedEngine.string());
				return false;
			}

			if (!std::filesystem::exists(_projectPath / "src/main.cpp"))
			{
				GESA_ERROR("Missing src/main.cpp in project");
				return false;
			}

			if (!std::filesystem::exists(_projectPath / "data"))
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

		//returns the project name (no path)
		const std::string& EditorProject::getProjectName() const
		{
			return _projectName;
		}

		//returns the ABSOLUTE project path
		const std::filesystem::path& EditorProject::getProjectPath() const
		{
			return _projectPath;
		}

		//returns the ABSOLUTE engine path
		const std::filesystem::path& EditorProject::getEnginePath() const
		{
			return _enginePath;
		}

		//returns the ABSOLUTE configPath
		const std::filesystem::path& EditorProject::getConfigPath() const
		{
			return _configPath;
		}

		bool EditorProject::copyTemplate(const std::filesystem::path& destPath, const std::string& projectName)
		{
			std::filesystem::path enginePath = getEditorEnginePath();
			if (enginePath.empty()) return false;

			std::filesystem::path templatePath = enginePath / "GESAEditor/resources/templates/TemplateProject";

			if (!std::filesystem::exists(templatePath))
			{
				GESA_ERROR("Template not found: " + templatePath.string());
				return false;
			}

			std::filesystem::copy(templatePath, destPath, std::filesystem::copy_options::recursive);

			std::filesystem::copy(enginePath / "vcpkg.json", destPath / "vcpkg.json", std::filesystem::copy_options::overwrite_existing);

			return true;
		}

		bool EditorProject::replacePlaceholders(const std::filesystem::path& filePath, const std::string& projectName, const std::filesystem::path& enginePath)
		{
			if (!std::filesystem::exists(filePath)) return false;

			std::ifstream inFile(filePath);
			if (!inFile.is_open()) return false;

			std::stringstream buffer;
			buffer << inFile.rdbuf();
			inFile.close();

			std::string content = buffer.str();

			// generic_string() already uses forward slashes, no manual replacement needed
			std::string normalizedEnginePath = enginePath.generic_string();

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

		std::filesystem::path EditorProject::getEditorEnginePath() const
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
				return engineRoot;
			}

			GESA_WARNING("Could not resolve engine path from exe location");
			return {};
		}

		nlohmann::json EditorProject::getInputConfig()
		{
			nlohmann::json inputConfig;
			inputConfig["input_systems"] = nlohmann::json::array();

			for (const std::string& provider : _lastInputConfig.inputProviders)
			{
				inputConfig["input_systems"].push_back(provider);
			}

			return inputConfig;
		}

		nlohmann::json EditorProject::getSceneConfig()
		{
			nlohmann::json sceneConfigJSON;

			Scene::ScenesConfig scenesConfigDump = Scene::Scenes::dumpConfig();

			sceneConfigJSON["defaultSceneIndex"] = scenesConfigDump.defaultSceneIndex;
			sceneConfigJSON["maxGoId"] = scenesConfigDump.maxGoId;

			sceneConfigJSON["scenes"] = nlohmann::json::array();

			for (int i = 0; i < scenesConfigDump.scenes.size(); i++)
			{
				nlohmann::json sceneEntry;
				Scene::SceneEntry& actual = scenesConfigDump.scenes[i];
				sceneEntry["bi"] = actual.buildIndex;
				sceneEntry["name"] = actual.name;
				sceneEntry["path"] = actual.path;

				sceneConfigJSON["scenes"].push_back(sceneEntry);
			}

			return sceneConfigJSON;
		}

		nlohmann::json EditorProject::getLoggingConfig()
		{
			nlohmann::json loggingConfig;

			std::string finalLoggingConfig = "none";

			switch (Logging::Log::getLevel())
			{
				case Logging::LogLevel::ERR:
					finalLoggingConfig = "err";
					break;

				case Logging::LogLevel::VERBOSE:
					finalLoggingConfig = "verbose";
					break;

				case Logging::LogLevel::WARN:
					finalLoggingConfig = "warn";
					break;

				case Logging::LogLevel::INFO:
					finalLoggingConfig = "info";
					break;
			}

			loggingConfig["log_level"] = finalLoggingConfig;

			return loggingConfig;
		}

		nlohmann::json EditorProject::getWindowingConfig()
		{
			nlohmann::json renderingConfig;

			renderingConfig["window_system"] = _lastWindowingConfig.windowSystemName;

			renderingConfig["windows"] = nlohmann::json::array();

			for (const Windowing::WindowConfig& wc : _lastWindowingConfig.windowsConfigurations)
			{
				nlohmann::json window;
				window["name"] = wc.name;
				window["title"] = wc.title;
				window["width"] = wc.width;
				window["height"] = wc.height;

				renderingConfig["windows"].push_back(window);
			}

			return renderingConfig;
		}
	}
}