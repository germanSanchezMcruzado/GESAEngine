#pragma once
#include <nlohmann/json.hpp>
#include <vector>
#include "interfaces/Serializable.h"


namespace GESA
{
	namespace Serializable
	{
		class JSONSerializer
		{
			using DeserializeFunc = std::function<void(const nlohmann::json&, void*)>;
			using SerializeFunc = std::function<nlohmann::json(const void*)>;

			public:
				template <typename T>
				static T* deserialize(const nlohmann::json& input, T* obj);

				static void deserialize(const std::type_index& type, const nlohmann::json& input, void* obj);

				static nlohmann::json serialize(const std::type_index& type, const void* obj);

				static void registerDeserializeFunc(const std::type_index& type, DeserializeFunc func);
				static void registerSerializeFunc(const std::type_index& type, SerializeFunc func);

				template<typename T>
				static void registerSerializableVector();

			private:

				static std::unordered_map<std::type_index, DeserializeFunc>& getDeserializers()
				{
					static std::unordered_map<std::type_index, DeserializeFunc> map;
					return map;
				}

				static std::unordered_map<std::type_index, SerializeFunc>& getSerializers()
				{
					static std::unordered_map<std::type_index, SerializeFunc> map;
					return map;
				}
		};

		template<typename T>
		T* JSONSerializer::deserialize(const nlohmann::json& input, T* obj)
		{
			deserialize(typeid(T), input, obj);
			return obj;
		}

		template<typename T>
		void JSONSerializer::registerSerializableVector()
		{
			registerDeserializeFunc(typeid(std::vector<T>), [](const nlohmann::json& j, void* p)
			{
				std::vector<T>& vec = *static_cast<std::vector<T>*>(p);
				vec.clear();
				vec.resize(j.size());
				for (size_t i = 0; i < j.size(); i++)
				{
					deserialize(typeid(T), j[i], &vec[i]);
				}
			});

			registerSerializeFunc(typeid(std::vector<T>), [](const void* p) -> nlohmann::json
			{
				const std::vector<T>& vec = *static_cast<const std::vector<T>*>(p);
				nlohmann::json arr = nlohmann::json::array();
				for (size_t i = 0; i < vec.size(); i++)
				{
					T elem = vec[i];
					arr.push_back(serialize(typeid(T), &elem));
				}
				return arr;
			});
		}

		#define REGISTER_SERIALIZABLE_JSON_VECTOR(Type) \
			static bool _regVec_##Type = []() { \
				GESA::Serializable::JSONSerializer::registerSerializableVector<Type>(); \
				return true; \
			}()

		#define REGISTER_SERIALIZABLE_JSON_TYPE(Type,callback) \
			static bool _regSerType_##Type = []() { \
				GESA::Serializable::JSONSerializer::registerSerializeFunc(typeid(Type),callback); \
				return true; \
			}()

		#define REGISTER_DESERIALIZABLE_JSON_TYPE(Type,callback) \
			static bool _regDesType_##Type = []() { \
				GESA::Serializable::JSONSerializer::registerDeserializeFunc(typeid(Type),callback); \
				return true; \
			}()
	}
}