#include "Panels/IEditorPanel.h"
#include "interfaces/Serializable.h"
#include "EditorIcons.h"
#include "PanelsRegistry.h"

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Simple logging class to receive the logging of the engine and other processes.
		/// </summary>
		class LogPanel : public IEditorPanel
		{
			public:

				LogPanel();
				~LogPanel() override = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

			private:
				void drawLoggingTable();

		};

		REGISTER_EDITOR_PANEL(LogPanel)
	}
}