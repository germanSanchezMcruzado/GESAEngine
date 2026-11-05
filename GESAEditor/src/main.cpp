#include "Editor/EditorApp.h"
#include "Editor/EditorState.h"

int main()
{
	GESA::Editor::EditorApp* editor = new GESA::Editor::EditorApp();

	if (GESA::Editor::EditorState::getError())
	{
		delete editor;
		return -1;
	}

	editor->onInit();

	while (GESA::Editor::EditorState::getRunning())
	{
		editor->onDraw();
	}

	editor->onDestroy();
	delete editor;

	return 0;
}