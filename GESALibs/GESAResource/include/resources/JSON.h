#pragma once
#include <nlohmann/json.hpp>
#include "Resource.h"
#include "containers/Pool.h"
#include "Resources.h"

namespace GESA
{
	namespace Resource
	{

		class JSON : public Resource
		{
			public:
				
				JSON();
				JSON(nlohmann::json data);
				~JSON();
			
				nlohmann::json data;

		};

		REGISTER_RESOURCE_POOL(JSON, 16)

	}
}