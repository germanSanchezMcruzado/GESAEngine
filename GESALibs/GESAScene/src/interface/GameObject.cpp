// GameObject.cpp
#include "GameObject.h"

namespace GESA
{
    namespace Scene
    {
        IComponent* GameObject::getComponent(const std::type_index& type)
        {
            for (IComponent* comp : _components)
            {
                if (std::type_index(typeid(*comp)) == type) return comp;
            }

            return nullptr;
        }

        IComponent* GameObject::addComponent(const std::type_index& type)
        {
            // TODO: use pool to create the component
            return nullptr;
        }

        void GameObject::removeComponent(const std::type_index& type)
        {
            for (std::vector<IComponent*>::iterator it = _components.begin(); it != _components.end(); ++it)
            {
                if (std::type_index(typeid(**it)) == type)
                {
                    //TODO: Call pool destruction and on destroy
                    _components.erase(it);
                    return;
                }
            }
        }

        /// <summary>
        /// Private funciton call by serializer and scene loader/unloader to attach components
        /// </summary>
        /// <param name="component"></param>
        /// <returns></returns>
        IComponent* GameObject::addComponent(IComponent* component)
        {
            _components.push_back(component);
            return component;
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

    }
}