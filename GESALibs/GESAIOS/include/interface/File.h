#pragma once
#include "interfaces/IFile.h"

namespace GESA
{
	class Engine;

	namespace File
	{
		class File
		{
			public:

				static FileHandle open(const std::string& path, FileMode mode = FileMode::READ, bool forceCreate = false);
				static void close(FileHandle handle);

				static FileReadResult read(FileHandle handle);
                static FileWriteResult write(FileHandle handle, const std::vector<uint8_t>& data);
				static bool rename(const std::string& oldPath, const std::string& newPath);
                static bool exists(const std::string& path);

			private:

				static void setInstance(IFileSystem* manager);

				friend class GESA::Engine;
		};
	}
}