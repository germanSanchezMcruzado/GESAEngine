#pragma once
#include "interfaces/IScene.h"
#include "Activable.h"

namespace GESA
{
	namespace Scene
	{
		class GameObject;

		class Component : public IComponent, public Activable
		{
			public:
                IGameObject* getGameObject() const override;
				void onStart() override;

			protected:

				bool started() override;
				bool setStarted() override;

                void setGameObject(IGameObject* gameObject) override;

				GameObject* _gameObject;

				bool _started = false;
		};
	}
}