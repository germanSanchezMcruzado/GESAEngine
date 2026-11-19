#pragma once
#include "interfaces/ISystem.h"
#include "interfaces/IWindow.h"
#include "interfaces/IScene.h"
#include <string>
#include <vector>

namespace GESA
{
	namespace Resource
	{
		class IResourceSystem;
	}

	namespace Input
	{
		class IInputSystem;
	}

	namespace File
	{
		class IFileSystem;
	}

	class EngineConfigurator;

	class Engine : public ISystem
	{
		public:

			Engine();
			~Engine() = default;

			bool configure(const std::string& configPath, const std::string& executionMode);

			void onInit() override;
			void onUpdate() override;
			void onDestroy() override;

			bool shouldClose();

		private:

			friend class EngineConfigurator;

			EngineConfigurator* _configurator;

			Windowing::IWindowSystem* _windowSystem = nullptr;
			Input::IInputSystem* _inputSystem = nullptr;
			Resource::IResourceSystem* _resourceSystem = nullptr;
			File::IFileSystem* _fileSystem = nullptr;
			Scene::ISceneSystem* _sceneSystem = nullptr;

			std::vector<Windowing::WindowConfig> _pendingWindows;

			ExecutionMode _mode;

			bool _shouldClose;
	};
}