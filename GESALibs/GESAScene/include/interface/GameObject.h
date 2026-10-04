// GameObject.h
#pragma once
#include "interfaces/IScene.h"
#include "Activable.h"

namespace GESA
{
    namespace Scene
    {
        class GameObject : public IGameObject, public Activable
        {
            public:

                GameObject() = default;
                ~GameObject() override = default;

                template<typename T>
                T* getComponent();

                template<typename T>
                T* addComponent();

                template<typename T>
                void removeComponent();

                IComponent* getComponent(const std::type_index& type) override;
                IComponent* addComponent(const std::type_index& type) override;
                void removeComponent(const std::type_index& type) override;

                const std::string& getName() const override;
                void setName(const std::string& name) override;
                uint64_t getId() const override;
                uint64_t getSceneId() const override;

            protected:
                void setId(uint64_t id) override;
                void setSceneId(uint64_t sceneId) override;

                IComponent* addComponent(IComponent* component);


            private:

                std::vector<IComponent*> _components;
                std::string _name;
                uint64_t _id = 0;
                uint64_t _sceneId = 0;
        };

        template<typename T>
        T* GameObject::getComponent() 
        { 
            return static_cast<T*>(getComponent(typeid(T)));
        }

        template<typename T>
        T* GameObject::addComponent() 
        { 
            return static_cast<T*>(addComponent(typeid(T))); 
        }

        template<typename T>
        void GameObject::removeComponent() 
        { 
            removeComponent(typeid(T));
        }
    }
}