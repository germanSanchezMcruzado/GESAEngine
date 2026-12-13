#include <cstdint>

#include "ResourceRegistry.h"
#include "interfaces/Log.h"

namespace GESA
{
	namespace Resource
	{
		void ResourceRegistry::registerResource(uint64_t id, const std::string& path)
		{
			std::unordered_map<uint64_t, std::string>::iterator it = _resourceIdToPathMap.find(id);
			if (it != _resourceIdToPathMap.end())
			{
				GESA_WARNING("ResourceRegistry::registerResource - Id already registered: " << id << " (path: '" << it->second << "'). Ignoring duplicate.");
				return;
			}

			std::unordered_map<std::string, uint64_t>::iterator pathIt = _resourcePathToIdMap.find(path);
			if (pathIt != _resourcePathToIdMap.end())
			{
				GESA_WARNING("ResourceRegistry::registerResource - Path already registered to id " << pathIt->second << ": '" << path << "'. Ignoring.");
				return;
			}

			_resourceIdToPathMap[id] = path;
			_resourcePathToIdMap[path] = id;

			GESA_VERBOSE("ResourceRegistry::registerResource - Registered id " << id << " at path '" << path << "'");
		}

		void ResourceRegistry::unregisterResource(uint64_t id)
		{
			std::unordered_map<uint64_t, std::string>::iterator it = _resourceIdToPathMap.find(id);
			if (it == _resourceIdToPathMap.end())
			{
				GESA_WARNING("ResourceRegistry::unregisterResource - Id not registered: " << id);
				return;
			}

			_resourcePathToIdMap.erase(it->second);
			_resourceIdToPathMap.erase(it);

			GESA_VERBOSE("ResourceRegistry::unregisterResource - Unregistered id " << id);
		}

		void ResourceRegistry::renameResource(uint64_t id, const std::string& newName)
		{
			std::unordered_map<uint64_t, std::string>::iterator it = _resourceIdToPathMap.find(id);
			if (it == _resourceIdToPathMap.end())
			{
				GESA_WARNING("ResourceRegistry::renameResource - Id not registered: " << id);
				return;
			}

			std::string oldPath = it->second;

			// Keep directory and extension, swap only the filename stem
			size_t slash = oldPath.find_last_of('/');
			size_t dot = oldPath.find_last_of('.');

			std::string dir = (slash == std::string::npos) ? "" : oldPath.substr(0, slash + 1);
			std::string ext = (dot == std::string::npos || (slash != std::string::npos && dot < slash)) ? "" : oldPath.substr(dot);

			std::string newPath = dir + newName + ext;

			if (newPath == oldPath)
			{
				GESA_VERBOSE("ResourceRegistry::renameResource - Name unchanged for id " << id << ", skipping");
				return;
			}

			std::unordered_map<std::string, uint64_t>::iterator destIt = _resourcePathToIdMap.find(newPath);
			if (destIt != _resourcePathToIdMap.end() && destIt->second != id)
			{
				GESA_WARNING("ResourceRegistry::renameResource - Destination path already registered to id " << destIt->second << ": '" << newPath << "'. Aborting.");
				return;
			}

			_resourcePathToIdMap.erase(oldPath);
			_resourceIdToPathMap[id] = newPath;
			_resourcePathToIdMap[newPath] = id;

			GESA_VERBOSE("ResourceRegistry::renameResource - Renamed id " << id << " from '" << oldPath << "' to '" << newPath << "'");
		}

		void ResourceRegistry::moveResource(uint64_t id, const std::string& newPath)
		{
			std::unordered_map<uint64_t, std::string>::iterator it = _resourceIdToPathMap.find(id);
			if (it == _resourceIdToPathMap.end())
			{
				GESA_WARNING("ResourceRegistry::moveResource - Id not registered: " << id);
				return;
			}

			std::string oldPath = it->second;

			if (newPath == oldPath)
			{
				GESA_VERBOSE("ResourceRegistry::moveResource - Path unchanged for id " << id << ", skipping");
				return;
			}

			std::unordered_map<std::string, uint64_t>::iterator destIt = _resourcePathToIdMap.find(newPath);
			if (destIt != _resourcePathToIdMap.end() && destIt->second != id)
			{
				GESA_WARNING("ResourceRegistry::moveResource - Destination path already registered to id " << destIt->second << ": '" << newPath << "'. Aborting.");
				return;
			}

			_resourcePathToIdMap.erase(oldPath);
			_resourceIdToPathMap[id] = newPath;
			_resourcePathToIdMap[newPath] = id;

			GESA_VERBOSE("ResourceRegistry::moveResource - Moved id " << id << " from '" << oldPath << "' to '" << newPath << "'");
		}

		const std::string ResourceRegistry::getResourcePath(uint64_t id)
		{
			std::unordered_map<uint64_t, std::string>::iterator it = _resourceIdToPathMap.find(id);
			if (it == _resourceIdToPathMap.end())
			{
				GESA_VERBOSE("ResourceRegistry::getResourcePath - Id not registered: " << id);
				return "";
			}

			return it->second;
		}

		uint64_t ResourceRegistry::getResourceId(const std::string& path)
		{
			std::unordered_map<std::string, uint64_t>::iterator it = _resourcePathToIdMap.find(path);
			if (it == _resourcePathToIdMap.end())
			{
				GESA_VERBOSE("ResourceRegistry::getResourceId - Path not registered: '" << path << "'");
				return UINT64_MAX;
			}

			return it->second;
		}

		bool ResourceRegistry::containsId(uint64_t id)
		{
			return _resourceIdToPathMap.find(id) != _resourceIdToPathMap.end();
		}
	}
}