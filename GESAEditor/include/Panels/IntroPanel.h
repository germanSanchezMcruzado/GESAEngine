#pragma once
#include "Panels/EditorPanel.h"

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Initial panel shown when no project is loaded.
		/// Provides options to create or open a project.
		/// This panel CANNOT be included,registered OR modified as is the one that will show when the Editor is running without state.
		/// </summary>
		class IntroPanel : public EditorPanel
		{
			public:
				IntroPanel();
				~IntroPanel() = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;
		};
	}
}
