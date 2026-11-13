#include "EditorApp.h"
#include "Panels/StartPanel.h"

int main()
{
	GESA::Editor::EditorApp app;
	GESA::Editor::StartPanel* startPanel = new GESA::Editor::StartPanel();

	app.addPanel(startPanel);

	if (!app.init())
	{
		return -1;
	}

	app.run();
	app.shutdown();

	return 0;
}
