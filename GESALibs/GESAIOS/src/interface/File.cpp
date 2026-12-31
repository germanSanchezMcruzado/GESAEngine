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

		bool File::rename(const std::string& oldPath, const std::string& newPath)
		{
			if (s_instance == nullptr) return false;

			return s_instance->rename(oldPath,newPath);
		}

		bool File::move(const std::string& oldPath, const std::string& newPath)
		{
			if (s_instance == nullptr) return false;

			return s_instance->move(oldPath,newPath);
		}

		bool File::exists(const std::string& path)
		{
			if (!s_instance) return false;

			return s_instance->exists(path);
		}

		bool File::remove(const std::string& path)
		{
			if (!s_instance) return false;

			return s_instance->remove(path);
		}

		bool File::isLocalPath(const std::string& path)
		{
			if (!s_instance) return false;

			return s_instance->isLocalPath(path);
		}

		std::string File::getMountedPath()
		{
			if (!s_instance) return "";

			return s_instance->getMountedPath();
		}

		bool File::isDir(const std::string& path)
		{
			if (!s_instance) return false;

			return s_instance->isDir(path);
		}

		std::vector<std::string> File::getDirectoryFiles(const std::string& dir, bool recursive)
		{
			if (!s_instance) return std::vector<std::string>();

			return s_instance->getDirectoryFiles(dir, recursive);
		}

		void File::iterateDir(const std::string& dir, std::function<void(const std::string&)> callback, bool recursive)
		{
			if (!s_instance) return;

			s_instance->iterateDir(dir, callback, recursive);
		}

		std::string File::getFileExtension(const std::string& file)
		{
			if (!s_instance) return "";

			return s_instance->getFileExtension(file);
		}

	}
}