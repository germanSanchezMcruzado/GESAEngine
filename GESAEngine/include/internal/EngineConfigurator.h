#pragma once
#include <string>

namespace GESA
{
	class Engine;

	/// <summary>
	/// Class that receive the path to the json and has is attached to an engine so it can be friend with it
	/// </summary>
	class EngineConfigurator
	{
		public:
			EngineConfigurator(Engine* e);

			bool configure(const std::string& path, const std::string& executionMode);

		private:
			Engine* _engine;
	};
}