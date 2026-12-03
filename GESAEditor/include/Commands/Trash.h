#pragma once
#include <string>
#include <cstdint>
#include <filesystem>

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Estatic helper that manages the editor's trash folder for undo-able file deletions.
		/// Must be configured with setRoot(projectRoot) once the project is open, before any
		/// FileRemoveCommand runs. All removals go through here so that undo can restore
		/// originals without keeping file contents in RAM.
		/// </summary>
		class Trash
		{
			public:
				static void setRoot(const std::filesystem::path& projectRoot);
				static const std::filesystem::path& getRoot();

				// Moves the given path (file or dir, with its full contents) into the trash.
				// Returns the resulting trash path on success, empty path on failure.
				static std::filesystem::path moveToTrash(const std::filesystem::path& originalPath);

				// Moves a trash entry back to the given original path.
				// Returns true on success.
				static bool restoreFromTrash(const std::filesystem::path& trashPath, const std::filesystem::path& originalPath);

			private:
				static std::filesystem::path _trashRoot;
				static uint64_t _counter;
		};
	}
}