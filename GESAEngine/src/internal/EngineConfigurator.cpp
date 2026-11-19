#include "EngineConfigurator.h"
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
	EngineConfigurator::EngineConfigurator(Engine* e)
	{
		_engine = e;
	}

	bool EngineConfigurator::configure(const std::string& configAbsolutePath, const std::string& executionMode)
	{
		// Mount the project directory (parent of the config file)
		std::filesystem::path configFilePath(configAbsolutePath);

		if (!configFilePath.is_absolute())
		{
			GESA_ERROR("Config path must be absolute: " << configAbsolutePath);
			return false;
		}

		std::string projectDir = configFilePath.parent_path().string();
		_engine->_fileSystem->mount(projectDir);

		std::string configFileName = configFilePath.filename().string();

		File::FileHandle handle = File::File::open(configAbsolutePath);
		if (handle.id == 0)
		{
			GESA_ERROR("Failed to open config file: " + configAbsolutePath);
			return false;
		}

		File::FileReadResult result = File::File::read(handle);
		File::File::close(handle);

		if (!result.succeeded())
		{
			GESA_ERROR("Failed to read config file: " + configAbsolutePath);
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

		//mode
		std::string modeString = executionMode;
		_engine->_mode = modeString == "running" ? ExecutionMode::Running : modeString == "idle" ? ExecutionMode::Idle : ExecutionMode::Error;

		if (_engine->_mode == ExecutionMode::Error)
		{
			GESA_ERROR("Engine mode not valid");
			return false;
		}

		// Logging
		if (engine.contains("logging"))
		{
			std::string level = engine["logging"].value("log_level", "info");
			if (level == "verbose") Logging::Log::setLevel(Logging::LogLevel::VERBOSE);
			else if (level == "info") Logging::Log::setLevel(Logging::LogLevel::INFO);
			else if (level == "warn") Logging::Log::setLevel(Logging::LogLevel::WARN);
			else if (level == "error") Logging::Log::setLevel(Logging::LogLevel::ERR);
		}

		// Window system
		if (_engine->_mode == ExecutionMode::Running)
		{
			if (engine.contains("Windowing"))
			{
				std::string windowSystemName = engine["Windowing"].value("window_system", "");
				if (windowSystemName.empty())
				{
					GESA_ERROR("No window_system specified in config");
					return false;
				}

				_engine->_windowSystem = NameFactory<Windowing::IWindowSystem>::create(windowSystemName);
				if (!_engine->_windowSystem)
				{
					GESA_ERROR("Unknown window system: " + windowSystemName);
					return false;
				}

				// Store window configs for onInit
				if (engine["Windowing"].contains("windows"))
				{
					for (const nlohmann::json& w : engine["Windowing"]["windows"])
					{
						Windowing::WindowConfig wc;
						wc.name = w.value("name", "main");
						wc.width = w.value("width", 1920);
						wc.height = w.value("height", 1080);
						wc.title = w.value("title", "GESAEngine");
						_engine->_pendingWindows.push_back(wc);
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

						_engine->_inputSystem->registerProvider(providerName, provider);
					}
				}
			}
		}

		//Scene
		if (engine.contains("scenes"))
		{
			if (!engine["scenes"].contains("maxGoId"))
			{
				GESA_ERROR("Scenes config does not have a maxGoId number");
				return false;
			}

			if (!engine["scenes"].contains("defaultSceneIndex"))
			{
				GESA_ERROR("Scenes config does not have a defaultScene index number");
				return false;
			}

			Scene::ScenesConfig sceneConfig;

			sceneConfig.maxGoId = engine["scenes"]["maxGoId"];
			sceneConfig.defaultSceneIndex = engine["scenes"]["defaultSceneIndex"];

			std::vector<Scene::SceneEntry> entries;
			//We read all the saved scenes to load them
			for (const nlohmann::json& jEntry : engine["scenes"]["scenes"])
			{
				Scene::SceneEntry entry;
				entry.buildIndex = jEntry.value("bi",0);
				entry.name = jEntry.value("name", "unnamed");
				entry.path = jEntry.value("path","unnamed.scene");
				entries.push_back(entry);
				GESA_VERBOSE("Registering scene with name" << entry.name << " and path " << entry.path << " with bi " << entry.buildIndex);
			}
			sceneConfig.scenes = entries;

			if (!_engine->_sceneSystem->configure(sceneConfig))
			{
				GESA_ERROR("Scenes configuration failed");
				return false;
			}
		}

		_engine->_sceneSystem->setExecutionMode(_engine->_mode);

		GESA_LOG("Engine configured");
		return true;
	}
}