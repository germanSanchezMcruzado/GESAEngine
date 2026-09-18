#include "Input.h"
#include "InputManager.h"

namespace GESA
{
	namespace Input
	{
		static InputManager* s_instance = nullptr;

		void Input::setInstance(InputManager* manager)
		{
			s_instance = manager;
		}

		bool Input::isButtonUp(const std::string& alias)
		{
			if (!s_instance)
			{
				return true;
			}

			return s_instance->getButtonByAlias(alias) == ButtonState::UP;
		}

		bool Input::isButtonDown(const std::string& alias)
		{
			if (!s_instance)
			{
				return false;
			}

			ButtonState state = s_instance->getButtonByAlias(alias);
			return state == ButtonState::DOWN || state == ButtonState::JUST_DOWN;
		}

		bool Input::buttonJustReleased(const std::string& alias)
		{
			if (!s_instance)
			{
				return false;
			}

			return s_instance->getButtonByAlias(alias) == ButtonState::JUST_UP;
		}

		bool Input::buttonJustPressed(const std::string& alias)
		{
			if (!s_instance)
			{
				return false;
			}

			return s_instance->getButtonByAlias(alias) == ButtonState::JUST_DOWN;
		}

		float Input::getAxis(const std::string& alias)
		{
			if (!s_instance)
			{
				return 0.0f;
			}

			return s_instance->getAxisByAlias(alias);
		}

		Math::Vec2 Input::getVec2(const std::string& alias)
		{
			if (!s_instance)
			{
				return Math::Vec2::zero();
			}

			return s_instance->getVec2ByAlias(alias);
		}
	}
}