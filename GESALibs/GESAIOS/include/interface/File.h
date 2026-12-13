#pragma once
#include "interfaces/IFile.h"

namespace GESA
{
	class Engine;

	namespace File
	{
		/// <summary>
		/// API class to handle the project file managing, note that ALL paths are treated as local from the project.
		/// </summary>
		class File
		{
			public:

				static FileHandle open(const std::string& path, FileMode mode = FileMode::READ, bool forceCreate = false);
				static void close(FileHandle handle);

				static FileReadResult read(FileHandle handle);
                static FileWriteResult write(FileHandle handle, const std::vector<uint8_t>& data);
				static bool rename(const std::string& oldPath, const std::string& newPath);
				static bool move(const std::string& oldPath, const std::string& newPath);
                static bool exists(const std::string& path);
				static bool remove(const std::string& path);
				static bool isLocalPath(const std::string& path);
				static std::string File::getMountedPath();
				static bool isDir(const std::string& path);
				static std::vector<std::string> getDirectoryFiles(const std::string& dir, bool recursive = true);
				static void iterateDir(const std::string& dir, std::function<void(const std::string&)> callback, bool recursive = true);
				static std::string getFileExtension(const std::string& file);

			private:

				static void setInstance(IFileSystem* manager);

				friend class GESA::Engine;
		};
	}
}