#include "Scene.h"
#include "GameObject.h"
#include "Component.h"

#include "containers/Pool.h"
#include "interfaces/NameFactory.h"
#include "interfaces/Log.h"

namespace GESA
{
	namespace Scene
	{
		uint64_t Scene::_gId = 0;

		// ISystem
		void Scene::onInit()
		{
			_gameObjects = new Containers::Pool<GameObject, 256>();

			std::unordered_map<std::type_index, std::function<Containers::IPool* ()>>& poolsMap = ComponentRegistry::getLoaderMap();

			for (std::pair<const std::type_index, std::function<Containers::IPool*()>>& entry : poolsMap)
			{
				_componentsPool[entry.first] = entry.second();
			}

			GESA_LOG("Scene '" << _name << "' initialized with " << _componentsPool.size() << " component pools");
		}

		void Scene::onUpdate()
		{
			//Process pending deletes

			std::vector<IGameObject*> localDeleteGOs;
			std::vector<std::pair<std::type_index, IComponent*>> localDeleteComps;

			localDeleteGOs.swap(_pendingDeleteGameObjects);

			// Queue components from deleted GOs
			for (IGameObject* g : localDeleteGOs)
			{
				std::unordered_map<std::type_index, IComponent*>& compMap = g->getComponentsMap();
				for (std::pair<const std::type_index, IComponent*>& entry : compMap)
				{
					localDeleteComps.push_back(std::make_pair(entry.first, entry.second));
				}
				_gameObjects->remove(g);
			}

			// Destroy components — index loop because onDestroy may queue more
			int safetyLimit = 40000;
			for (size_t i = 0; i < localDeleteComps.size() && safetyLimit > 0; ++i, --safetyLimit)
			{
				std::pair<std::type_index, IComponent*>& entry = localDeleteComps[i];
				entry.second->onDestroy();
				_componentsPool[entry.first]->remove(entry.second);

				if (!_pendingDeleteComponent.empty())
				{
					for (std::pair<std::type_index, IComponent*>& p : _pendingDeleteComponent)
					{
						localDeleteComps.push_back(p);
					}
					_pendingDeleteComponent.clear();
				}
			}

			if (safetyLimit <= 0)
			{
				GESA_ERROR("Scene '" << _name << "' hit safety limit processing pending component destroys");
			}

			//Update components 
			for (std::pair<const std::type_index, Containers::IPool*>& poolEntry : _componentsPool)
			{
				IComponent* component = static_cast<IComponent*>(poolEntry.second->first());
				while (component != nullptr)
				{
					if (component->getActive())
					{
						if (!component->started())
						{
							component->onStart();
							component->setStarted();
						}
						component->onUpdate();
					}
					component = static_cast<IComponent*>(poolEntry.second->next());
				}
			}
		}

		void Scene::onDestroy()
		{
			for (std::pair<const std::type_index, Containers::IPool*>& poolEntry : _componentsPool)
			{
				IComponent* component = static_cast<IComponent*>(poolEntry.second->first());
				while (component != nullptr)
				{
					component->onDestroy();
					component = static_cast<IComponent*>(poolEntry.second->next());
				}
				delete poolEntry.second;
			}
			_componentsPool.clear();

			delete _gameObjects;
			_gameObjects = nullptr;

			_pendingDeleteComponent.clear();
			_pendingDeleteGameObjects.clear();

			GESA_LOG("Scene '" << _name << "' destroyed");
		}

		// Activable
		void Scene::onActivate()
		{
			IGameObject* g = static_cast<IGameObject*>(_gameObjects->first());
			while (g != nullptr)
			{
				g->updateActive(this);
				g = static_cast<IGameObject*>(_gameObjects->next());
			}
		}

		void Scene::onDeactivate()
		{
			IGameObject* g = static_cast<IGameObject*>(_gameObjects->first());
			while (g != nullptr)
			{
				g->updateActive(this);
				g = static_cast<IGameObject*>(_gameObjects->next());
			}
		}

		// IScene
		uint64_t Scene::getBuildIndex() const
		{
			return _buildIndex;
		}

		const std::string& Scene::getName() const
		{
			return _name;
		}

		IGameObject* Scene::getGameObjectOfType(const std::type_index& type)
		{
			std::unordered_map<std::type_index, Containers::IPool*>::iterator poolIt = _componentsPool.find(type);
			if (poolIt == _componentsPool.end()) return nullptr;

			IComponent* comp = static_cast<IComponent*>(poolIt->second->first());
			if (comp == nullptr) return nullptr;

			return comp->getGameObject();
		}

		std::vector<IGameObject*> Scene::getGameObjectsOfType(const std::type_index& type)
		{
			std::vector<IGameObject*> gos;

			std::unordered_map<std::type_index, Containers::IPool*>::iterator poolIt = _componentsPool.find(type);
			if (poolIt == _componentsPool.end()) return gos;

			IComponent* component = static_cast<IComponent*>(poolIt->second->first());
			while (component != nullptr)
			{
				gos.push_back(component->getGameObject());
				component = static_cast<IComponent*>(poolIt->second->next());
			}

			return gos;
		}

		IGameObject* Scene::instantiate(const std::string& name)
		{
			void* gAlloc = _gameObjects->allocate();

			if (!gAlloc)
			{
				GESA_ERROR("Scene::instantiate — failed to allocate GameObject '" << name << "'");
				return nullptr;
			}

			IGameObject* gameObject = new (gAlloc) GameObject();
			_gameObjects->markActive(gAlloc);

			gameObject->setSceneId(_buildIndex);
			gameObject->setName(name);
			gameObject->setId(_gId++);

			gameObject->updateActive(this);

			GESA_VERBOSE("Instantiated GameObject '" << name << "' (id=" << gameObject->getId() << ") in scene '" << _name << "'");

			return gameObject;
		}

		void Scene::remove(IGameObject* go)
		{
			if (go == nullptr)
			{
				GESA_WARNING("Scene::remove — null GameObject");
				return;
			}
			_pendingDeleteGameObjects.push_back(go);
		}

		void Scene::setBuildIndex(uint64_t bi)
		{
			_buildIndex = bi;
		}

		void Scene::setName(const std::string& name)
		{
			_name = name;
		}

		IComponent* Scene::addComponent(IGameObject* g, const std::type_index& type)
		{
			if (g == nullptr)
			{
				GESA_ERROR("Scene::addComponent — null GameObject");
				return nullptr;
			}

			IComponent* existing = g->getComponent(type);
			if (existing != nullptr)
			{
				GESA_WARNING("Scene::addComponent — GameObject '" << g->getName() << "' already has component " << type.name() << ". Remove it first.");
				return nullptr;
			}

			std::unordered_map<std::type_index, Containers::IPool*>::iterator poolIt = _componentsPool.find(type);
			if (poolIt == _componentsPool.end())
			{
				GESA_ERROR("Scene::addComponent — no pool registered for component type " << type.name());
				return nullptr;
			}

			void* alloc = poolIt->second->allocate();
			if (alloc == nullptr)
			{
				GESA_ERROR("Scene::addComponent — pool allocation failed for " << type.name());
				return nullptr;
			}

			IComponent* comp = NameFactory<IComponent>::create(type, alloc);
			if (comp == nullptr)
			{
				GESA_ERROR("Scene::addComponent — NameFactory failed to create " << type.name());
				poolIt->second->free(alloc);
				return nullptr;
			}

			poolIt->second->markActive(alloc);

			g->addComponent(comp);
			comp->setGameObject(g);

			comp->onAwake();

			comp->updateActive(static_cast<IActivable*>(g));

			return comp;
		}

		void Scene::removeComponent(IGameObject* g, const std::type_index& type)
		{
			if (g == nullptr)
			{
				GESA_WARNING("Scene::removeComponent — null GameObject");
				return;
			}

			IComponent* comp = g->getComponent(type);
			if (comp == nullptr)
			{
				GESA_WARNING("Scene::removeComponent — GameObject '" << g->getName() << "' has no component " << type.name());
				return;
			}

			g->removeComponent(type);

			_pendingDeleteComponent.push_back(std::make_pair(type, comp));
		}

	}
}
