#include "JSON.h"

namespace GESA
{
	namespace Resource
	{	 
		JSON::JSON()
		{
		
		}

		JSON::~JSON()
		{
			//JSON frees himself
		}

		JSON::JSON(nlohmann::json d)
		{
			data = d;
		}
	}
}