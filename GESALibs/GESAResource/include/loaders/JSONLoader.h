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
                bool save(void* memory, std::vector<uint8_t>& outData) override;
                bool rename(void* memory, const std::string& newName) override;
                bool move(void* memory, const std::string& newPath) override;
                bool remove(void* memory) override;
                bool create(void* memory) override;
        };

        REGISTER_LOADER(JSON, ".json", JSONLoader)
    }
}