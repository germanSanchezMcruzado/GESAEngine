#pragma once
#include<thread>
#include<atomic>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <unistd.h>
    #include <signal.h>
    #include <sys/wait.h>
#endif

#include "Panels/IEditorPanel.h"
#include "interfaces/Serializable.h"
#include "EditorIcons.h"

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Class that controls the logic of the simulation playing (in other thread), stopping, building and compiling
		/// </summary>
		class GameControlPanel : public IEditorPanel
		{
			public:
				GameControlPanel(const std::string& cmakeFile, const std::string& enginePath, const std::string& name);
				~GameControlPanel() override = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

			private: 

				enum class GameControlState
				{
					Building,Playing,Paused
				};

				void buildToolBar();

				void build();
				void play();
				void stop();

				std::string _cmakeFile;
				std::string _enginePath;
				std::string _projectName;

				unsigned int _stopButton;
				unsigned int _playButton;
				unsigned int _buildButton;

				std::thread* _buildThread;
				std::thread* _gameThread;

				std::atomic<GameControlState> _state;
				std::atomic<bool> _buildFinished;

				//game process managing
				#ifdef _WIN32
					PROCESS_INFORMATION _gamePI = {};
				#else
					pid_t _gamePI = 0;
				#endif

		};
	}
}