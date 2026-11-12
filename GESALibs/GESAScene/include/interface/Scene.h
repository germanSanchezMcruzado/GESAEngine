#pragma once
#include "interfaces/IScene.h"
#include "Activable.h"


namespace GESA
{
	namespace Scene
	{
		class SceneManager;
		class SceneSerializer;

		class Scene : public IScene, public Activable
		{
			public:

				// Activable
				void onActivate() override;
				void onDeactivate() override;

				// IScene public overrides
				uint64_t getBuildIndex() const override;
				const std::string& getName() const override;

				IGameObject* getGameObjectOfType(const std::type_index& type) override;				
				IGameObject* getGameObject(const uint64_t id) override;
				std::vector<IGameObject*> getGameObjectsOfType(const std::type_index& type) override;
				std::vector<IGameObject*> getAllGameObjects() override;

				IGameObject* instantiate(const std::string& name) override; //creates empty GO
				void remove(IGameObject* go) override; //removes GO and its components

			protected:

				friend class SceneManager;
				friend class SceneSerializer;

				// ISystem
				void onInit() override;
				void onUpdate() override;
				void onDestroy() override;

				void setBuildIndex(uint64_t bi) override;
				void setName(const std::string& name) override;

				IGameObject* instantiate(const std::string& name, uint64_t id) override;

				IComponent* addComponent(IGameObject* g, const std::type_index& type) override;
				void removeComponent(IGameObject* g, const std::type_index& type) override;

			private:

				void processPendingDelete();

				static uint64_t _gId;
				static ExecutionMode _mode;

				std::unordered_map<std::type_index, Containers::IPool*> _componentsPool;
				Containers::IPool*  _gameObjects;
				std::unordered_map<uint64_t, IGameObject*> _cachedObjs;

				uint64_t _buildIndex = 0;
				std::string _name;

				std::vector<std::pair<std::type_index, IComponent*>> _pendingDeleteComponent;
				std::vector<IGameObject*> _pendingDeleteGameObjects;

		};

	}
}
