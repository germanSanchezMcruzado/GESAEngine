#include<filesystem>

#include "GESA.h"
#include "Engine.h"
#include "interfaces/Log.h"

namespace GESA
{
	static Engine* _engine = nullptr;

	bool init(const std::string& configAbsolutePath, const std::string& executionMode)
	{
		Logging::Log::setLevel(Logging::LogLevel::VERBOSE);

		_engine = new Engine();	

		if (!_engine->configure(configAbsolutePath,executionMode))
		{
			GESA_ERROR("Engine failed to configure");
			_engine->onDestroy();
			delete _engine;
			_engine = nullptr;
			return false;
		}

		_engine->onInit();

		return true;
	}

	bool run()
	{
		if (!_engine) return false;

		_engine->onUpdate();

		return !_engine->shouldClose();
	}

	void shutdown()
	{
		if (!_engine) return;

		_engine->onDestroy();
		delete _engine;
		_engine = nullptr;
	}
}