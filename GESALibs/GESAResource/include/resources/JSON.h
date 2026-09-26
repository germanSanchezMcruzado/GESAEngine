#pragma once
#include "Resource.h"
#include "RegisterList.h"
#include "containers/Pool.h"
#include "Resources.h"

#include <nlohmann/json.hpp>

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
		
		REGISTER_RESOURCE_POOL(JSON,16)

	}
}