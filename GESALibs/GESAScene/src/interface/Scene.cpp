#include "Scene.h"
#include "GameObject.h"
#include "Component.h"
#include "Transform.h"

#include "containers/Pool.h"
#include "interfaces/NameFactory.h"
#include "interfaces/Log.h"

namespace GESA
{
	namespace Scene
	{
		uint64_t Scene::_gId = 0;
		ExecutionMode Scene::_mode = ExecutionMode::Running;

		// ISystem
		//IMPORTANT THIS DOES NOT call objs on init, it is supposed to be called on create or update, this init is supposed to happen later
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
			//if not running return
			if (_mode != ExecutionMode::Running) return;

			//Process pending deletes

			processPendingDelete();

			//Update components
			for (std::pair<const std::type_index, Containers::IPool*>& poolEntry : _componentsPool)
			{
				poolEntry.second->forEach([](void* ptr)
				{
					IComponent* component = static_cast<IComponent*>(ptr);
					if (component->getActive())
					{
						if (!component->awaked())
						{
							component->onAwake();
							component->setAwaked();
						}
						else if (!component->started())
						{
							component->onStart();
							component->setStarted();
						}
						else
						{
							//with this we avoid starting or awaking AND updating in the same frame
							component->onUpdate();
						}
					}
				});
			}
		}

		void Scene::onDestroy()
		{
			for (std::pair<const std::type_index, Containers::IPool*>& poolEntry : _componentsPool)
			{
				poolEntry.second->forEach([](void* ptr)
				{
					IComponent* component = static_cast<IComponent*>(ptr);
					if (component->awaked())
					{
						component->onDestroy();
					}
				});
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
			_gameObjects->forEach([this](void* ptr)
			{
				IGameObject* g = static_cast<IGameObject*>(ptr);
				g->updateActive(this);
			});
		}

		void Scene::onDeactivate()
		{
			_gameObjects->forEach([this](void* ptr)
			{
				IGameObject* g = static_cast<IGameObject*>(ptr);
				g->updateActive(this);
			});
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

			IGameObject* result = nullptr;
			poolIt->second->forEach([&result](void* ptr)
			{
				if (result == nullptr)
				{
					IComponent* comp = static_cast<IComponent*>(ptr);
					result = comp->getGameObject();
				}
			});

			return result;
		}

		IGameObject* Scene::getGameObject(const uint64_t goId)
		{
			IGameObject* result = nullptr;
			
			std::unordered_map<uint64_t, IGameObject*>::iterator it = _cachedObjs.find(goId);
			
			if (it != _cachedObjs.end())
			{
				result = it->second;
			}

			return result;
		}

		std::vector<IGameObject*> Scene::getGameObjectsOfType(const std::type_index& type)
		{
			std::vector<IGameObject*> gos;

			std::unordered_map<std::type_index, Containers::IPool*>::iterator poolIt = _componentsPool.find(type);
			if (poolIt == _componentsPool.end()) return gos;

			poolIt->second->forEach([&gos](void* ptr)
			{
				IComponent* component = static_cast<IComponent*>(ptr);
				gos.push_back(component->getGameObject());
			});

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

			_cachedObjs[gameObject->getId()] = gameObject;

			gameObject->updateActive(this);

			GESA_VERBOSE("Instantiated GameObject '" << name << "' (id=" << gameObject->getId() << ") in scene '" << _name << "'");

			return gameObject;
		}

		//CALLED ONLY BY SERIALIZER/DESERIALIZER
		IGameObject* Scene::instantiate(const std::string& name, uint64_t id)
		{
			if (_cachedObjs.find(id) != _cachedObjs.end())
			{
				GESA_ERROR("Scene::instantiate — duplicate id " << id << " for GameObject '" << name << "'");
				return nullptr;
			}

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
			gameObject->setId(id);

			if (id >= _gId) _gId = id + 1;

			_cachedObjs[id] = gameObject;

			gameObject->updateActive(this);

			GESA_VERBOSE("Restored GameObject '" << name << "' (id=" << id << ") in scene '" << _name << "'");

			return gameObject;
		}

		void Scene::remove(IGameObject* go)
		{
			if (go == nullptr)
			{
				GESA_WARNING("Scene::removeGameObject null GameObject");
				return;
			}

			if (std::find(_pendingDeleteGameObjects.begin(), _pendingDeleteGameObjects.end(), go) != _pendingDeleteGameObjects.end())
			{
				GESA_WARNING("Scene::removeGameObject skipping duplicated remove GameObject");
				return;
			}

			//now get the transform by searching the graph
			Transform* t = static_cast<Transform*>(go->getComponent(typeid(Transform)));
			if (t != nullptr)
			{
				for (int i = t->getChildCount() - 1; i >= 0; --i)
				{
					remove(t->getChild(i)->getGameObject());
				}
				t->setParent(nullptr);
			}

			_pendingDeleteGameObjects.push_back(go);

			//if in idle destory now (we reuse the function)
			if (_mode == ExecutionMode::Idle)
			{
				processPendingDelete();
			}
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

			if (type == std::type_index(typeid(Transform)))
			{
				GESA_WARNING("Scene::removeComponent — Cannot remove Transform component from '" << g->getName() << "'");
				return;
			}

			IComponent* comp = g->getComponent(type);
			if (comp == nullptr)
			{
				GESA_WARNING("Scene::removeComponent — GameObject '" << g->getName() << "' has no component " << type.name());
				return;
			}

			//if in running mode add to list
			std::vector<std::pair<std::type_index, IComponent*>>::iterator it = std::find(_pendingDeleteComponent.begin(), _pendingDeleteComponent.end(), std::pair<std::type_index, IComponent*>(type,comp));

			if (it != _pendingDeleteComponent.end())
			{
				GESA_WARNING("Scene::removeComponent — skipping duplicated remove Component	");
				return;
			}

			_pendingDeleteComponent.push_back(std::make_pair(type, comp));

			g->getComponentsMap().erase(type); //we destroy it here to avoid loops and also the getComp will fail

			//if in idle destory now (we reuse the function)
			if (_mode == ExecutionMode::Idle)
			{
				processPendingDelete();
			}
		}
	
		std::vector<IGameObject*> Scene::getAllGameObjects()
		{
			std::vector<IGameObject*> result;
			_gameObjects->forEach([&result](void* ptr)
			{
				result.push_back(static_cast<IGameObject*>(static_cast<GameObject*>(ptr)));
			});
			return result;
		}

		void Scene::processPendingDelete()
		{
			std::vector<IGameObject*> localDeleteGOs;
			std::vector<std::pair<std::type_index, IComponent*>> localDeleteComps;

			localDeleteGOs.swap(_pendingDeleteGameObjects);
			localDeleteComps.swap(_pendingDeleteComponent);

			// Queue components from deleted GOs
			for (IGameObject* g : localDeleteGOs)
			{
				std::unordered_map<std::type_index, IComponent*>& compMap = g->getComponentsMap();
				for (std::pair<const std::type_index, IComponent*>& entry : compMap)
				{
					localDeleteComps.push_back(std::make_pair(entry.first, entry.second));
				}
				_cachedObjs.erase(g->getId());
				_gameObjects->remove(g);
			}

			// Destroy components — index loop because onDestroy may queue more
			int safetyLimit = 40000;
			for (size_t i = 0; i < localDeleteComps.size() && safetyLimit > 0; ++i, --safetyLimit)
			{
				std::pair<std::type_index, IComponent*>& entry = localDeleteComps[i];
				if (entry.second->awaked())
				{
					entry.second->onDestroy();
				}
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
		}

	}
}