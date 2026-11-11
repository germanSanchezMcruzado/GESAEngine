#pragma once
#include "interfaces/IScene.h"
#include "GameObject.h"
#include "Activable.h"

namespace GESA
{
	namespace Scene
	{

		class Component : public IComponent, public Activable
		{
			public:
                GameObject* getGameObject() const override;

			protected:

				bool started() override;
				bool setStarted() override;

				bool awaked() override;
				bool setAwaked() override;

                void setGameObject(IGameObject* gameObject) override;

				GameObject* _gameObject;

				bool _started = false;
				bool _awaked = false;
		};
	}
}