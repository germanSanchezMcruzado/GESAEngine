#include "components/TestComponent1.h"
#include "interfaces/Log.h"
#include "Input.h"
#include "Scenes.h"

namespace GESA
{
	namespace Scene
	{
		void TestComponent1::onAwake()
		{
			GESA_LOG("TestComponent1::onAwake - health: " << health << " speed: " << speed << " tag: " << tag);
		}

		void TestComponent1::onStart()
		{
			GESA_LOG("TestComponent1::onStart - ready");
		}

		void TestComponent1::onUpdate()
		{
			if (GESA::Input::Input::getInput<GESA::Input::Button>("A") == GESA::Input::ButtonState::JUST_DOWN)
			{
				GESA_LOG("TESTCOMPONENT PRESSED A KEY");
			}

			if (GESA::Input::Input::getInput<GESA::Input::Button>("A") == GESA::Input::ButtonState::JUST_UP)
			{
				GESA_LOG("TESTCOMPONENT RELEASE A KEY");
				std::vector<IGameObject*> gos = Scenes::getGameObjectsOfType<TestComponent1>(this->getGameObject()->getSceneId());
				std::vector<IGameObject*>::iterator it = std::find(gos.begin(), gos.end(), this->getGameObject());
				if (it != gos.end())
				{
					gos.erase(it);
				}

				for (IGameObject* g : gos)
				{
					Scenes::remove(g);
				}

			}
		}

		void TestComponent1::onDestroy()
		{
			GESA_LOG("TestComponent1::onDestroy - cleaning up");
		}
	}
}
