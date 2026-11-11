#include "Editor/EditorApp.h"
#include "Editor/EditorState.h"

int main()
{
	GESA::Editor::EditorApp* editor = new GESA::Editor::EditorApp();
	editor->onInit();

	if (GESA::Editor::EditorState::getError())
	{
		editor->onDestroy();
		delete editor;
		return -1;
	}

	while (GESA::Editor::EditorState::getRunning())
	{
		editor->onDraw();
	}

	editor->onDestroy();
	delete editor;
	return 0;
}
