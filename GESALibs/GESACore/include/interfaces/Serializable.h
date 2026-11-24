#pragma once
#include <string>
#include <typeindex>
#include <functional>
#include <map>
#include <unordered_map>

namespace GESA
{
	namespace Serializable
	{
		struct PropertyInfo
		{
			std::type_index type;
			std::string name;
			bool exposed;
			std::function<void*(void* obj)> getter;
			PropertyInfo() : type(typeid(void)) {}
			PropertyInfo(std::type_index t, std::string n, bool e, std::function<void*(void* obj)> g) : type(t), name(std::move(n)), exposed(e), getter(std::move(g)) {}
		};

		/// <summary>
		/// Class that holds all the registered properties of each serializable, if a property is registered to a non serializable it will be ignored.
		/// Note that serializables can inherit their serializables properties form base classes.
		/// These props are stored to later be serialized/deserialized for other purposes.
		/// When serializing or deserializing the engine always looks if the prop is registered and if its leaf or serializable, until it reaches a leaf and then tracks back.
		/// This class does not build new objs, for that purpose use name factory, this class assumes the data is already in memory
		/// </summary>
		class SerializableRegistry
		{
			public:

				static void registerProperty(const std::type_index& type, const PropertyInfo& p)
				{
					getPropertyMap()[type][p.name] = p;
				}

				static void registerName(const std::string& name, const std::type_index& type)
				{
					getNameToTypeMap().insert_or_assign(name, type);
					getTypeToNameMap().insert_or_assign(type, name);
				}

				static const std::string* getName(const std::type_index& type)
				{
					std::unordered_map<std::type_index, std::string>& map = getTypeToNameMap();
					std::unordered_map<std::type_index, std::string>::iterator it = map.find(type);
					if (it == map.end()) return nullptr;
					return &it->second;
				}

				static void* getPropertyPtr(const std::type_index& type, const std::string& name, void* obj)
				{
					std::unordered_map<std::type_index, std::unordered_map<std::string, PropertyInfo>>& map = getPropertyMap();
					std::unordered_map<std::type_index, std::unordered_map<std::string, PropertyInfo>>::iterator typeIt = map.find(type);
					if (typeIt == map.end()) return nullptr;

					std::unordered_map<std::string, PropertyInfo>::iterator propIt = typeIt->second.find(name);
					if (propIt == typeIt->second.end()) return nullptr;

					return propIt->second.getter(obj);
				}

				static const std::unordered_map<std::string, PropertyInfo>* getProperties(const std::type_index& type)
				{
					std::unordered_map<std::type_index, std::unordered_map<std::string, PropertyInfo>>& map = getPropertyMap();
					std::unordered_map<std::type_index, std::unordered_map<std::string, PropertyInfo>>::iterator it = map.find(type);
					if (it == map.end()) return nullptr;
					return &it->second;
				}

				static const std::type_index* getType(const std::string& name)
				{
					std::map<std::string, std::type_index>& map = getNameToTypeMap();
					std::map<std::string, std::type_index>::iterator it = map.find(name);
					if (it == map.end()) return nullptr;
					return &it->second;
				}

			private:

				static std::unordered_map<std::type_index, std::unordered_map<std::string, PropertyInfo>>& getPropertyMap()
				{
					static std::unordered_map<std::type_index, std::unordered_map<std::string, PropertyInfo>> map;
					return map;
				}

				static std::map<std::string, std::type_index>& getNameToTypeMap()
				{
					static std::map<std::string, std::type_index> map;
					return map;
				}

				static std::unordered_map<std::type_index, std::string>& getTypeToNameMap()
				{
					static std::unordered_map<std::type_index, std::string> map;
					return map;
				}
		};

		#define _SERIALIZABLE_1(ClassName) \
			using SelfType = ClassName;

		#define _SERIALIZABLE_2(ClassName, BaseClass) \
			using SelfType = ClassName;

		#define _GET_MACRO(_1, _2, NAME, ...) NAME

		//Macro that starts the serializable process, marks the base and derived types
		#define SERIALIZABLE(...) _GET_MACRO(__VA_ARGS__, _SERIALIZABLE_2, _SERIALIZABLE_1)(__VA_ARGS__)

		#define _REGISTER_SERIALIZABLE_1(ClassName) \
			static inline bool _regname_##ClassName = []() { \
				GESA::Serializable::SerializableRegistry::registerName(#ClassName, typeid(ClassName)); \
				return true; \
			}();

		#define _REGISTER_SERIALIZABLE_2(ClassName, BaseClass) \
			static inline bool _regname_##ClassName = []() { \
				GESA::Serializable::SerializableRegistry::registerName(#ClassName, typeid(ClassName)); \
				const std::unordered_map<std::string, GESA::Serializable::PropertyInfo>* baseProps = \
					GESA::Serializable::SerializableRegistry::getProperties(typeid(BaseClass)); \
				if (baseProps != nullptr) { \
					for (const std::pair<const std::string, GESA::Serializable::PropertyInfo>& pair : *baseProps) { \
						GESA::Serializable::SerializableRegistry::registerProperty(typeid(ClassName), pair.second); \
					} \
				} \
				return true; \
			}();

		#define _GET_REG_SER_MACRO(_1, _2, NAME, ...) NAME

		//this MUST go after serializable
		#define REGISTER_SERIALIZABLE(...) _GET_REG_SER_MACRO(__VA_ARGS__, _REGISTER_SERIALIZABLE_2, _REGISTER_SERIALIZABLE_1)(__VA_ARGS__)

		#define EXPAND(x) x

		#define PROPERTY(...) EXPAND(_GET_PROP_MACRO(__VA_ARGS__, _IMP_PROPERTY_FULL, _IMP_PROPERTY_DEFAULT)(__VA_ARGS__))
		#define _GET_PROP_MACRO(_1, _2, _3, _4, NAME, ...) NAME

		#define _IMP_PROPERTY_DEFAULT(Type, Name, Default) \
			EXPAND(_IMP_PROPERTY_FULL(Type, Name, Default, true))

		#define _IMP_PROPERTY_FULL(Type, Name, Default,exposed) \
			Type Name = Default; \
			struct _propReg_##Name { \
				_propReg_##Name() { \
					static bool once = []() { \
						GESA::Serializable::SerializableRegistry::registerProperty(typeid(SelfType), { typeid(Type), #Name, exposed, \
							[](void* obj) -> void* { return &static_cast<SelfType*>(obj)->Name; } \
						}); \
						return true; \
					}(); \
					(void)once; \
				} \
			}; \
			inline static _propReg_##Name _propRegInstance_##Name{};
	}
}