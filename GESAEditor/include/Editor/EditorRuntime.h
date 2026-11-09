#pragma once

namespace GESA
{
	namespace File { class FileManager; }
	namespace Scene { class SceneManager; }

	namespace Editor
	{
		class EditorProject;

		/// <summary>
		/// Lightweight engine runtime for the editor.
		/// Initializes only the systems needed to work with project data:
		/// FileManager (file I/O with mount points) and SceneManager (scene loading/manipulation).
		/// This is the editor's equivalent of Engine, without rendering, input or game loop.
		/// </summary>
		class EditorRuntime
		{
			public:
				EditorRuntime() = default;
				~EditorRuntime() = default;

				/// Starts the runtime systems and configures them from the project's engineConfig.json
				bool start();

				/// Shuts down and frees all runtime systems
				void shutdown();

				bool isRunning() const;

			private:

				bool configure();

				File::FileManager* _fileManager = nullptr;
				Scene::SceneManager* _sceneManager = nullptr;

				bool _running = false;
		};
	}
}
