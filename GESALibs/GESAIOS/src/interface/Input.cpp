#include "Input.h"
#include "InputManager.h"

namespace GESA
{
	namespace Input
	{
		IInputSystem* Input::s_instance = nullptr;

		void Input::setInstance(IInputSystem* manager)
		{
			s_instance = manager;
		}
	}
}
