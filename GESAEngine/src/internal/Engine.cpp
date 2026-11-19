#include "Engine.h"
#include "EngineConfigurator.h"
#include "interfaces/Time.h"
#include "FileManager.h"
#include "File.h"
#include "ResourceManager.h"
#include "JSON.h"
#include "InputManager.h"
#include "Input.h"
#include "Scenes.h"
#include "SceneManager.h"
#include "interfaces/Log.h"
#include "interfaces/NameFactory.h"
#include "interfaces/IInput.h"

//default systems
#include "GLFWWindowSystem.h"
#include "GLFWInputProvider.h"

namespace GESA
{
	Engine::Engine()
	{
		_fileSystem = new File::FileManager();
		File::File::setInstance(_fileSystem);

		_resourceSystem = new Resource::ResourceManager();
		Resource::Resources::setInstance(_resourceSystem);

		_inputSystem = new Input::InputManager();
		Input::Input::setInstance(_inputSystem);

		_sceneSystem = new Scene::SceneManager();
		Scene::Scenes::setInstance(_sceneSystem);

		Resource::ResourceList::executeAll();

		_configurator = new EngineConfigurator(this);

		_shouldClose = false;

		GESA_VERBOSE("Engine created");
	}

	bool Engine::configure(const std::string& configPath, const std::string& executionMode)
	{
		return _configurator->configure(configPath,executionMode);		
	}

	void Engine::onInit()
	{
		_fileSystem->onInit();
		_resourceSystem->onInit();
		_inputSystem->onInit();
		_sceneSystem->onInit();

		if (_windowSystem)
		{
			_windowSystem->onInit();

			for (const Windowing::WindowConfig& wc : _pendingWindows)
			{
				Windowing::IWindow* window = _windowSystem->createWindow(wc);
				if (!window)
				{
					GESA_ERROR("Failed to create window: " + wc.name);
				}
			}
			_pendingWindows.clear();
		}

		GESA_LOG("Engine initialized");
	}

	void Engine::onUpdate()
	{

		Time::Time::onUpdate();
	
		if (_windowSystem)
		{
			_windowSystem->onUpdate();
		}

		_inputSystem->onUpdate();
		_sceneSystem->onUpdate();

		if (_windowSystem)
		{
			if (_mode == ExecutionMode::Running)
			{
				_shouldClose = _windowSystem->getNumberOfWindows() == 0;
			}
		}
	}

	void Engine::onDestroy()
	{
		_sceneSystem->onDestroy();
		_inputSystem->onDestroy();

		if (_windowSystem)
		{
			_windowSystem->onDestroy();
			delete _windowSystem;
			_windowSystem = nullptr;
		}

		_resourceSystem->onDestroy();
		_fileSystem->onDestroy();

		delete _inputSystem;
		delete _resourceSystem;
		delete _fileSystem;

		_inputSystem = nullptr;
		_resourceSystem = nullptr;
		_fileSystem = nullptr;

		GESA_LOG("Engine destroyed");
	}

	bool Engine::shouldClose()
	{
		return _shouldClose;
	}
}