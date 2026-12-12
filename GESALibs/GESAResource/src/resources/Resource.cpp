// Resource.cpp
#include "Resource.h"

namespace GESA
{
    namespace Resource
    {
        const std::string& Resource::getPath() const { return _path; }
        const std::string& Resource::getName() const { return _name; }
        const std::string& Resource::getExtension() const { return _extension; }
        uint32_t Resource::getRefCount() const { return _refCount; }
        uint64_t Resource::getID() const { return _id; }

        void Resource::addRef() { ++_refCount; }
        uint32_t Resource::release() { return --_refCount; }
    }
}