// Resources.cpp
#include "Resources.h"

namespace GESA
{
    namespace Resource
    {
        IResourceSystem* Resources::_resourceSystem = nullptr;

        void Resources::setInstance(IResourceSystem* system)
        {
            _resourceSystem = system;
        }

		void Resources::remove(const std::type_index& typeIndex,const std::string& path)
		{
			if (_resourceSystem == nullptr) return;

			_resourceSystem->removeResource(typeIndex, path);
		}

    }
}