#include "Engine.h"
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

		GESA_VERBOSE("Engine created");
	}

	bool Engine::configure(const std::string& configPath)
	{
		File::FileHandle handle = File::File::open(configPath);
		if (handle.id == 0)
		{
			GESA_ERROR("Failed to open config file: " + configPath);
			return false;
		}

		File::FileReadResult result = File::File::read(handle);
		File::File::close(handle);

		if (!result.succeeded())
		{
			GESA_ERROR("Failed to read config file: " + configPath);
			return false;
		}

		nlohmann::json config;
		try
		{
			config = nlohmann::json::parse(result.data.begin(), result.data.end());
		}
		catch (const nlohmann::json::parse_error& e)
		{
			GESA_ERROR("Config parse error: " + std::string(e.what()));
			return false;
		}

		if (!config.contains("engine"))
		{
			GESA_ERROR("Config missing 'engine' section");
			return false;
		}

		const nlohmann::json& engine = config["engine"];

		// Logging
		if (engine.contains("logging"))
		{
			std::string level = engine["logging"].value("log_level", "info");
			if (level == "verbose") Logging::Log::setLevel(Logging::LogLevel::VERBOSE);
			else if (level == "info") Logging::Log::setLevel(Logging::LogLevel::INFO);
			else if (level == "warn") Logging::Log::setLevel(Logging::LogLevel::WARN);
			else if (level == "error") Logging::Log::setLevel(Logging::LogLevel::ERROR);
		}

		// Window system
		if (engine.contains("rendering"))
		{
			std::string windowSystemName = engine["rendering"].value("window_system", "");
			if (windowSystemName.empty())
			{
				GESA_ERROR("No window_system specified in config");
				return false;
			}

			_windowSystem = NameFactory<Rendering::IWindowSystem>::create(windowSystemName);
			if (!_windowSystem)
			{
				GESA_ERROR("Unknown window system: " + windowSystemName);
				return false;
			}

			// Store window configs for onInit
			if (engine["rendering"].contains("windows"))
			{
				for (const nlohmann::json& w : engine["rendering"]["windows"])
				{
					Rendering::WindowConfig wc;
					wc.name = w.value("name", "main");
					wc.width = w.value("width", 1920);
					wc.height = w.value("height", 1080);
					wc.title = w.value("title", "GESAEngine");
					_pendingWindows.push_back(wc);
				}
			}
		}

		// Input
		if (engine.contains("input"))
		{
			const nlohmann::json& input = engine["input"];

			if (input.contains("input_systems"))
			{
				for (const std::string& providerName : input["input_systems"])
				{
					Input::IInputProvider* provider = NameFactory<Input::IInputProvider>::create(providerName);
					if (!provider)
					{
						GESA_ERROR("Unknown input provider: " + providerName);
						return false;
					}

					_inputSystem->registerProvider(providerName, provider);
				}
			}

			if (input.contains("maps"))
			{
				for (const nlohmann::json& map : input["maps"])
				{
					Input::InputMapID mapId;
					mapId.aliasName = map.value("alias", "");
					mapId.providerName = map.value("provider", "");
					mapId.deviceName = map.value("device", "");
					mapId.inputName = map.value("input", "");
					mapId.listenerName = map.value("listener", "");

					std::string typeStr = map.value("type", "button");
					mapId.type = _inputSystem->stringToInputType(typeStr);

					_inputSystem->registerAlias(mapId);
				}
			}
		}

		// Resources
		if (engine.contains("resources"))
		{
			std::string alias = engine["resources"].value("alias", "assets");
			std::string path = engine["resources"].value("path", "assets");

			File::File::mount(alias, path);
			_resourceSystem->setResourcesAlias(alias);
			GESA_VERBOSE("Resources mounted: " + alias + " -> " + path);
		}

		GESA_LOG("Engine configured");
		return true;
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

			for (const Rendering::WindowConfig& wc : _pendingWindows)
			{
				Rendering::IWindow* window = _windowSystem->createWindow(wc);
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
}