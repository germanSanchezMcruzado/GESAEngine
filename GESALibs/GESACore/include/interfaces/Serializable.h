#pragma once
#include <string>
#include <typeindex>
#include <functional>
#include <unordered_map>

namespace GESA
{
	namespace Serializable
	{
		struct PropertyInfo
		{
			std::type_index type = typeid(void);
			std::string name;
			std::function<void*(void* obj)> getter;
		};

		/// <summary>
		/// Class that handles all the serializables properties and functions.
		/// This class contains a map foreach type to a map of name to property info.
		/// One class CANNOT have 2 equal properties (same name) 
		/// </summary>
		class SerializableRegistry	
		{
			public:
				static void registerProperty(const std::type_index& type,const PropertyInfo& p)
				{
					getPropertyMap()[type][p.name] = p;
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

			private:

				static std::unordered_map<std::type_index, std::unordered_map<std::string, PropertyInfo>>& getPropertyMap()
				{
					static std::unordered_map<std::type_index, std::unordered_map<std::string, PropertyInfo>> _propertyMap;
					return _propertyMap;
				}
		};

		#define SERIALIZABLE(ClassName) \
			using SelfType = ClassName;

		#define PROPERTY(Type, Name, Default) \
			Type Name = Default; \
			inline static bool _reg_##Name = []() { \
				GESA::Serializable::SerializableRegistry::registerProperty(typeid(SelfType), { typeid(Type), #Name, \
					[](void* obj) -> void* { return &static_cast<SelfType*>(obj)->Name; } \
				}); \
				return true; \
			}();
 
	}
}