#include "File.h"

namespace GESA
{
	namespace File
	{
		static IFileSystem* s_instance = nullptr;

		void File::setInstance(IFileSystem* m)
		{
			s_instance = m;
		}


		void File::mount(const std::string& alias, const std::string& realPath)
		{
			if (!s_instance) return;

			s_instance->mount(alias, realPath);
		}

		void File::unmount(const std::string& alias)
		{
			if (!s_instance) return;

			s_instance->unmount(alias);
		}

		FileHandle File::open(const std::string& path, FileMode mode, bool forceCreate)
		{
			if (!s_instance) return { 0 };

			return s_instance->open(path, mode, forceCreate);
		}

		void File::close(FileHandle handle)
		{
			if (!s_instance) return;

			s_instance->close(handle);
		}

		FileReadResult File::read(FileHandle handle)
		{
			FileReadResult error;
			error.errorMessage = "FILE MANAGER NOT FOUND!";
			error.status = FileStatus::FAILED;
			if (!s_instance) return error;

			return s_instance->read(handle);
		}

		FileWriteResult File::write(FileHandle handle, const std::vector<uint8_t>& data)
		{
			FileWriteResult error;
			error.errorMessage = "FILE MANAGER NOT FOUND!";
			error.status = FileStatus::FAILED;
			if (!s_instance) return error;

			return s_instance->write(handle,data);
		}

		bool File::exists(const std::string& path)
		{
			if (!s_instance) return false;

			return s_instance->exists(path);
		}

	}
}