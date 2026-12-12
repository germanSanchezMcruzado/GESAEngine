// Resource.h
#pragma once
#include "interfaces/IResource.h"

namespace GESA
{
    class Engine;

    namespace Resource
    {

        class Resource : public IResource
        {
            public:
                ~Resource() override = default;

                const std::string& getPath() const override;
                const std::string& getName() const override;
                const std::string& getExtension() const override;
                uint32_t getRefCount() const override;
                uint64_t getID() const override;

            protected:
                void addRef();
                uint32_t release();

                template<typename T>
                friend class ResourceRef;

                friend class GESA::Engine;

                std::string _path;
                std::string _name;
                std::string _extension;
                uint32_t _refCount = 0;
                uint64_t _id = UINT64_MAX;
        };
    }
}