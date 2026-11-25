#include "EditorApp.h"

int main()
{
	GESA::Editor::EditorApp app;

	if (!app.init())
	{
		return -1;
	}

	app.run();
	app.shutdown();

	return 0;
}
