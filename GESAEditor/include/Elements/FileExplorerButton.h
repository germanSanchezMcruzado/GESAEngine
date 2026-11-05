#pragma once
#include "Elements/EditorElement.h"
namespace GESA
{
	namespace Editor
	{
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