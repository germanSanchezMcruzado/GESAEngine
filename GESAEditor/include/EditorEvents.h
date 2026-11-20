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

		// Scene

		struct SceneCreatedEvent
		{
			std::string folderPath;
			std::string sceneName;
		};

		struct SceneOpenedEvent
		{
			std::string filePath;
			uint64_t bi;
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
	}
}