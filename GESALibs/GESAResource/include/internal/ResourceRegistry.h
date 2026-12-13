#pragma once
#include <unordered_map>

#include "interfaces/IResource.h"

namespace GESA
{
	namespace Resource
	{
		/// <summary>
		/// Internal resource registry class, serves as the database of resources.
		/// Is the main memory of resources of the whole application
		/// Is also the main owner of resource info queries
		/// </summary>
		class ResourceRegistry
		{
			public:
				void registerResource(uint64_t id, const std::string& path);
				void unregisterResource(uint64_t id);
				void renameResource(uint64_t id, const std::string& newName);
				void moveResource(uint64_t id, const std::string& newPath);
				const std::string getResourcePath(uint64_t id);
				uint64_t getResourceId(const std::string& path);

				bool containsId(uint64_t);

			private:
				std::unordered_map<uint64_t, std::string> _resourceIdToPathMap;
				std::unordered_map<std::string, uint64_t> _resourcePathToIdMap;
		};
	}
}