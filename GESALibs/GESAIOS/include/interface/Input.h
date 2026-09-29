#pragma once
#include <string>

#include "GESAMath.h"

namespace GESA
{
	class Engine;

	namespace Input
	{
		class IInputSystem;

		class Input
		{
			public:
				static bool isButtonUp(const std::string& alias);
				static bool isButtonDown(const std::string& alias);
				static bool buttonJustReleased(const std::string& alias);
				static bool buttonJustPressed(const std::string& alias);

				static float getAxis(const std::string& alias);
				static Math::Vec2 getVec2(const std::string& alias);

			private:
				static void setInstance(IInputSystem* system);

				friend class GESA::Engine;
		};
	}
}