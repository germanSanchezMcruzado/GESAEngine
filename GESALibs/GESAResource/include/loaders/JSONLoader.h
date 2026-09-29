#pragma once
#include "interfaces/IResource.h"
#include "JSON.h"

namespace GESA
{
    namespace Resource
    {
        class JSONLoader : public IResourceLoader
        {
            public:
                bool load(const std::vector<uint8_t>& data, void* memory) override;
        };

        REGISTER_LOADER(JSON, ".json", JSONLoader)
    }
}