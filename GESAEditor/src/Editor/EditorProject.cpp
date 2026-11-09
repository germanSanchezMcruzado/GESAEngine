#include <filesystem>
#include <fstream>

#include "Editor/EditorProject.h"
#include "Editor/EditorState.h"
#include "interfaces/Log.h"
#include "Scenes.h"

namespace GESA
{
	namespace Editor
	{
		//------ File helpers ------

		static std::string readFile(const std::string& path)
		{
			std::ifstream input(path);
			if (!input.is_open())
			{
				GESA_ERROR("Could not open file: " + path);
				return "";
			}

			std::string content((std::istreambuf_iterator<char>(input)),
			                     std::istreambuf_iterator<char>());
			input.close();
			return content;
		}

		static bool writeFile(const std::string& path, const std::string& content)
		{
			std::ofstream output(path);
			if (!output.is_open())
			{
				GESA_ERROR("Could not write file: " + path);
				return false;
			}

			output << content;
			output.close();
			return true;
		}

		//------ Create ------

		bool EditorProject::createProject(const std::string& projectFolder, const std::string& projectName)
		{
			//to create a project we must locate where all the engine's libs and projects are (to compile with them) this path is stored in the state manager
			//we need to set those variables in the CMakeLists to link with them.
			//a project will have the following structure:
			//ProjectApp/
			//    projectName.gesa
			//    src/
			//		main.cpp
			//    include/
			//    engine_config.json
			//    data/
			//		scenes/
			//			default.scene
			//    CMakeLists.txt

			std::string projectPath = projectFolder + "/" + projectName;
			if (!std::filesystem::create_directory(projectPath))
			{
				GESA_ERROR("Could not create project directory: " + projectPath);
				return false;
			}

			if (!std::filesystem::create_directory(projectPath + "/src") ||
			    !std::filesystem::create_directory(projectPath + "/include") ||
			    !std::filesystem::create_directory(projectPath + "/data") ||
			    !std::filesystem::create_directory(projectPath + "/data/scenes"))
			{
				GESA_ERROR("Could not create project folders");
				return false;
			}

			_projectFolder = projectPath;
			_projectName = projectName;

			// .gesa file
			_editorConfig = nlohmann::json();
			_editorConfig["projectName"] = projectName;
			_editorConfig["enginePath"] = EditorState::getEnginePath();

			writeFile(projectPath + "/" + projectName + ".gesa", _editorConfig.dump(4));

			//we create the engine config
			_engineConfig = nlohmann::json();
			_engineConfig["engine"]["logging"]["log_level"] = "verbose";
			_engineConfig["engine"]["rendering"]["window_system"] = "GLFWWindowSystem";
			_engineConfig["engine"]["rendering"]["windows"] = nlohmann::json::array({
				{{"name", "main"}, {"width", 1920}, {"height", 1080}, {"title", projectName}}
			});
			_engineConfig["engine"]["input"]["input_systems"] = {"GLFWInputProvider"};
			_engineConfig["engine"]["resources"]["alias"] = "assets://";
			_engineConfig["engine"]["resources"]["path"] = "data";
			_engineConfig["engine"]["scenes"]["maxGoId"] = 0;
			_engineConfig["engine"]["scenes"]["defaultSceneIndex"] = 0;
			_engineConfig["engine"]["scenes"]["alias"] = "scenes://";
			_engineConfig["engine"]["scenes"]["path"] = "data/scenes";
			_engineConfig["engine"]["scenes"]["scenes"] = nlohmann::json::array({
				{{"bi", 0}, {"name", "default"}, {"path", "scenes://default.scene"}}
			});

			writeFile(projectPath + "/engineConfig.json", _engineConfig.dump(4));

			//we create the default main.cpp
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

			writeFile(projectPath + "/src/main.cpp", mainCpp);

			//we create the default empty scene
			nlohmann::json defaultScene;
			defaultScene["bi"] = 0;
			defaultScene["gameObjects"] = nlohmann::json::array();

			writeFile(projectPath + "/data/scenes/default.scene", defaultScene.dump(4));

			//set the source and scene files
			_sourceCodeFiles.clear();
			_sourceCodeFiles.push_back("src/main.cpp");

			_init = true;

			//regenerate cmake and all project files
			//Regenerate the CMakeLists.txt with all current source files
			std::string enginePath = _editorConfig.value("enginePath", EditorState::getEnginePath());
			std::string name = _projectName;

			std::string cmake = std::string("cmake_minimum_required(VERSION 3.20)\n")
				+ "project(" + name + ")\n\n"
				+ std::string("add_subdirectory(\"") + enginePath + "\" engine_build)\n\n"
				+ std::string("add_executable(") + name + "\n";

			for (const std::string& src : _sourceCodeFiles)
			{
				std::string ext = std::filesystem::path(src).extension().string();
				if (ext == ".cpp")
				{
					cmake += "    " + src + "\n";
				}
			}

			cmake += ")\n\n"
				+ std::string("target_include_directories(") + name + " PRIVATE\n"
				+ "    ${CMAKE_CURRENT_SOURCE_DIR}/include\n"
				+ ")\n\n"
				+ std::string("target_link_libraries(") + name + " PRIVATE\n"
				+ "    GESAEngine\n"
				+ ")\n";

			cmake += std::string("add_custom_command(TARGET ") + name + " POST_BUILD\n"
			+ "    COMMAND ${CMAKE_COMMAND} -E copy_directory\n"
			+ "        ${CMAKE_CURRENT_SOURCE_DIR}/data\n"
			+ "        $<TARGET_FILE_DIR:" + name + ">/data\n"
			+ "    COMMAND ${CMAKE_COMMAND} -E copy\n"
			+ "        ${CMAKE_CURRENT_SOURCE_DIR}/engineConfig.json\n"
			+ "        $<TARGET_FILE_DIR:" + name + ">/engineConfig.json\n"
			+ ")\n";

			writeFile(_projectFolder + "/CMakeLists.txt", cmake);

			GESA_LOG("Project created: " << projectPath);
			return true;
		}

		//------ Open ------

		bool EditorProject::openProject(const std::string& gesaFilePath)
		{
			//Read and parse the .gesa file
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
				GESA_ERROR("Failed to parse .gesa file: " + std::string(e.what()));
				return false;
			}

			//Get the project folder from the .gesa file path
			std::filesystem::path gesaPath(gesaFilePath);
			_projectFolder = gesaPath.parent_path().string();
			_projectName = _editorConfig.value("projectName", "unnamed");

			//Read and parse the engineConfig.json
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
				GESA_ERROR("Failed to parse engineConfig.json: " + std::string(e.what()));
				return false;
			}

			//Validate the project structure
			if (!isValid())
			{
				return false;
			}

			//Parse the source and scene files
			parseProjectFiles();

			_init = true;

			GESA_LOG("Project opened: " << _projectFolder);
			return true;
		}

		//------ Validate ------

		bool EditorProject::isValid()
		{
			//Check that the project folder exists
			if (!std::filesystem::exists(_projectFolder) || !std::filesystem::is_directory(_projectFolder))
			{
				GESA_ERROR("Project folder does not exist: " + _projectFolder);
				return false;
			}

			//Check that the basic folder structure exists
			if (!std::filesystem::exists(_projectFolder + "/src") ||
			    !std::filesystem::exists(_projectFolder + "/include") ||
			    !std::filesystem::exists(_projectFolder + "/data"))
			{
				GESA_ERROR("Project folder structure is invalid, missing src/, include/ or data/");
				return false;
			}

			//Check that the engine config has the engine section
			if (!_engineConfig.contains("engine"))
			{
				GESA_ERROR("engineConfig.json missing 'engine' section");
				return false;
			}

			//Check that the engine path exists and IS the one that the editor uses
			std::string enginePath = _editorConfig.value("enginePath", "");
			if (enginePath.empty() || !std::filesystem::exists(enginePath) || enginePath != EditorState::getEnginePath())
			{
				GESA_ERROR("Engine path does not exist: " + enginePath);
				return false;
			}

			//Check that the engine has the GESALibs folder
			if (!std::filesystem::exists(enginePath + "/GESALibs"))
			{
				GESA_ERROR("Engine path is missing GESALibs/: " + enginePath);
				return false;
			}

			return true;
		}

		const std::string& EditorProject::getProjectFolder()
		{
			return _projectFolder;
		}

		//------ Parse ------
		//this functions reads all the files the user created in the project, this DOES NOT read the config files, those shouldnever be touched by hand
		void EditorProject::parseProjectFiles()
		{
			//Scan all source code files in src/ and include/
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

			GESA_LOG("Parsed project: " << _sourceCodeFiles.size() << " source files ");
		}

		//------ Regenerate ------
		//dumps all the current project state into the files, THIS DOES NOT validate or parse the actual files
		void EditorProject::regenerateProjectFiles()
		{
			if (!_init)
			{
				return;
			}

			//Rewrite the .gesa file
			writeFile(_projectFolder + "/" + _projectName + ".gesa", _editorConfig.dump(4));

			//Read the scene info availiable in the editor
			Scene::ScenesConfig config = Scene::Scenes::dumpConfig();

			//now write the config
			_engineConfig["engine"]["scenes"]["maxGoId"] = config.maxGoId;
			_engineConfig["engine"]["scenes"]["defaultSceneIndex"] = config.defaultSceneIndex;
			_engineConfig["engine"]["scenes"]["alias"] = config.sceneAlias;

			nlohmann::json scenesArray = nlohmann::json::array();
			for (const GESA::Scene::SceneEntry& scene : config.scenes)
			{
				scenesArray.push_back({
					{"bi", scene.buildIndex},
					{"name", scene.name},
					{"path", scene.path}
				});
			}

			_engineConfig["engine"]["scenes"]["scenes"] = scenesArray;

			//Rewrite the engineConfig.json
			writeFile(_projectFolder + "/engineConfig.json", _engineConfig.dump(4));

			//Regenerate the CMakeLists.txt with all current source files
			std::string enginePath = _editorConfig.value("enginePath", EditorState::getEnginePath());
			std::string name = _projectName;

			std::string cmake = std::string("cmake_minimum_required(VERSION 3.20)\n")
				+ "project(" + name + ")\n\n"
				+ std::string("add_subdirectory(\"") + enginePath + "\" engine_build)\n\n"
				+ std::string("add_executable(") + name + "\n";

			for (const std::string& src : _sourceCodeFiles)
			{
				std::string ext = std::filesystem::path(src).extension().string();
				if (ext == ".cpp")
				{
					cmake += "    " + src + "\n";
				}
			}

			cmake += ")\n\n"
				+ std::string("target_include_directories(") + name + " PRIVATE\n"
				+ "    ${CMAKE_CURRENT_SOURCE_DIR}/include\n"
				+ ")\n\n"
				+ std::string("target_link_libraries(") + name + " PRIVATE\n"
				+ "    GESAEngine\n"
				+ ")\n";

			cmake += std::string("add_custom_command(TARGET ") + name + " POST_BUILD\n"
			+ "    COMMAND ${CMAKE_COMMAND} -E copy_directory\n"
			+ "        ${CMAKE_CURRENT_SOURCE_DIR}/data\n"
			+ "        $<TARGET_FILE_DIR:" + name + ">/data\n"
			+ "    COMMAND ${CMAKE_COMMAND} -E copy\n"
			+ "        ${CMAKE_CURRENT_SOURCE_DIR}/engineConfig.json\n"
			+ "        $<TARGET_FILE_DIR:" + name + ">/engineConfig.json\n"
			+ ")\n";

			writeFile(_projectFolder + "/CMakeLists.txt", cmake);

			GESA_LOG("Project files regenerated for: " << name);
		}

		const nlohmann::json& EditorProject::getEngineConfig() const
		{
			return _engineConfig;
		}

	}
}