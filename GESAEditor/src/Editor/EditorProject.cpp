#include <filesystem>
#include <fstream>

#include "Editor/EditorProject.h"
#include "Editor/EditorState.h"
#include "interfaces/Log.h"

namespace GESA
{
	namespace Editor
	{
		// ---- File helpers ----

		std::string EditorProject::readFile(const std::string& path)
		{
			std::ifstream input(path);
			if (!input.is_open())
			{
				GESA_ERROR("EditorProject::readFile - Could not open: " + path);
				return "";
			}

			std::string content((std::istreambuf_iterator<char>(input)),
			std::istreambuf_iterator<char>());
			input.close();
			return content;
		}

		bool EditorProject::writeFile(const std::string& path, const std::string& content)
		{
			std::ofstream output(path);
			if (!output.is_open())
			{
				GESA_ERROR("EditorProject::writeFile - Could not write: " + path);
				return false;
			}

			output << content;
			output.close();
			return true;
		}

		// ---- Default config ----

		nlohmann::json EditorProject::buildDefaultEngineConfig(const std::string& projectName)
		{
			nlohmann::json config;
			config["engine"]["logging"]["log_level"] = "verbose";

			config["engine"]["rendering"]["window_system"] = "GLFWWindowSystem";
			config["engine"]["rendering"]["windows"] = nlohmann::json::array({
				{{"name", "main"}, {"width", 1920}, {"height", 1080}, {"title", projectName}}
			});

			config["engine"]["input"]["input_systems"] = {"GLFWInputProvider"};

			config["engine"]["scenes"]["maxGoId"] = 0;
			config["engine"]["scenes"]["defaultSceneIndex"] = 0;
			config["engine"]["scenes"]["scenes"] = nlohmann::json::array({
				{ {"bi", 0}, {"name", "default"}, {"path", "data/default.scene"} }
			});

			return config;
		}

		// ---- Default scaffold ----

		void EditorProject::createDefaultScaffold()
		{
			std::string mainCpp = std::string("#include \"interface/GESA.h\"\n\n")
				+ "int main()\n"
				+ "{\n"
				+ "    GESA::init();\n"
				+ "    while(GESA::run())\n"
				+ "    {\n"
				+ "    }\n"
				+ "    GESA::shutdown();\n"
				+ "    return 0;\n"
				+ "}\n";

			writeFile(_projectFolder + "/src/main.cpp", mainCpp);

			nlohmann::json defaultScene;
			defaultScene["bi"] = 0;
			defaultScene["name"] = "default";
			defaultScene["gameObjects"] = nlohmann::json::array();
			writeFile(_projectFolder + "/data/default.scene", defaultScene.dump(4));
		}

		// ---- CMake generation (single source of truth) ----

		void EditorProject::generateCMakeLists()
		{
			std::string enginePath = _editorConfig.value("enginePath", EditorState::getEnginePath());

			std::string cmake = std::string("cmake_minimum_required(VERSION 3.20)\n")
				+ "project(" + _projectName + ")\n\n"
				+ "add_subdirectory(\"" + enginePath + "\" engine_build)\n\n"
				+ "add_executable(" + _projectName + "\n";

			for (const std::string& src : _sourceCodeFiles)
			{
				std::string ext = std::filesystem::path(src).extension().string();
				if (ext == ".cpp")
				{
					cmake += "    " + src + "\n";
				}
			}

			cmake += ")\n\n"
				+ std::string("target_include_directories(") + _projectName + " PRIVATE\n"
				+ "    ${CMAKE_CURRENT_SOURCE_DIR}/include\n"
				+ ")\n\n"
				+ std::string("target_link_libraries(") + _projectName + " PRIVATE\n"
				+ "    GESAEngine\n"
				+ ")\n\n"
				+ std::string("add_custom_command(TARGET ") + _projectName + " POST_BUILD\n"
				+ "    COMMAND ${CMAKE_COMMAND} -E copy_directory\n"
				+ "        ${CMAKE_CURRENT_SOURCE_DIR}/data\n"
				+ "        $<TARGET_FILE_DIR:" + _projectName + ">/data\n"
				+ "    COMMAND ${CMAKE_COMMAND} -E copy\n"
				+ "        ${CMAKE_CURRENT_SOURCE_DIR}/engineConfig.json\n"
				+ "        $<TARGET_FILE_DIR:" + _projectName + ">/engineConfig.json\n"
				+ ")\n";

			writeFile(_projectFolder + "/CMakeLists.txt", cmake);
		}

		// ---- Create ----

		bool EditorProject::createProject(const std::string& projectFolder, const std::string& projectName)
		{
			std::string projectPath = projectFolder + "/" + projectName;

			// Create directory structure
			if (!std::filesystem::create_directory(projectPath))
			{
				GESA_ERROR("EditorProject::createProject - Could not create: " + projectPath);
				return false;
			}

			if (!std::filesystem::create_directory(projectPath + "/src") ||
			    !std::filesystem::create_directory(projectPath + "/include") ||
			    !std::filesystem::create_directory(projectPath + "/data"))
			{
				GESA_ERROR("EditorProject::createProject - Could not create subfolders");
				return false;
			}

			_projectFolder = projectPath;
			_projectName = projectName;

			// Editor config
			_editorConfig = nlohmann::json();
			_editorConfig["projectName"] = projectName;
			_editorConfig["enginePath"] = EditorState::getEnginePath();

			// Engine config with defaults
			_engineConfig = buildDefaultEngineConfig(projectName);

			// Scaffold files (main.cpp, default scene)
			createDefaultScaffold();

			// Initial source file list
			_sourceCodeFiles.clear();
			_sourceCodeFiles.push_back("src/main.cpp");

			_init = true;

			// Write all config files to disk
			save();

			GESA_LOG("EditorProject::createProject - Created: " << projectPath);
			return true;
		}

		// ---- Open ----

		bool EditorProject::openProject(const std::string& gesaFilePath)
		{
			// Read .gesa
			std::string gesaContent = readFile(gesaFilePath);
			if (gesaContent.empty())
			{
				return false;
			}

			try
			{
				_editorConfig = nlohmann::json::parse(gesaContent);
			}
			catch (const nlohmann::json::parse_error& e)
			{
				GESA_ERROR("EditorProject::openProject - Failed to parse .gesa: " + std::string(e.what()));
				return false;
			}

			std::filesystem::path gesaPath(gesaFilePath);
			_projectFolder = gesaPath.parent_path().string();
			_projectName = _editorConfig.value("projectName", "unnamed");

			// Read engineConfig.json
			std::string configContent = readFile(_projectFolder + "/engineConfig.json");
			if (configContent.empty())
			{
				return false;
			}

			try
			{
				_engineConfig = nlohmann::json::parse(configContent);
			}
			catch (const nlohmann::json::parse_error& e)
			{
				GESA_ERROR("EditorProject::openProject - Failed to parse engineConfig.json: " + std::string(e.what()));
				return false;
			}

			if (!isValid())
			{
				return false;
			}

			parseProjectFiles();
			_init = true;

			GESA_LOG("EditorProject::openProject - Opened: " << _projectFolder);
			return true;
		}

		// ---- Validate ----

		bool EditorProject::isValid()
		{
			if (!std::filesystem::exists(_projectFolder) || !std::filesystem::is_directory(_projectFolder))
			{
				GESA_ERROR("EditorProject::isValid - Folder missing: " + _projectFolder);
				return false;
			}

			if (!std::filesystem::exists(_projectFolder + "/src") ||
			    !std::filesystem::exists(_projectFolder + "/include") ||
			    !std::filesystem::exists(_projectFolder + "/data"))
			{
				GESA_ERROR("EditorProject::isValid - Missing src/, include/ or data/");
				return false;
			}

			if (!_engineConfig.contains("engine"))
			{
				GESA_ERROR("EditorProject::isValid - engineConfig.json missing 'engine' section");
				return false;
			}

			std::string enginePath = _editorConfig.value("enginePath", "");
			if (enginePath.empty() || !std::filesystem::exists(enginePath) || enginePath != EditorState::getEnginePath())
			{
				GESA_ERROR("EditorProject::isValid - Engine path mismatch or missing: " + enginePath);
				return false;
			}

			if (!std::filesystem::exists(enginePath + "/GESALibs"))
			{
				GESA_ERROR("EditorProject::isValid - Missing GESALibs/: " + enginePath);
				return false;
			}

			return true;
		}

		// ---- Save (writes current in-memory state to disk) ----

		void EditorProject::save()
		{
			if (!_init)
			{
				return;
			}

			writeFile(_projectFolder + "/" + _projectName + ".gesa", _editorConfig.dump(4));
			writeFile(_projectFolder + "/engineConfig.json", _engineConfig.dump(4));
			generateCMakeLists();

			GESA_LOG("EditorProject::save - Saved: " << _projectName);
		}

		void EditorProject::updateScenesConfig(const nlohmann::json& runtimeScenes)
		{
			// Merge runtime scene data into engineConfig.
			// "path" is preserved from the original config (it's an editor-only field).
			nlohmann::json& scenes = _engineConfig["engine"]["scenes"];
			scenes["maxGoId"] = runtimeScenes.value("maxGoId", (uint64_t)0);
			scenes["defaultSceneIndex"] = runtimeScenes.value("defaultSceneIndex", (uint64_t)0);
			scenes["scenes"] = runtimeScenes.value("scenes", nlohmann::json::array());
		}

		// ---- Parse source files ----

		void EditorProject::parseProjectFiles()
		{
			_sourceCodeFiles.clear();

			std::string srcPath = _projectFolder + "/src";
			if (std::filesystem::exists(srcPath))
			{
				for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(srcPath))
				{
					if (entry.is_regular_file())
					{
						std::string ext = entry.path().extension().string();
						if (ext == ".cpp" || ext == ".h" || ext == ".hpp")
						{
							std::filesystem::path relative = std::filesystem::relative(entry.path(), _projectFolder);
							_sourceCodeFiles.push_back(relative.string());
						}
					}
				}
			}

			std::string includePath = _projectFolder + "/include";
			if (std::filesystem::exists(includePath))
			{
				for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(includePath))
				{
					if (entry.is_regular_file())
					{
						std::string ext = entry.path().extension().string();
						if (ext == ".h" || ext == ".hpp")
						{
							std::filesystem::path relative = std::filesystem::relative(entry.path(), _projectFolder);
							_sourceCodeFiles.push_back(relative.string());
						}
					}
				}
			}

			GESA_LOG("EditorProject::parseProjectFiles - " << _sourceCodeFiles.size() << " source files");
		}

		// ---- Getters ----

		const std::string& EditorProject::getProjectFolder() const { return _projectFolder; }
		const std::string& EditorProject::getProjectName() const { return _projectName; }
		const nlohmann::json& EditorProject::getEngineConfig() const { return _engineConfig; }
	}
}
