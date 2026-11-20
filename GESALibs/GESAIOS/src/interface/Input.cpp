#include "Input.h"
#include "InputManager.h"
#include "interfaces/log.h"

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
