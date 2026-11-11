#pragma once
#include <nlohmann/json.hpp>

#include "interfaces/EventBus.h"
#include "Editor/EditorEvents.h"

namespace GESA
{
	namespace File { class IFileSystem; }
	namespace Scene { class ISceneSystem; }

	namespace Editor
	{
		/// <summary>
		/// Lightweight engine runtime for the editor.
		/// Receives its configuration explicitly (engine config JSON + project folder)
		/// instead of reaching into EditorState. Wraps FileManager and SceneManager.
		/// dumpScenesConfig() exports current scene state as JSON for project saving.
		/// </summary>
		class EditorRuntime
		{
			public:
				EditorRuntime() = default;
				~EditorRuntime() = default;

				bool start(const nlohmann::json& engineConfig, const std::string& projectFolder);
				void shutdown();
				bool isRunning() const;

				nlohmann::json dumpScenesConfig() const;

			private:
				bool configureSystems(const nlohmann::json& engineConfig, const std::string& projectFolder);

				File::IFileSystem* _fileManager = nullptr;
				Scene::ISceneSystem* _sceneManager = nullptr;
				bool _running = false;

				Event::EventBus::SubscriptionID _objectRemovedEvent;
		};
	}
}
