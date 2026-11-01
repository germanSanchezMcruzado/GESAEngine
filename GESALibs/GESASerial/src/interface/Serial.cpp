#include "Serial.h"
#include "JSONSerializer.h"

namespace GESA
{
	namespace Serializable
	{
		void Serial::deserialize(const std::type_index& type, const nlohmann::json& input, void* obj)
		{
			JSONSerializer::deserialize(type, input, obj);
		}

		nlohmann::json Serial::serialize(const std::type_index& type, const void* obj)
		{
			return JSONSerializer::serialize(type, obj);
		}
	}
}