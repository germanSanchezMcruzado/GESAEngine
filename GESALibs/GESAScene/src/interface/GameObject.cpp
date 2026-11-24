#include "GameObject.h"
#include "interfaces/Log.h"
#include "Scenes.h"

namespace GESA
{
	namespace Scene
	{
		IComponent* GameObject::getComponent(const std::type_index& type)
		{
			std::unordered_map<std::type_index, IComponent*>::iterator it = _componentsMap.find(type);
			if (it != _componentsMap.end()) return it->second;
			return nullptr;
		}

		IComponent* GameObject::addComponent(const std::type_index& type)
		{
			return (IComponent*)Scenes::addComponent(this, type);
		}

		void GameObject::removeComponent(const std::type_index& type)
		{
			std::unordered_map<std::type_index, IComponent*>::iterator it = _componentsMap.find(type);
			if (it != _componentsMap.end())
			{
				Scenes::removeComponent(this, type);
			}
		}

		/// Private function called by serializer and scene loader/unloader to attach components
		IComponent* GameObject::addComponent(IComponent* component)
		{
			std::type_index type = std::type_index(typeid(*component));

			std::unordered_map<std::type_index, IComponent*>::iterator it = _componentsMap.find(type);
			if (it != _componentsMap.end())
			{
				GESA_WARNING("GameObject '" << _name << "' (id=" << _id << ") already has component of type " << type.name() << ". Ignoring duplicate.");
				return it->second;
			}

			_componentsMap[type] = component;
			return component;
		}
	
		const std::unordered_map<std::type_index, Component*>& GameObject::getAllComponents()
		{
			std::unordered_map<std::type_index, Component*> map;

			for (std::pair<std::type_index, IComponent*> pair : _componentsMap)
			{
				map[pair.first] = (Component*)(pair.second);
			}

			return map;
		}

		const std::string& GameObject::getName() const
		{
			return _name;
		}

		void GameObject::setName(const std::string& name)
		{
			_name = name;
		}

		uint64_t GameObject::getId() const
		{
			return _id;
		}

		void GameObject::setId(uint64_t id)
		{
			_id = id;
		}

		void GameObject::setSceneId(uint64_t sceneId)
		{
			_sceneId = sceneId;
		}

		uint64_t GameObject::getSceneId() const
		{
			return _sceneId;
		}

		std::unordered_map<std::type_index, IComponent*>& GameObject::getComponentsMap()
		{
			return _componentsMap;
		}

		void GameObject::onActivate()
		{
			for (std::pair<const std::type_index, IComponent*>& entry : _componentsMap)
			{
				IActivable* activable = static_cast<IActivable*>(entry.second);
				activable->updateActive(this);
			}
		}

		void GameObject::onDeactivate()
		{
			for (std::pair<const std::type_index, IComponent*>& entry : _componentsMap)
			{
				IActivable* activable = static_cast<IActivable*>(entry.second);
				activable->updateActive(this);
			}
		}
	}
}
