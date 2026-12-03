#pragma once
#include<imgui.h>
#include<filesystem>

#ifdef _WIN32
    #define POPEN  _popen
    #define PCLOSE _pclose
#else
    #define POPEN  popen
    #define PCLOSE pclose
#endif

#include "Panels/GameControlPanel.h"
#include "EditorProject.h"
#include "interfaces/Log.h"

namespace GESA
{
	namespace Editor
	{
		GameControlPanel::GameControlPanel()
		{
			_stopButton = EditorIcons::getIcon(std::string("resources/icons/stop.png"));
			_playButton = EditorIcons::getIcon(std::string("resources/icons/play.png"));
			_buildButton = EditorIcons::getIcon(std::string("resources/icons/build.png"));

			_state = GameControlState::Paused;
			_buildThread = nullptr;

			_buildFinished = false;   
			_gameThread    = nullptr;   
		}

		void GameControlPanel::onInit()
		{

		}

		void GameControlPanel::onDraw()
		{
			ImGui::Begin("GameControlPanel");

			//Build toolbar
			buildToolBar();

			ImGui::End();
		}

		void GameControlPanel::onDestroy()
		{

		}

		void GameControlPanel::buildToolBar()
		{
			if (_buildFinished)
			{
				_buildFinished = false;

				if (_buildThread->joinable())
				{
					_buildThread->join();
				}

				delete _buildThread;
				_buildThread = nullptr;
			}

			ImDrawList* drawList = ImGui::GetWindowDrawList();
			drawList->ChannelsSplit(2);
			drawList->ChannelsSetCurrent(1);

			float totalWidth = (32 + ImGui::GetStyle().ItemSpacing.x) * 3;
			float availWidth = ImGui::GetContentRegionAvail().x;
			ImGui::SetCursorPosX((availWidth - totalWidth) * 0.5f);

			ImGui::BeginGroup();

			if(ImGui::ImageButton("##build", (ImTextureID)(intptr_t)_buildButton, ImVec2(32, 32)))
			{
				if (_state == GameControlState::Paused)
				{
					build();
				}
			}

			ImGui::SameLine();

			if(ImGui::ImageButton("##play", (ImTextureID)(intptr_t)_playButton, ImVec2(32, 32)))
			{
				//we must check if the user stopped the process manually
				if (!isGameProcessRunning())
				{
					_state = GameControlState::Paused;
				}

				if (_state == GameControlState::Paused)
				{
					play();
				}
			}

			ImGui::SameLine();

			if(ImGui::ImageButton("##stop", (ImTextureID)(intptr_t)_stopButton, ImVec2(32, 32)))
			{
				if (_state == GameControlState::Playing)
				{
					stop();
				}
			}

			ImGui::EndGroup();
			ImVec2 min = ImGui::GetItemRectMin();
			ImVec2 max = ImGui::GetItemRectMax();
			float windowLeft = ImGui::GetWindowPos().x;
			float windowRight = windowLeft + ImGui::GetWindowSize().x;
			drawList->ChannelsSetCurrent(0); 
			drawList->AddRectFilled(ImVec2(windowLeft, min.y - 4), ImVec2(windowRight, max.y + 4), IM_COL32(30, 30, 30, 255));
			drawList->ChannelsMerge();
		}

		void GameControlPanel::build()
		{
			if (_buildThread != nullptr)
			{
				return;
			}

			_state = GameControlState::Building;

			GESA_LOG("GameControlPanel::build - build started");

			_buildThread = new std::thread([this]() 
				{
					std::filesystem::path bDir = _project->getProjectPath() / "out";

					//bootstrap if does not exist
					std::filesystem::path vcpkgDir = _project->getEnginePath() / "vcpkg";

					#ifdef _WIN32
						std::filesystem::path vcpkgExe = vcpkgDir / "vcpkg.exe";
						std::string bootstrap = "call \"" + (vcpkgDir / "bootstrap-vcpkg.bat").string() + "\" -disableMetrics";
					#else
						std::filesystem::path vcpkgExe = vcpkgDir / "vcpkg";
						std::string bootstrap = "\"" + (vcpkgDir / "bootstrap-vcpkg.sh").string() + "\" -disableMetrics";
					#endif

					if (!std::filesystem::exists(vcpkgExe))
					{
						executeAndLogCommand(bootstrap.c_str());
					}

					std::string clean = "cmake -E rm -rf \"" + bDir.string() + "\"";
					executeAndLogCommand(clean.c_str());

					std::string cmd = "cmake -S \"" + _project->getProjectPath().string() + "\" -B \"" + bDir.string() + "\" -DCMAKE_TOOLCHAIN_FILE=\"" + (vcpkgDir / "scripts/buildsystems/vcpkg.cmake").string() + "\" && cmake --build \"" + bDir.string() + "\"";

					if (executeAndLogCommand(cmd.c_str()) != 0)
					{		
						_state = GameControlState::Paused;
						_buildFinished = true;
						GESA_ERROR("GameControlPanel::build - build failed");
					}
					else
					{					
						_state = GameControlState::Paused;
						_buildFinished = true;
						GESA_LOG("GameControlPanel::build - build succeded");
					}
				}
			);
		}

		void GameControlPanel::play()
		{
			std::filesystem::path executablePath = _project->getProjectPath() / "out/Debug" / (_project->getProjectName() + ".exe");
			//launchs the game
			#ifdef _WIN32
				STARTUPINFO si = { sizeof(si) };
				if (!CreateProcessA(executablePath.string().c_str(), NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &_gamePI))
				{
					GESA_ERROR("GameControlPanel::play - playing failed");
					return;
				}
			#else
				_gamePI = fork();
				if (_gamePI < 0) return;
				if (_gamePI == 0) {
					execl(executablePath.c_str(), executablePath.c_str(), nullptr);
					_exit(1);
				}
			#endif

			_state = GameControlState::Playing;
		}

		void GameControlPanel::stop()
		{
			#ifdef _WIN32
				TerminateProcess(_gamePI.hProcess, 0);
				WaitForSingleObject(_gamePI.hProcess, INFINITE);
				CloseHandle(_gamePI.hProcess);
				CloseHandle(_gamePI.hThread);
				_gamePI = {};
			#else
				::kill(_gamePI, SIGTERM);
				waitpid(_gamePI, nullptr, 0);
				_gamePI = 0;
			#endif

			_state = GameControlState::Paused;
		}

		//checks if the process is already launched or not
		bool GameControlPanel::isGameProcessRunning()
		{
			#ifdef _WIN32

				if (_gamePI.hProcess == NULL)
				{
					return false;
				}

				DWORD result = WaitForSingleObject(_gamePI.hProcess, 0);
				
				if (result == WAIT_TIMEOUT)
				{
					return true;
				}

				CloseHandle(_gamePI.hProcess);
				CloseHandle(_gamePI.hThread);
				_gamePI = {};

				return false;

			#else

				if (_gamePI <= 0)
				{
					return false;
				}

				int status;
				pid_t r = waitpid(_gamePI, &status, WNOHANG);
				if (r == 0)
					return true;

				_gamePI = 0;
				return false;

			#endif
		}


		int GameControlPanel::executeAndLogCommand(const std::string& command)
		{
			std::string full = command + " 2>&1";

			FILE* commandPipe = POPEN(full.c_str(), "r");

			if (!commandPipe)
			{
				GESA_ERROR("GameControlPanel::executeAndLogCommand - failed to open pipe for: {}", command);
                return -1;
			}

			char buffer[512];

			while (fgets(buffer, sizeof(buffer), commandPipe) != nullptr)
            {
				std::string line(buffer);
				if (!line.empty() && line.back() == '\n') line.pop_back();
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (!line.empty())
				{
					GESA_LOG("[build]" << line);
				}
			}

			return PCLOSE(commandPipe);
		}

	}
}