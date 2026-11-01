#pragma once
#include <typeindex>
#include <nlohmann/json.hpp>

namespace GESA
{
	namespace Serializable
	{
		class Serial
		{
			public:

				template<typename T>
				static T* deserialize(const nlohmann::json& input, T* obj);

				static void deserialize(const std::type_index& type, const nlohmann::json& input, void* obj);

				static nlohmann::json serialize(const std::type_index& type, const void* obj);
		};

		template<typename T>
		T* Serial::deserialize(const nlohmann::json& input, T* obj)
		{
			deserialize(typeid(T), input, obj);
			return obj;
		}
	}
}