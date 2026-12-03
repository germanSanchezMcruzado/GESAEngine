#pragma once
#include <string>
#include <cstdint>

#include "interfaces/IInput.h"
#include "interfaces/IWindow.h"

namespace GESA
{
	namespace Scene
	{
		class GameObject;
	}

	namespace Editor
	{
		namespace Event
		{
			// Project

			struct ProjectCreatedEvent
			{
				std::string folderPath;
				std::string projectName;
			};

			struct ProjectOpenedEvent
			{
				std::string gesaFilePath;
			};

			struct ProjectSavedEvent
			{};

			struct ProjectExitEvent
			{};

			// Scene
			struct SceneCreateRequestEvent
			{
				std::string folderPath;
				std::string sceneName;
			};

			struct SceneRenameRequestEvent
			{
				std::string oldSceneLocalPath;
				std::string newName;
			};

			struct ScenePathChangeRequestEvent
			{
				std::string oldPath;
				std::string newPath;
			};

			struct SceneOpenedEvent
			{
				std::string filePath;
			};

			struct SceneDeletedEvent
			{
				std::string filePath;
			};

			// Code Files

			struct CodeFileCreatedEvent
			{
				std::string filePath;
			};

			struct CodeFileDeletedEvent
			{
				std::string filePath;
			};

			// Editor

			struct GameObjectSelectedEvent
			{
				Scene::GameObject* gO;
			};

			// Settings
			struct SettingsOpenedEvent
			{

			};

			struct SettingsAppliedEvent
			{
				Input::InputConfig inputConfig;
				Windowing::WindowingConfig windowingConfig;
			};

			//File
			struct FileCreateRequestEvent
			{
				std::string defaultFileName = "fileName";
				std::string defaultExtension = ".txt";
			};

			struct FileRemoveRequestEvent
			{
			};

			struct FileRenameRequestEvent
			{

			};
		}
	}
}