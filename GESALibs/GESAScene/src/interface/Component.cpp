#include "Component.h"
#include "GameObject.h"

namespace GESA
{
	namespace Scene
	{
		GameObject* Component::getGameObject() const
		{
			return _gameObject;
		}

		void Component::setGameObject(IGameObject* go)
		{
			_gameObject = static_cast<GameObject*>(go);
		}

		bool Component::started()
		{
			return _started;
		}

		bool Component::setStarted()
		{
			_started = true;
			return true;
		}

		bool Component::awaked()
		{
			return _awaked;
		}

		bool Component::setAwaked()
		{
			_awaked = true;
			return true;
		}
	}
}
