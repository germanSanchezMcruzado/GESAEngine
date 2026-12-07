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
			{
			};

			struct ProjectExitEvent
			{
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

			//Scene
			struct SceneOpenedEvent
			{
				std::string sceneLocalpath;
			};

			struct SceneRemovedEvent
			{
				std::string sceneLocalpath;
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