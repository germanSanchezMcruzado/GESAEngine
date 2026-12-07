#include <fstream>

#include "Panels/File/ComponentFileExtensionManager.h"
#include "Panels/File/FileExtensionManagersRegistry.h"
#include "interfaces/Log.h"
#include "File.h"

namespace GESA
{
	namespace Editor
	{
		bool ComponentFileExtensionManager::create(const std::filesystem::path& fileLocalPath)
		{
			std::filesystem::path mount = File::File::getMountedPath();
			const std::filesystem::path templateDir = "resources/templates/TemplateFiles/";
			const std::string name = fileLocalPath.stem().string();
			const std::filesystem::path dir = mount / fileLocalPath.parent_path();

			const std::filesystem::path headerPath = dir / (name + ".h");
			const std::filesystem::path sourcePath = dir / (name + ".cpp");

			if (std::filesystem::exists(headerPath) || std::filesystem::exists(sourcePath))
			{
				GESA_ERROR("Cannot create component, .h or .cpp already exists: " + name);
				return false;
			}

			if (!copyTemplateAndReplace(templateDir / "TemplateComponent.h", headerPath, "$ComponentName", name))
			{
				return false;
			}

			if (!copyTemplateAndReplace(templateDir / "TemplateComponent.cpp", sourcePath, "$ComponentName", name))
			{
				std::error_code ec;
				std::filesystem::remove(headerPath, ec);
				return false;
			}

			return true;
		}

		bool ComponentFileExtensionManager::rename(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath)
		{
			std::filesystem::path mount = File::File::getMountedPath();
			const std::string oldName = oldLocalPath.stem().string();
			const std::string newName = newLocalPath.stem().string();
			const std::filesystem::path dir = mount / oldLocalPath.parent_path();

			const std::filesystem::path oldHeader = dir / (oldName + ".h");
			const std::filesystem::path oldSource = dir / (oldName + ".cpp");
			const std::filesystem::path newHeader = dir / (newName + ".h");
			const std::filesystem::path newSource = dir / (newName + ".cpp");

			if (!std::filesystem::exists(oldHeader) || !std::filesystem::exists(oldSource))
			{
				GESA_ERROR("Cannot rename component, pair not found: " + oldName);
				return false;
			}

			if (std::filesystem::exists(newHeader) || std::filesystem::exists(newSource))
			{
				GESA_ERROR("Cannot rename component, destination already exists: " + newName);
				return false;
			}

			std::error_code ec;
			std::filesystem::rename(oldHeader, newHeader, ec);
			if (ec)
			{
				GESA_ERROR("Component rename failed on header: " + ec.message());
				return false;
			}

			std::filesystem::rename(oldSource, newSource, ec);
			if (ec)
			{
				std::error_code ec2;
				std::filesystem::rename(newHeader, oldHeader, ec2);
				GESA_ERROR("Component rename failed on source: " + ec.message());
				return false;
			}

			return true;
		}

		bool ComponentFileExtensionManager::move(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath)
		{
			std::filesystem::path mount = File::File::getMountedPath();
			const std::string name = oldLocalPath.stem().string();
			const std::filesystem::path oldDir = mount / oldLocalPath.parent_path();
			const std::filesystem::path newDir = mount / newLocalPath.parent_path();

			const std::filesystem::path oldHeader = oldDir / (name + ".h");
			const std::filesystem::path oldSource = oldDir / (name + ".cpp");
			const std::filesystem::path newHeader = newDir / (name + ".h");
			const std::filesystem::path newSource = newDir / (name + ".cpp");

			if (!std::filesystem::exists(oldHeader) || !std::filesystem::exists(oldSource))
			{
				GESA_ERROR("Cannot move component, pair not found: " + name);
				return false;
			}

			if (std::filesystem::exists(newHeader) || std::filesystem::exists(newSource))
			{
				GESA_ERROR("Cannot move component, destination already exists: " + name);
				return false;
			}

			std::error_code ec;
			std::filesystem::rename(oldHeader, newHeader, ec);
			if (ec)
			{
				GESA_ERROR("Component move failed on header: " + ec.message());
				return false;
			}

			std::filesystem::rename(oldSource, newSource, ec);
			if (ec)
			{
				std::error_code ec2;
				std::filesystem::rename(newHeader, oldHeader, ec2);
				GESA_ERROR("Component move failed on source: " + ec.message());
				return false;
			}

			return true;
		}

		bool ComponentFileExtensionManager::open(const std::filesystem::path& fileLocalPath)
		{
			std::filesystem::path fullPath = std::filesystem::path(File::File::getMountedPath()) / fileLocalPath;

			if (!std::filesystem::exists(fullPath))
			{
				GESA_ERROR("Cannot open component, file does not exist: " + fullPath.string());
				return false;
			}

			#ifdef _WIN32
				system(("start \"\" \"" + fullPath.string() + "\"").c_str());
			#elif __linux__
				system(("xdg-open \"" + fullPath.string() + "\"").c_str());
			#elif __APPLE__
				system(("open \"" + fullPath.string() + "\"").c_str());
			#endif

			return true;
		}

		bool ComponentFileExtensionManager::remove(const std::filesystem::path& fileLocalPath)
		{
			std::filesystem::path mount = File::File::getMountedPath();
			const std::string name = fileLocalPath.stem().string();
			const std::filesystem::path dir = mount / fileLocalPath.parent_path();

			const std::filesystem::path headerPath = dir / (name + ".h");
			const std::filesystem::path sourcePath = dir / (name + ".cpp");

			bool anyRemoved = false;
			std::error_code ec;

			if (std::filesystem::exists(headerPath))
			{
				if (std::filesystem::remove(headerPath, ec))
				{
					anyRemoved = true;
				}
				else
				{
					GESA_ERROR("Could not remove component header: " + ec.message());
				}
			}

			if (std::filesystem::exists(sourcePath))
			{
				if (std::filesystem::remove(sourcePath, ec))
				{
					anyRemoved = true;
				}
				else
				{
					GESA_ERROR("Could not remove component source: " + ec.message());
				}
			}

			if (!anyRemoved)
			{
				GESA_ERROR("Cannot remove component, no files found for: " + name);
				return false;
			}

			return true;
		}

		bool ComponentFileExtensionManager::copyTemplateAndReplace(const std::filesystem::path& templatePath, const std::filesystem::path& destPath, const std::string& placeholder, const std::string& replacement)
		{
			std::error_code ec;
			std::filesystem::copy_file(templatePath, destPath, ec);
			if (ec)
			{
				GESA_ERROR("Failed to copy template: " + ec.message());
				return false;
			}

			std::ifstream in(destPath);
			if (!in.is_open())
			{
				GESA_ERROR("Failed to open template copy for reading: " + destPath.string());
				return false;
			}

			std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
			in.close();

			size_t pos = 0;
			while ((pos = content.find(placeholder, pos)) != std::string::npos)
			{
				content.replace(pos, placeholder.length(), replacement);
				pos += replacement.length();
			}

			std::ofstream out(destPath);
			if (!out.is_open())
			{
				GESA_ERROR("Failed to open template copy for writing: " + destPath.string());
				return false;
			}

			out << content;
			return true;
		}

		REGISTER_FILE_EXTENSION_MANAGER(".comp", ComponentFileExtensionManager);
	}
}