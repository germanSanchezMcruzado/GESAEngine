#pragma once
#include "IEditorSystem.h"

namespace GESA
{
	namespace Editor
	{
		class EditorElement;

		/// <summary>
		/// A panel represents an ImGui window (Begin/End).
		/// Panels can contain EditorElements as children.
		/// Each panel has its own draw region in the dockspace.
		/// </summary>
		class EditorPanel : public IEditorSystem
		{
			public:
				EditorPanel(const std::string& name);
				virtual ~EditorPanel() = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

				void addChild(IEditorSystem* child) override;
				void removeChild(IEditorSystem* child) override;
		};
	}
}
