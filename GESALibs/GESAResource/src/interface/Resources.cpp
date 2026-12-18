// Resources.cpp
#include "Resources.h"

namespace GESA
{
    namespace Resource
    {
        IResourceSystem* Resources::_resourceSystem = nullptr;

        //binds the proxy to a concrete system, only the engine does this
        void Resources::setInstance(IResourceSystem* system)
        {
            _resourceSystem = system;
        }

		//evicts a resource from ram without touching disk, called when refcount hits 0
		void Resources::unload(const std::type_index& typeIndex, uint64_t id)
		{
			if (_resourceSystem == nullptr) return;

			_resourceSystem->unloadResource(typeIndex, id);
		}

    }
}