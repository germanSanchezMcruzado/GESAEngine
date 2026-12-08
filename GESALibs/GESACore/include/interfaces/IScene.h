#pragma once
#include <string>
#include <typeindex>
#include <vector>
#include <functional>
#include <unordered_map>

#include "ISystem.h"

namespace GESA
{
    class Engine;
    class EngineConfigurator;

    namespace Containers
    {
        class IPool; //interface of the Pool<> template
    }

    namespace Scene
    {
        class IGameObject;
        class Scene;
        class SceneManager;
        class Scenes;
        class SceneRegistry;

        struct SceneEntry
        {
            std::string name;
            std::string path;
            uint64_t buildIndex = 0;
        };

        struct ScenesConfig
        {
            uint64_t maxGoId = 0;
            uint64_t defaultSceneIndex = UINT64_MAX;
            std::vector<SceneEntry> scenes;
        };

        class IActivable
        {
            public:
                virtual ~IActivable() = default;

                virtual void setActive(bool a) = 0; //sets local active
                virtual bool getActive() const = 0; //gets final output;
                virtual void updateActive(IActivable* parent) = 0; //propagates active

            protected:

                virtual void onActivate() {};
                virtual void onDeactivate() {};
        };

        class IBehaviour
        {
            public:
                virtual ~IBehaviour() = default;

                virtual void onAwake() {};
                virtual void onStart() {};
                virtual void onUpdate() {};
                virtual void onDestroy() {};
        };

        class IComponent : public IBehaviour, public virtual IActivable
        {
            friend class Scene;

            public:
                virtual IGameObject* getGameObject() const = 0;

            protected:
                virtual void setGameObject(IGameObject* gameObject) = 0;
                virtual bool setStarted() = 0;
                virtual bool started() = 0;

				virtual bool awaked() = 0;
				virtual bool setAwaked() = 0;

        };

        class IGameObject : public virtual IActivable
        {
            friend class Scene;
            friend class SceneSerializer;

            public:

                virtual ~IGameObject() = default;

                virtual const std::string& getName() const = 0;
                virtual void setName(const std::string& name) = 0;
                virtual uint64_t getId() const = 0;
                virtual uint64_t getSceneId() const = 0;

                virtual IComponent* getComponent(const std::type_index& type) = 0;
                virtual IComponent* addComponent(const std::type_index& type) = 0;
                virtual void removeComponent(const std::type_index& type) = 0;

            protected:

                virtual void setId(uint64_t id) = 0;
                virtual void setSceneId(uint64_t sceneId) = 0;

                virtual IComponent* addComponent(IComponent* component) = 0;

                virtual std::unordered_map<std::type_index, IComponent*>& getComponentsMap() = 0;
        };

        class IScene : public ISystem, public virtual IActivable
        {
            friend class SceneManager;
            friend class SceneRegistry;

            public:

                virtual ~IScene() = default;

                virtual uint64_t getBuildIndex() const = 0;
                virtual const std::string& getName() const = 0;

                virtual IGameObject* getGameObjectOfType(const std::type_index& type) = 0;
                virtual IGameObject* getGameObject(const uint64_t goId) = 0;
                virtual std::vector<IGameObject*> getGameObjectsOfType(const std::type_index& type) = 0;
                virtual std::vector<IGameObject*> getAllGameObjects() = 0;

                virtual IGameObject* instantiate(const std::string& name) = 0;
                virtual void remove(IGameObject* go) = 0;

            protected:

                virtual void setBuildIndex(uint64_t bi) = 0;
                virtual void setName(const std::string& name) = 0;
                virtual IGameObject* instantiate(const std::string& name, uint64_t id) = 0;

                virtual IComponent* addComponent(IGameObject* g, const std::type_index& type) = 0;
                virtual void removeComponent(IGameObject* g, const std::type_index& type) = 0;
        };

        class ISceneSystem : public ISystem
        {
            friend class GESA::Engine;
            friend class GESA::EngineConfigurator;
            friend class Scenes;

            public:

                //Scene queries 
                virtual uint64_t getSceneIdByName(const std::string& name) = 0;
                virtual uint64_t getSceneIdByPath(const std::string& path) = 0;
                virtual const std::string& getSceneNameById(uint64_t bi) = 0;
                virtual const std::string& getSceneNameByPath(const std::string& path) = 0;
                virtual const std::string& getScenePathById(uint64_t bi) = 0;
                virtual const std::string& getScenePathByName(const std::string& name) = 0;

                virtual IScene* getSceneById(uint64_t bi) = 0;
                virtual IScene* getSceneByName(const std::string& name) = 0;
                virtual IScene* getSceneByPath(const std::string& path) = 0;

                virtual bool isSceneLoaded(uint64_t bi) = 0;

                //Scene lifecycle  
                virtual void loadAdditive(uint64_t bi) = 0;
                virtual void unloadAdditive(uint64_t bi) = 0;
                virtual void load(uint64_t bi) = 0;
                virtual void unload() = 0;

                //Scene modifying 
                virtual bool renameScene(uint64_t bi, const std::string& newName) = 0;
                virtual bool moveScene(uint64_t bi, const std::string& newPath) = 0;
                virtual bool removeScene(uint64_t bi) = 0;

                //Save  
                virtual void saveScene(uint64_t bi) = 0;

                //GameObjects & Components
                virtual IGameObject* instantiate(const std::string& name, uint64_t scene) = 0;
                virtual void remove(IGameObject* go) = 0;

                virtual IComponent* addComponent(IGameObject* g, const std::type_index& type) = 0;
                virtual void removeComponent(IGameObject* g, const std::type_index& type) = 0;

                virtual IGameObject* getGameObjectOfType(const std::type_index& type, uint64_t scene) = 0;
                virtual IGameObject* getGameObject(const uint64_t goId, uint64_t scene) = 0;
                virtual std::vector<IGameObject*> getGameObjectsOfType(const std::type_index& type, uint64_t scene) = 0;
                virtual std::vector<IGameObject*> getAllGameObjects(uint64_t scene) = 0;

                //Config
                virtual ScenesConfig dumpConfig() = 0;
                virtual void setDefaultScene(uint64_t bi) = 0;

            protected:

                virtual void setExecutionMode(ExecutionMode mode) = 0;

                //configuration
                virtual bool configure(ScenesConfig& config) = 0;

                //Scene creation 
                virtual IScene* createScene(const std::string& name, const std::string& dir, uint64_t bi) = 0;
                virtual IScene* createScene(const std::string& name, const std::string& dir) = 0;
        };

        /// <summary>
        /// Class that registers components with their type id and a function to create the pool.
        /// Using the REGISTER_COMPONENT(ClassName,name,size) Macro you can register the pool function and the component type and factory along with the chunk pool size
        /// </summary>
        class ComponentRegistry
        {
            public:

                static std::unordered_map<std::type_index, std::function<Containers::IPool*()>>& getLoaderMap()
                {
                    static std::unordered_map<std::type_index, std::function<Containers::IPool*()>> map;
                    return map;
                }
        };

        //registers the component, ALSO THE FUNCTIONS TO SERIALIZE AND DESERIALIZE THE POINTERS 
        #define REGISTER_COMPONENT(ClassName, size) \
            static inline bool _regComp##ClassName = []() { \
                ComponentRegistry::getLoaderMap()[std::type_index(typeid(ClassName))] = []() -> Containers::IPool* { \
                    return new Containers::Pool<ClassName, size>(); \
                }; \
                NameFactory<IComponent>::registerType(#ClassName, std::type_index(typeid(ClassName)), [](void* mem) -> IComponent* { \
                    if (mem) return new (mem) ClassName(); \
                    return new ClassName(); \
                }); \
                NameFactory<IComponent*>::registerType(#ClassName, std::type_index(typeid(ClassName*)), [](void* mem) -> IComponent** { \
                    if (mem) return (IComponent**) new (mem) ClassName*(); \
                    return (IComponent**) new ClassName *(); \
                }); \
                GESA::Serializable::JSONSerializer::registerSerializeFunc(typeid(ClassName*), \
                    [](const void* data) -> nlohmann::json { \
                        ClassName* ptr = *static_cast<ClassName* const*>(data); \
                        return ptr ? ptr->getGameObject()->getId() : (uint64_t)UINT64_MAX; \
                    }); \
                GESA::Serializable::JSONSerializer::registerDeserializeFunc(typeid(ClassName*), \
                    [](const nlohmann::json& j, void* data) { \
                        *static_cast<uint64_t*>(data) = j.get<uint64_t>(); \
                    }); \
                return true; \
            }();

    }
}
