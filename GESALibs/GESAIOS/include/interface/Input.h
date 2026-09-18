#pragma once
#include <string>

#include "GESAMath.h"

namespace GESA
{
	class Engine;

	namespace Input
	{
		class InputManager;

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
				static void setInstance(InputManager* manager);

				friend class GESA::Engine;
		};
	}
}