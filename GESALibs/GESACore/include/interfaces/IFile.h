#pragma once
#include <string>
#include <vector>
#include "ISystem.h"

namespace GESA
{
	class Engine;

	namespace File
	{
		class File;

		enum class FileStatus
		{
			NOT_STARTED, PERFORMING, SUCCESS, NOT_FOUND, FAILED
		};

		enum class FileMode
		{
			READ,
			WRITE,
			READ_WRITE,
			APPEND
		};

		struct FileReadResult
		{
			FileStatus status;
			std::vector<uint8_t> data;
			std::string errorMessage;

			bool isReady() const { return status == FileStatus::SUCCESS || status == FileStatus::NOT_FOUND || status == FileStatus::FAILED; }
			bool succeeded() const { return status == FileStatus::SUCCESS; }
		};

		struct FileWriteResult
		{
			FileStatus status;
			size_t bytesWritten;
			std::string errorMessage;

			bool isReady() const { return status == FileStatus::SUCCESS || status == FileStatus::NOT_FOUND || status == FileStatus::FAILED; }
			bool succeeded() const { return status == FileStatus::SUCCESS; }
		};

		struct FileHandle
		{
			uint64_t id;
		};

		class IFileSystem : public ISystem
		{
			friend class GESA::Engine;
			friend class File;

			public:
				virtual FileHandle open(const std::string& path, FileMode mode = FileMode::READ, bool forceCreate = false) = 0;
				virtual void close(FileHandle handle) = 0;

				virtual FileReadResult read(FileHandle handle) = 0;
				virtual FileWriteResult write(FileHandle handle, const std::vector<uint8_t>& data) = 0;
				virtual bool exists(const std::string& path) const = 0;

			protected:
				virtual void mount(const std::string& alias, const std::string& realPath) = 0;
				virtual void unmount(const std::string& alias) = 0;
		};
	}
}
