#include "interfaces/NameFactory.h"
#include "interfaces/Log.h"
#include "containers/Pool.h"
#include "SceneSerializer.h"
#include "Scene.h"
#include "GameObject.h"
#include "Transform.h"
#include "Serial.h"
#include "interfaces/Serializable.h"

namespace GESA
{
	namespace Scene
	{
		void SceneSerializer::deserialize(const nlohmann::json& input, Scene* scene)
		{
			if (!input.contains("gameObjects"))
			{
				GESA_WARNING("SceneSerializer::deserialize — no 'gameObjects' array found");
				return;
			}

			const nlohmann::json& gameObjects = input["gameObjects"];

			for (size_t i = 0; i < gameObjects.size(); i++)
			{
				const nlohmann::json& goJson = gameObjects[i];

				// Instantiate GameObject
				std::string name = goJson.value("name", "Unnamed");
				IGameObject* go = scene->instantiate(name);

				if (go == nullptr)
				{
					GESA_ERROR("SceneSerializer::deserialize — failed to instantiate GameObject '" << name << "'");
					continue;
				}

				// Restore id if present
				if (goJson.contains("id"))
				{
					go->setId(goJson["id"].get<uint64_t>());
				}

				// Deserialize components
				if (!goJson.contains("components")) continue;

				const nlohmann::json& components = goJson["components"];

				for (size_t c = 0; c < components.size(); c++)
				{
					const nlohmann::json& compJson = components[c];

					if (!compJson.contains("type"))
					{
						GESA_WARNING("SceneSerializer::deserialize — component without 'type' in GO '" << name << "', skipping");
						continue;
					}

					std::string typeName = compJson["type"].get<std::string>();

					// Resolve type_index from name
					const std::type_index* typeIndex = NameFactory<IComponent>::getTypeIndex(typeName);
					if (typeIndex == nullptr)
					{
						GESA_ERROR("SceneSerializer::deserialize — unknown component type '" << typeName << "' in GO '" << name << "'");
						continue;
					}

					// Create component in pool via Scene::addComponent
					IComponent* comp = scene->addComponent(go, *typeIndex);
					if (comp == nullptr)
					{
						GESA_ERROR("SceneSerializer::deserialize — failed to add component '" << typeName << "' to GO '" << name << "'");
						continue;
					}

					// Fill properties via generic serializer
					Serializable::Serial::deserialize(*typeIndex, compJson, comp);
				}
			}

			//now UPDATE ALL transforms
			std::vector<IGameObject*> gos = scene->getAllGameObjects();
			for (IGameObject* go : gos)
			{
				Transform* t = static_cast<Transform*>(go->getComponent(typeid(Transform)));
				if (t) t->setup();
			}

			scene->setBuildIndex(input["bi"]);

			GESA_LOG("SceneSerializer::deserialize — loaded " << gameObjects.size() << " GameObjects for scene '" << scene->getName() << "'");
		}

		nlohmann::json SceneSerializer::serialize(Scene* scene)
		{
			nlohmann::json output;
			nlohmann::json gameObjectsJson = nlohmann::json::array();

			output["bi"] = scene->getBuildIndex();

			scene->_gameObjects->forEach([&gameObjectsJson, &scene](void* ptr)
			{
				GameObject* go = static_cast<GameObject*>(ptr);

				nlohmann::json goJson;
				goJson["name"] = go->getName();
				goJson["id"] = go->getId();

				nlohmann::json componentsJson = nlohmann::json::array();

				std::unordered_map<std::type_index, IComponent*>& compMap = go->getComponentsMap();
				for (std::pair<const std::type_index, IComponent*>& entry : compMap)
				{
					nlohmann::json compJson;

					// Get type name from SerializableRegistry
					const std::unordered_map<std::string, Serializable::PropertyInfo>* properties =
						Serializable::SerializableRegistry::getProperties(entry.first);

					if (properties == nullptr) continue;

					// Get human-readable name from SerializableRegistry (reverse lookup)
					const std::string* typeName = Serializable::SerializableRegistry::getName(entry.first);
					if (typeName == nullptr)
					{
						compJson["type"] = entry.first.name(); // fallback to mangled name
					}
					else
					{
						compJson["type"] = *typeName;
					}

					for (const std::pair<const std::string, Serializable::PropertyInfo>& prop : *properties)
					{
						void* propPtr = prop.second.getter(entry.second);
						compJson[prop.first] = Serializable::Serial::serialize(prop.second.type, propPtr);
					}

					componentsJson.push_back(compJson);
				}

				goJson["components"] = componentsJson;
				gameObjectsJson.push_back(goJson);
			});

			output["gameObjects"] = gameObjectsJson;

			return output;
		}
	}
}