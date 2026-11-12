#include <interfaces/Log.h>
#include <stb_image.h>
#include<filesystem>
#include <fstream>

#include <GLFW/glfw3.h>

#ifndef GL_CLAMP_TO_EDGE
	#define GL_CLAMP_TO_EDGE 0x812F
#endif

#include "EditorIcons.h"

namespace GESA
{
	namespace Editor
	{
		std::unordered_map<std::string, unsigned int> EditorIcons::_iconsMap;
		bool EditorIcons::load(const std::string& iconsDir)
		{
		    //foreach icon in the file add them
			std::filesystem::path iconsPath = std::filesystem::path(iconsDir).lexically_normal();
			if (!std::filesystem::is_directory(iconsPath))
			{
				GESA_ERROR("Icons paths not found");
				return false;
			}

			for (std::filesystem::directory_entry entry : std::filesystem::recursive_directory_iterator(iconsPath))
			{
				if(std::filesystem::is_directory(entry.path())) continue;

				//check extension
				std::string extension = entry.path().extension().string();
				if (extension == ".png" || extension == ".bmp" || extension == ".jpg" || extension == "jpeg")
				{
					_iconsMap[entry.path().relative_path().string()] = loadTexture(entry.path().string());
					GESA_LOG("Loaded " << entry.path().relative_path().string() << " icon with path " << entry.path().string());
				}
			}

			return true;
		}

		void EditorIcons::unload()
		{
			for (std::pair<std::string, unsigned int> pair : _iconsMap)
			{
				glDeleteTextures(1, &pair.second);
			}

			_iconsMap.clear();
		}

		unsigned int EditorIcons::getIcon(std::string& path)
		{
			std::unordered_map<std::string, unsigned int>::iterator it = _iconsMap.find(std::filesystem::path(path).lexically_normal().string());
			if (it == _iconsMap.end()) return UINT64_MAX;
			return it->second;
		}

		unsigned int EditorIcons::loadTexture(const std::string& filePath)
		{
			int width = 0;
			int height = 0;
			int channels = 0;
			unsigned char* data = stbi_load(filePath.c_str(), &width, &height, &channels, 4);

			if (!data)
			{
				GESA_WARNING("Failed to load icon: " + filePath);
				return 0;
			}

			unsigned int texture = 0;
			glGenTextures(1, &texture);
			glBindTexture(GL_TEXTURE_2D, texture);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

			stbi_image_free(data);

			return texture;
		}
	}
}
