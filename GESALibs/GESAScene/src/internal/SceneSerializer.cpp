#include "interfaces/NameFactory.h"
#include "interfaces/Log.h"
#include "containers/Pool.h"
#include "SceneSerializer.h"
#include "Scene.h"
#include "GameObject.h"
#include "Transform.h"
#include "Serial.h"
#include "interfaces/Serializable.h"
#include "JSONSerializer.h"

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

			std::unordered_map<IComponent**, std::type_index> unreferencedComponents;
			std::vector<IGameObject**> unreferencedGOs;

			for (size_t i = 0; i < gameObjects.size(); i++)
			{
				const nlohmann::json& goJson = gameObjects[i];

				// Instantiate GameObject
				std::string name = goJson.value("name", "Unnamed");
			
				uint64_t id = goJson.value("id", (uint64_t)-1);
				IGameObject* go = (id != (uint64_t)-1) ? scene->instantiate(name, id) : scene->instantiate(name);

				if (go == nullptr)
				{
					GESA_ERROR("SceneSerializer::deserialize — failed to instantiate GameObject '" << name << "'");
					continue;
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

					//collect dangling data
					const std::unordered_map<std::string, Serializable::PropertyInfo>* properties = Serializable::SerializableRegistry::getProperties(*typeIndex);

					for (std::pair<std::string, Serializable::PropertyInfo> prop : *properties)
					{
						//see if its a component or a GO
						std::string pointeeName = NameFactory<IComponent*>::getName(prop.second.type);
						if (pointeeName != "unknown" )
						{
							//its a component * add it
							IComponent** ref = static_cast<IComponent**>(prop.second.getter(comp));
							const std::type_index* pointeeType = NameFactory<IComponent>::getTypeIndex(pointeeName);
							if (pointeeType != nullptr)
							{
								unreferencedComponents.insert({ ref, *pointeeType });//we store the type pointed of the pointer not the pointer
							}
						}

						if (std::type_index(typeid(GameObject*)) == prop.second.type)
						{
							unreferencedGOs.push_back(static_cast<IGameObject**>(prop.second.getter(comp)));
						}
					}

					if (properties == nullptr) continue;

					// Fill properties via generic serializer
					Serializable::JSONSerializer::deserialize(*typeIndex, compJson, comp);
				}
			}

			scene->setBuildIndex(input["bi"]);
			scene->setName(input["name"]);

			//Now fix all pointers
			for (IGameObject** go : unreferencedGOs)
			{
				//this contains an id check it
				uint64_t id = (uint64_t)*go;
				if (id == UINT64_MAX)
				{ 
					*go = nullptr; 
					continue; 
				}

				IGameObject* refed = scene->getGameObject((uint64_t)id);
				if (refed == nullptr)
				{
					*go = nullptr;
					GESA_WARNING("SceneSerializer::deserialize - Error trying to find ref go pointer");
				}
				else
				{
					*go = refed;
				}
			}

			for (std::pair<IComponent**, std::type_index> pair : unreferencedComponents)
			{
				//the id contains the id of go, find the component there
				uint64_t id = (uint64_t)*pair.first;
				if (id == UINT64_MAX)
				{ 
					*pair.first = nullptr; 
					continue; 
				}

				IGameObject* refed = scene->getGameObject((uint64_t)id);

				if (refed == nullptr)
				{
					*pair.first = nullptr;
					GESA_WARNING("SceneSerializer::deserialize - Error trying to find ref component pointer");
				}
				else
				{
					*pair.first = refed->getComponent(pair.second);
				}
			}

			GESA_LOG("SceneSerializer::deserialize — loaded " << gameObjects.size() << " GameObjects for scene '" << scene->getName() << "'");
		}

		nlohmann::json SceneSerializer::serialize(Scene* scene)
		{
			nlohmann::json output;
			nlohmann::json gameObjectsJson = nlohmann::json::array();

			output["bi"] = scene->getBuildIndex();
			output["name"] = scene->getName();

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
					const std::unordered_map<std::string, Serializable::PropertyInfo>* properties = Serializable::SerializableRegistry::getProperties(entry.first);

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
						compJson[prop.first] = Serializable::JSONSerializer::serialize(prop.second.type, propPtr);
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