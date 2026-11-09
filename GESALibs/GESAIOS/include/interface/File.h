#pragma once
#include "interfaces/IFile.h"

namespace GESA
{
	class Engine;
	namespace Editor { class EditorRuntime; }

	namespace File
	{
		class File
		{
			public:

				static void mount(const std::string& alias, const std::string& realPath);
				static void unmount(const std::string& alias);

				static FileHandle open(const std::string& path, FileMode mode = FileMode::READ, bool forceCreate = false);
				static void close(FileHandle handle);

				static FileReadResult read(FileHandle handle);
                static FileWriteResult write(FileHandle handle, const std::vector<uint8_t>& data);
                static bool exists(const std::string& path);

			private:

				static void setInstance(IFileSystem* manager);

				friend class GESA::Engine;
				friend class GESA::Editor::EditorRuntime;
		};
	}
}