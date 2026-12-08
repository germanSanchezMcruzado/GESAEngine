#include "JSONSerializer.h"
#include "interfaces/Serializable.h"
#include "interfaces/Log.h"

#include <cstdint>
#include <vector>
#include <string>

namespace GESA
{
	namespace Serializable
	{
		static bool _registered = []()
		{
			// ===== DESERIALIZE =====

			// int types
			JSONSerializer::registerDeserializeFunc(typeid(int8_t), [](const nlohmann::json& j, void* p) { *static_cast<int8_t*>(p) = j.get<int8_t>(); });
			JSONSerializer::registerDeserializeFunc(typeid(int16_t), [](const nlohmann::json& j, void* p) { *static_cast<int16_t*>(p) = j.get<int16_t>(); });
			JSONSerializer::registerDeserializeFunc(typeid(int32_t), [](const nlohmann::json& j, void* p) { *static_cast<int32_t*>(p) = j.get<int32_t>(); });
			JSONSerializer::registerDeserializeFunc(typeid(int64_t), [](const nlohmann::json& j, void* p) { *static_cast<int64_t*>(p) = j.get<int64_t>(); });
			JSONSerializer::registerDeserializeFunc(typeid(uint8_t), [](const nlohmann::json& j, void* p) { *static_cast<uint8_t*>(p) = j.get<uint8_t>(); });
			JSONSerializer::registerDeserializeFunc(typeid(uint16_t), [](const nlohmann::json& j, void* p) { *static_cast<uint16_t*>(p) = j.get<uint16_t>(); });
			JSONSerializer::registerDeserializeFunc(typeid(uint32_t), [](const nlohmann::json& j, void* p) { *static_cast<uint32_t*>(p) = j.get<uint32_t>(); });
			JSONSerializer::registerDeserializeFunc(typeid(uint64_t), [](const nlohmann::json& j, void* p) { *static_cast<uint64_t*>(p) = j.get<uint64_t>(); });

			// int (platform-dependent, may differ from int32_t)
			JSONSerializer::registerDeserializeFunc(typeid(int), [](const nlohmann::json& j, void* p) { *static_cast<int*>(p) = j.get<int>(); });
			JSONSerializer::registerDeserializeFunc(typeid(unsigned int), [](const nlohmann::json& j, void* p) { *static_cast<unsigned int*>(p) = j.get<unsigned int>(); });
			JSONSerializer::registerDeserializeFunc(typeid(long), [](const nlohmann::json& j, void* p) { *static_cast<long*>(p) = j.get<long>(); });
			JSONSerializer::registerDeserializeFunc(typeid(unsigned long), [](const nlohmann::json& j, void* p) { *static_cast<unsigned long*>(p) = j.get<unsigned long>(); });
			JSONSerializer::registerDeserializeFunc(typeid(long long), [](const nlohmann::json& j, void* p) { *static_cast<long long*>(p) = j.get<long long>(); });
			JSONSerializer::registerDeserializeFunc(typeid(unsigned long long), [](const nlohmann::json& j, void* p) { *static_cast<unsigned long long*>(p) = j.get<unsigned long long>(); });

			// Float types
			JSONSerializer::registerDeserializeFunc(typeid(float), [](const nlohmann::json& j, void* p) { *static_cast<float*>(p) = j.get<float>(); });
			JSONSerializer::registerDeserializeFunc(typeid(double), [](const nlohmann::json& j, void* p) { *static_cast<double*>(p) = j.get<double>(); });
			JSONSerializer::registerDeserializeFunc(typeid(long double), [](const nlohmann::json& j, void* p) { *static_cast<long double*>(p) = j.get<long double>(); });

			// Bool & String
			JSONSerializer::registerDeserializeFunc(typeid(bool), [](const nlohmann::json& j, void* p) { *static_cast<bool*>(p) = j.get<bool>(); });
			JSONSerializer::registerDeserializeFunc(typeid(char), [](const nlohmann::json& j, void* p) { *static_cast<char*>(p) = j.get<char>(); });
			JSONSerializer::registerDeserializeFunc(typeid(std::string), [](const nlohmann::json& j, void* p) { *static_cast<std::string*>(p) = j.get<std::string>(); });

			// Vectors of basic types
			JSONSerializer::registerSerializableVector<int8_t>();
			JSONSerializer::registerSerializableVector<int16_t>();
			JSONSerializer::registerSerializableVector<int32_t>();
			JSONSerializer::registerSerializableVector<int64_t>();
			JSONSerializer::registerSerializableVector<uint8_t>();
			JSONSerializer::registerSerializableVector<uint16_t>();
			JSONSerializer::registerSerializableVector<uint32_t>();
			JSONSerializer::registerSerializableVector<uint64_t>();
			JSONSerializer::registerSerializableVector<int>();
			JSONSerializer::registerSerializableVector<unsigned int>();
			JSONSerializer::registerSerializableVector<long>();
			JSONSerializer::registerSerializableVector<unsigned long>();
			JSONSerializer::registerSerializableVector<long long>();
			JSONSerializer::registerSerializableVector<unsigned long long>();
			JSONSerializer::registerSerializableVector<float>();
			JSONSerializer::registerSerializableVector<double>();
			JSONSerializer::registerSerializableVector<long double>();
			JSONSerializer::registerSerializableVector<bool>();
			JSONSerializer::registerSerializableVector<char>();
			JSONSerializer::registerSerializableVector<std::string>();

			// ===== SERIALIZE =====

			// int types
			JSONSerializer::registerSerializeFunc(typeid(int8_t), [](const void* p) -> nlohmann::json { return *static_cast<const int8_t*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(int16_t), [](const void* p) -> nlohmann::json { return *static_cast<const int16_t*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(int32_t), [](const void* p) -> nlohmann::json { return *static_cast<const int32_t*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(int64_t), [](const void* p) -> nlohmann::json { return *static_cast<const int64_t*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(uint8_t), [](const void* p) -> nlohmann::json { return *static_cast<const uint8_t*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(uint16_t), [](const void* p) -> nlohmann::json { return *static_cast<const uint16_t*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(uint32_t), [](const void* p) -> nlohmann::json { return *static_cast<const uint32_t*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(uint64_t), [](const void* p) -> nlohmann::json { return *static_cast<const uint64_t*>(p); });

			// int (platform-dependent)
			JSONSerializer::registerSerializeFunc(typeid(int), [](const void* p) -> nlohmann::json { return *static_cast<const int*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(unsigned int), [](const void* p) -> nlohmann::json { return *static_cast<const unsigned int*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(long), [](const void* p) -> nlohmann::json { return *static_cast<const long*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(unsigned long), [](const void* p) -> nlohmann::json { return *static_cast<const unsigned long*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(long long), [](const void* p) -> nlohmann::json { return *static_cast<const long long*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(unsigned long long), [](const void* p) -> nlohmann::json { return *static_cast<const unsigned long long*>(p); });

			// Float types
			JSONSerializer::registerSerializeFunc(typeid(float), [](const void* p) -> nlohmann::json { return *static_cast<const float*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(double), [](const void* p) -> nlohmann::json { return *static_cast<const double*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(long double), [](const void* p) -> nlohmann::json { return *static_cast<const long double*>(p); });

			// Bool & String
			JSONSerializer::registerSerializeFunc(typeid(bool), [](const void* p) -> nlohmann::json { return *static_cast<const bool*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(char), [](const void* p) -> nlohmann::json { return *static_cast<const char*>(p); });
			JSONSerializer::registerSerializeFunc(typeid(std::string), [](const void* p) -> nlohmann::json { return *static_cast<const std::string*>(p); });

			return true;
		}();

		void JSONSerializer::registerDeserializeFunc(const std::type_index& type, DeserializeFunc func)
		{
			getDeserializers()[type] = func;
		}

		void JSONSerializer::registerSerializeFunc(const std::type_index& type, SerializeFunc func)
		{
			getSerializers()[type] = func;
		}

		void JSONSerializer::deserialize(const std::type_index& type, const nlohmann::json& input, void* obj)
		{
			// Leaf type
			std::unordered_map<std::type_index, DeserializeFunc>& deserializers = getDeserializers();
			std::unordered_map<std::type_index, DeserializeFunc>::iterator it = deserializers.find(type);
			if (it != deserializers.end())
			{
				it->second(input, obj);
				return;
			}

			// Composite type
			const std::unordered_map<std::string, PropertyInfo>* properties = SerializableRegistry::getProperties(type);

			if (properties == nullptr)
			{
				GESA_WARNING("JSONSerializer::deserialize - Type has no deserializer and is not serializable");
				return;
			}

			for (const std::pair<const std::string, PropertyInfo>& entry : *properties)
			{
				if (!input.contains(entry.first))
				{
					GESA_VERBOSE("JSONSerializer::deserialize - Property '" + entry.first + "' not found in JSON, skipping");
					continue;
				}

				deserialize(entry.second.type, input[entry.first], entry.second.getter(obj));
			}
		}

		nlohmann::json JSONSerializer::serialize(const std::type_index& type, const void* obj)
		{
			// Leaf type
			std::unordered_map<std::type_index, SerializeFunc>& serializers = getSerializers();
			std::unordered_map<std::type_index, SerializeFunc>::iterator it = serializers.find(type);
			if (it != serializers.end())
			{
				return it->second(obj);
			}

			// Composite type
			const std::unordered_map<std::string, PropertyInfo>* properties = SerializableRegistry::getProperties(type);

			if (properties == nullptr)
			{
				GESA_WARNING("JSONSerializer::serialize - Type has no serializer and is not serializable");
				return nlohmann::json();
			}

			nlohmann::json result;

			for (const std::pair<const std::string, PropertyInfo>& entry : *properties)
			{
				void* propPtr = entry.second.getter(const_cast<void*>(obj));
				result[entry.first] = serialize(entry.second.type, propPtr);
			}

			return result;
		}
	}
}