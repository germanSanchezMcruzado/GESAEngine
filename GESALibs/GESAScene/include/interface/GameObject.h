#pragma once
#include "interfaces/IScene.h"
#include "interfaces/Log.h"
#include "Activable.h"
#include "JSONSerializer.h"

namespace GESA
{
	namespace Scene
	{
		class Scene;
		class Component;

		class GameObject : public IGameObject, public Activable
		{
			public:

				GameObject() = default;
				~GameObject() override = default;

				// Template wrappers 
				template<typename T>
				T* getComponent();

				template<typename T>
				T* addComponent();

				template<typename T>
				void removeComponent();

				const std::unordered_map<std::type_index, Component*> getAllComponents();

				const std::string& getName() const override;
				void setName(const std::string& name) override;
				uint64_t getId() const override;
				uint64_t getSceneId() const override;

				// IGameObject overrides
				IComponent* getComponent(const std::type_index& type) override;
				IComponent* addComponent(const std::type_index& type) override;
				void removeComponent(const std::type_index& type) override;

			protected:

				friend class Scene;
				friend class SceneSerializer;

				void setId(uint64_t id) override;
				void setSceneId(uint64_t sceneId) override;

				void onActivate() override;
				void onDeactivate() override;

				/// Private function called by serializer and scene loader/unloader to attach components
				IComponent* addComponent(IComponent* component) override;

				std::unordered_map<std::type_index, IComponent*>& getComponentsMap() override;

			private:

				std::unordered_map<std::type_index, IComponent*> _componentsMap;

				std::string _name;
				uint64_t _id = 0;
				uint64_t _sceneId = 0;
		};

		template<typename T>
		T* GameObject::getComponent()
		{
			return static_cast<T*>(getComponent(std::type_index(typeid(T))));
		}

		template<typename T>
		T* GameObject::addComponent()
		{
			return static_cast<T*>(addComponent(std::type_index(typeid(T))));
		}

		template<typename T>
		void GameObject::removeComponent()
		{
			removeComponent(std::type_index(typeid(T)));
		}

		// Register GameObject* as a serializable reference (stored as id)
		static inline bool _regGameObjectRef = []() {
			GESA::Serializable::JSONSerializer::registerSerializeFunc(typeid(GameObject*),
				[](const void* data) -> nlohmann::json {
					GameObject* ptr = *static_cast<GameObject* const*>(data);
					return ptr ? ptr->getId() : (uint64_t)UINT64_MAX;
				});
			GESA::Serializable::JSONSerializer::registerDeserializeFunc(typeid(GameObject*),
				[](const nlohmann::json& j, void* data) {
					*static_cast<uint64_t*>(data) = j.get<uint64_t>();
				});
			return true;
		}();
	}
}
