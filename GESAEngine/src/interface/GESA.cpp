#include "GESA.h"
#include "Engine.h"
#include "interfaces/Log.h"

namespace GESA
{
	static Engine* _engine = nullptr;

	void init()
	{
		Logging::Log::setLevel(Logging::LogLevel::VERBOSE);

		_engine = new Engine();

		if (!_engine->configure("engine_config.json"))
		{
			GESA_ERROR("Engine failed to configure");
			_engine->onDestroy();
			delete _engine;
			_engine = nullptr;
			return;
		}

		_engine->onInit();
	}

	bool run()
	{
		if (!_engine) return false;

		_engine->onUpdate();

		return true;
	}

	void shutdown()
	{
		if (!_engine) return;

		_engine->onDestroy();
		delete _engine;
		_engine = nullptr;
	}
}