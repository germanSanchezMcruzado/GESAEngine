#pragma once
#include "Elements/EditorElement.h"
namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Class derived from EditorElement that receives a path and a textureid (gl) and holds the logic of renaiming, deleting,clicking and double clicking files
		/// All these events are handled through EventBus::Events
		/// Holds the logic of renaming, deleting, dragging....
		/// </summary>
		class FileExplorerButton : public EditorElement
		{
			public:
				FileExplorerButton(const std::string& filePath, unsigned int textureId);
				virtual ~FileExplorerButton() = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

			private :
				std::string _path;
				unsigned int _textureId;
				std::string _name;

				bool _renaming = false;
				char _renameBuffer[256] = "";
		};
	}
}