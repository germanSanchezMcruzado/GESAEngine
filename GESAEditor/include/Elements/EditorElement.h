#pragma once
#include "IEditorSystem.h"

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Base class for all UI elements inside a panel.
		/// Elements are the leaf nodes that contain the actual ImGui widgets.
		/// They cannot contain panels, only other elements.
		/// </summary>
		class EditorElement : public IEditorSystem
		{
			public:
				EditorElement(const std::string& name);
				virtual ~EditorElement() = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

				void addChild(IEditorSystem* child) override;
				void removeChild(IEditorSystem* child) override;
		};
	}
}
