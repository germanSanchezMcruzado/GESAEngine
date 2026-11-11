#include "Editor/EditorRuntime.h"
#include "Editor/EditorState.h"
#include "Editor/EditorProject.h"
#include "FileManager.h"
#include "File.h"
#include "SceneManager.h"
#include "Scenes.h"
#include "interfaces/Log.h"

namespace GESA
{
	namespace Editor
	{
		bool EditorRuntime::start(const nlohmann::json& engineConfig, const std::string& projectFolder)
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

			// Configure from provided config
			if (!configureSystems(engineConfig, projectFolder))
			{
				GESA_ERROR("EditorRuntime::start - Configuration failed");
				shutdown();
				return false;
			}

			_fileManager->onInit();
			_sceneManager->onInit();

			//subscribe
			_objectRemovedEvent = Event::EventBus::subscribe<ObjectDeleteEvent>([this](const ObjectDeleteEvent& e)
				{
					Scene::IGameObject* go = _sceneManager->getGameObject(e.goId, e.sceneIndex);
					if (go != nullptr)
					{
						_sceneManager->remove(go);
						_sceneManager->flushScene(e.sceneIndex);
					}
				}
			);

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

			Event::EventBus::unsubscribe<ObjectDeleteEvent>(_objectRemovedEvent);

			_running = false;
			GESA_LOG("EditorRuntime::shutdown - Runtime stopped");
		}

		bool EditorRuntime::isRunning() const
		{
			return _running;
		}

		bool EditorRuntime::configureSystems(const nlohmann::json& engineConfig, const std::string& projectFolder)
		{
			if (!engineConfig.contains("engine"))
			{
				GESA_ERROR("EditorRuntime::configureSystems - Missing 'engine' section");
				return false;
			}

			//File
			_fileManager->mount(EditorState::getOpenedProject()->getProjectFolder());

			const nlohmann::json& engine = engineConfig["engine"];

			// Configure scenes
			if (engine.contains("scenes"))
			{
				const nlohmann::json& scenesJson = engine["scenes"];

				Scene::ScenesConfig sceneConfig;
				sceneConfig.maxGoId = scenesJson.value("maxGoId", (uint64_t)0);
				sceneConfig.defaultSceneIndex = scenesJson.value("defaultSceneIndex", (uint64_t)0);

				if (scenesJson.contains("scenes"))
				{
					for (const nlohmann::json& jEntry : scenesJson["scenes"])
					{
						Scene::SceneEntry entry;
						entry.buildIndex = jEntry.value("bi", 0);
						entry.name = jEntry.value("name", "unnamed");
						entry.path = jEntry.value("path","unnamed.scene");
						sceneConfig.scenes.push_back(entry);
						GESA_VERBOSE("EditorRuntime - Scene registered: " << entry.name);
					}
				}

				if (!_sceneManager->configure(sceneConfig))
				{
					GESA_ERROR("EditorRuntime::configureSystems - Scene configuration failed");
					return false;
				}
			}

			return true;
		}

		nlohmann::json EditorRuntime::dumpScenesConfig() const
		{
			Scene::ScenesConfig config = _sceneManager->dumpConfig();

			nlohmann::json result;
			result["maxGoId"] = config.maxGoId;
			result["defaultSceneIndex"] = config.defaultSceneIndex;

			nlohmann::json scenesArray = nlohmann::json::array();
			for (const Scene::SceneEntry& entry : config.scenes)
			{
				scenesArray.push_back({
					{"bi", entry.buildIndex},
					{"name", entry.name},
					{"path", entry.path}
				});
			}
			result["scenes"] = scenesArray;

			return result;
		}
	}
}
