#include "Panels/File/SceneFileExtensionManager.h"
#include "Panels/File/FileExtensionManagersRegistry.h"
#include "EditorEvents.h"

#include "interfaces/EventBus.h"
#include "GameObject.h"
#include "Scene.h"
#include "Scenes.h"
#include "Transform.h"

namespace GESA
{
	namespace Editor
	{
		bool SceneFileExtensionManager::create(const std::filesystem::path& fileLocalPath)
		{
			//try to check if name already exists or its path
			uint64_t bi = Scene::Scenes::getSceneIdByPath(fileLocalPath.string());

			if (bi != UINT64_MAX)
			{
				GESA_ERROR("Cannot create scene path already found");
				return false;
			}

			uint64_t biName = Scene::Scenes::getSceneIdByName(fileLocalPath.stem().string());

			if (biName != UINT64_MAX)
			{
				GESA_ERROR("Cannot create scene name already found");
				return false;
			}

			//create the logical scene
			Scene::Scenes::createScene(fileLocalPath.stem().string(), fileLocalPath.parent_path().string());

			return true; 
		}

		bool SceneFileExtensionManager::rename(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath)
		{
			//try to rename the scene if possible
			uint64_t bi = Scene::Scenes::getSceneIdByPath(oldLocalPath.string());

			if (bi == UINT64_MAX)
			{
				GESA_ERROR("Cannot rename scene path not found");
				return false;
			}

			return Scene::Scenes::renameSceneById(bi, newLocalPath.stem().string());
		}

		bool SceneFileExtensionManager::move(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath)
		{
			//try to move the scene if possible
			uint64_t bi = Scene::Scenes::getSceneIdByPath(oldLocalPath.string());

			if (bi == UINT64_MAX)
			{
				GESA_ERROR("Cannot move scene path not found");
				return false;
			}

			return Scene::Scenes::moveSceneById(bi, newLocalPath.string());
		}

		bool SceneFileExtensionManager::open(const std::filesystem::path& fileLocalPath)
		{
			GESA::Event::EventBus::publish<Event::SceneOpenedEvent>({fileLocalPath.string()});
			return true;
		}

		bool SceneFileExtensionManager::remove(const std::filesystem::path& fileLocalPath)
		{
			GESA::Event::EventBus::publish<Event::SceneRemovedEvent>({fileLocalPath.string()});
			return Scene::Scenes::removeSceneByPath(fileLocalPath.string());
		}

		REGISTER_FILE_EXTENSION_MANAGER(".scene", SceneFileExtensionManager);
	}
}