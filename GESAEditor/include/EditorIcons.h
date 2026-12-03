#pragma once

#include <string>
#include<unordered_map>

namespace GESA
{
	namespace Editor
	{
		class EditorIcons
		{
			public:
				static bool load(const std::string& iconsPath);
				static void unload();

				//Getter function, use it using the relative path from the actual executable, the resources folder will be coppied there, so "resources/..."
				static unsigned int getIcon(std::string& path);

			private:
				unsigned static int loadTexture(const std::string& filePath);

				static std::unordered_map<std::string, unsigned int> _iconsMap;
		};
	}
}
