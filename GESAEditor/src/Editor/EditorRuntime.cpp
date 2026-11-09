#include "Editor/EditorRuntime.h"
#include "Editor/EditorProject.h"
#include "Editor/EditorState.h"

#include "FileManager.h"
#include "File.h"
#include "SceneManager.h"
#include "Scenes.h"
#include "interfaces/Log.h"


namespace GESA
{
	namespace Editor
	{
		bool EditorRuntime::start()
		{
			if (_running)
			{
				GESA_WARNING("EditorRuntime::start - Already running");
				return true;
			}

			// Create systems
			_fileManager = new File::FileManager();
			File::File::setInstance(_fileManager);

			_sceneManager = new Scene::SceneManager();
			Scene::Scenes::setInstance(_sceneManager);

			// Configure from project
			if (!configure())
			{
				GESA_ERROR("EditorRuntime::start - Configuration failed");
				shutdown();
				return false;
			}

			//init
			_fileManager->onInit();

			_running = true;
			GESA_LOG("EditorRuntime::start - Runtime started");
			return true;
		}

		void EditorRuntime::shutdown()
		{
			if (_sceneManager)
			{
				_sceneManager->onDestroy();
				delete _sceneManager;
				_sceneManager = nullptr;
				Scene::Scenes::setInstance(nullptr);
			}

			if (_fileManager)
			{
				_fileManager->onDestroy();
				delete _fileManager;
				_fileManager = nullptr;
				File::File::setInstance(nullptr);
			}

			_running = false;
			GESA_LOG("EditorRuntime::shutdown - Runtime stopped");
		}

		bool EditorRuntime::isRunning() const
		{
			return _running;
		}

		bool EditorRuntime::configure()
		{
			EditorProject* project = EditorState::getOpenedProject();
			if (!project)
			{
				GESA_ERROR("EditorRuntime::configure - No project opened");
				return false;
			}

			const nlohmann::json& config = project->getEngineConfig();
			if (!config.contains("engine"))
			{
				GESA_ERROR("EditorRuntime::configure - Missing 'engine' section");
				return false;
			}

			const nlohmann::json& engine = config["engine"];

			// Mount resources path
			if (engine.contains("resources"))
			{
				std::string alias = engine["resources"].value("alias", "assets://");
				std::string path = engine["resources"].value("path", "assets");
				File::File::mount(alias, project->getProjectFolder() + "/" + path);
				GESA_VERBOSE("EditorRuntime - Resources mounted: " + alias);
			}

			// Configure scenes
			if (engine.contains("scenes"))
			{
				const nlohmann::json& scenesJson = engine["scenes"];

				std::string alias = scenesJson.value("alias", "scenes://");
				std::string path = scenesJson.value("path", "scenes");
				File::File::mount(alias, project->getProjectFolder() + "/" + path);

				Scene::ScenesConfig sceneConfig;
				sceneConfig.maxGoId = scenesJson.value("maxGoId", (uint64_t)0);
				sceneConfig.defaultSceneIndex = scenesJson.value("defaultSceneIndex", (uint64_t)0);
				sceneConfig.sceneAlias = alias;

				if (scenesJson.contains("scenes"))
				{
					for (const nlohmann::json& jEntry : scenesJson["scenes"])
					{
						Scene::SceneEntry entry;
						entry.buildIndex = jEntry.value("bi", 0);
						entry.name = jEntry.value("name", "unnamed");
						entry.path = jEntry.value("path", alias + "unnamed.scene");
						sceneConfig.scenes.push_back(entry);
						GESA_VERBOSE("EditorRuntime - Scene registered: " << entry.name);
					}
				}

				if (!_sceneManager->configure(sceneConfig))
				{
					GESA_ERROR("EditorRuntime::configure - Scene configuration failed");
					return false;
				}
			}

			return true;
		}
	}


}
