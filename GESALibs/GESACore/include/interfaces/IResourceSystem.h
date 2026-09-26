// IResource.h
#pragma once
#include <string>
#include <typeindex>
#include <vector>

#include "ISystem.h"

namespace GESA
{
    namespace Containers
    {
        class IPool;
    }

    namespace Resource
    {
        class IResource
        {
            public:
                virtual ~IResource() = default;
                virtual const std::string& getPath() const = 0;
                virtual const std::string& getName() const = 0;
                virtual const std::string& getExtension() const = 0;
                virtual uint32_t getRefCount() const = 0;
        };

        class IResourceLoader
        {
            public:
                virtual ~IResourceLoader() = default;
                virtual bool load(const std::vector<uint8_t>& data, void * memory) = 0;
        };

        class IResourceSystem : public ISystem
        {
            public:
                virtual IResource* loadResource(const std::type_index& typeIndex, const std::string& path) = 0;
                virtual IResource* getResource(const std::type_index& typeIndex, const std::string& path) = 0;          
                virtual void removeResource(const std::type_index& typeIndex, const std::string& path) = 0;

                virtual void addResourceLoader(const std::type_index& typeIndex, const std::string& extension, IResourceLoader* loader) = 0;
                virtual void removeResourceLoader(const std::type_index& typeIndex, const std::string& extension) = 0;

                virtual void addResourcePool(const std::type_index& typeIndex, Containers::IPool* pool) = 0;
                virtual void removeResourcePool(const std::type_index& typeIndex) = 0;

                virtual void setResourcesAlias(const std::string& path) = 0;
        };
    }
}