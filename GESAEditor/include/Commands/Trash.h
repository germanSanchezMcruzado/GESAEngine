#pragma once
#include <string>
#include <cstdint>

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
				static void setRoot(const std::string& projectRoot);
				static const std::string& getRoot();

				// Moves the given path (file or dir, with its full contents) into the trash.
				// Returns the resulting trash path on success, empty string on failure.
				static std::string moveToTrash(const std::string& originalPath);

				// Moves a trash entry back to the given original path.
				// Returns true on success.
				static bool restoreFromTrash(const std::string& trashPath, const std::string& originalPath);

			private:
				static std::string _trashRoot;
				static uint64_t    _counter;
		};
	}
}