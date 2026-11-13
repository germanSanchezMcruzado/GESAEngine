#pragma once
#include <string>

namespace GESA
{
	namespace Scene
	{
		class GameObject;
	}

	namespace Editor
	{
		struct ProjectCreatedEvent
		{
			std::string folderPath;
			std::string projectName;
		};

		struct ProjectOpenedEvent
		{
			std::string gesaFilePath;
		};

		struct ProjectExitEvent
		{
		};

		struct SceneCreatedEvent
		{
			std::string folderPath;
			std::string sceneName;
		};

		struct SceneDeletedEvent
		{
			std::string filePath;
		};

		struct SceneOpenedEvent
		{
			std::string filePath;
			uint64_t bi;
		};

		struct CodeFileCreatedEvent
		{
			std::string filePath;
		};

		struct CodeFileDeletedEvent
		{
			std::string filePath;
		};

		struct GameObjectSelectedEvent
		{
			Scene::GameObject* gO;
		};
	}
}
