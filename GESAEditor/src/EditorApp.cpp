#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "EditorApp.h"
#include "Panels/IEditorPanel.h"
#include "Panels/GameObjectInspectorPanel.h"
#include "Panels/SceneHierarchyPanel.h"
#include "Panels/GameControlPanel.h"
#include "Panels/SettingsPanel.h"
#include "Panels/LogPanel.h"
#include "EditorProject.h"
#include "EditorEvents.h"
#include "interfaces/EventBus.h"
#include "interfaces/Log.h"
#include "Panels/File/FileExplorerPanel.h"
#include "Panels/ToolBarPanel.h"
#include "Panels/StartPanel.h"
#include "Commands/Trash.h"
#include "GESA.h"

namespace GESA
{
	namespace Editor
	{

		EditorApp::EditorApp()
		{
			_window = nullptr;
			_project = nullptr;
			_subProjectCreated = 0;
			_subProjectOpened = 0;
			_subProjectExit = 0;
			_started = false;
			_dockingLayoutReady = false;
			_startPanel = new StartPanel();
		}

		bool EditorApp::init()
		{
			if (!initGLFW())
			{
				return false;
			}

			if (!initImGui())
			{
				return false;
			}

			_project = new EditorProject();

			_subProjectCreated = GESA::Event::EventBus::subscribe<GESA::Editor::Event::ProjectCreatedEvent>(
				std::function<void(const GESA::Editor::Event::ProjectCreatedEvent&)>([this](const GESA::Editor::Event::ProjectCreatedEvent& e) {
					if (!_project->create(e.folderPath, e.projectName)) return;
					initEditor();
				}));

			_subProjectOpened = GESA::Event::EventBus::subscribe<GESA::Editor::Event::ProjectOpenedEvent>(
				std::function<void(const GESA::Editor::Event::ProjectOpenedEvent&)>([this](const GESA::Editor::Event::ProjectOpenedEvent& e) {
					if (!_project->open(e.gesaFilePath)) return;
					initEditor();
				}));

			_subProjectExit = GESA::Event::EventBus::subscribe<GESA::Editor::Event::ProjectExitEvent>(
				std::function<void(const GESA::Editor::Event::ProjectExitEvent&)>([this](const GESA::Editor::Event::ProjectExitEvent&) {
					glfwSetWindowShouldClose(_window, GLFW_TRUE);
				}));

			if (_startPanel)
			{
				_startPanel->onInit();
			}

			return true;
		}

		void EditorApp::run()
		{
			while (!glfwWindowShouldClose(_window))
			{
				glfwPollEvents();

				ImGui_ImplOpenGL3_NewFrame();
				ImGui_ImplGlfw_NewFrame();
				ImGui::NewFrame();

				// Full-window dockspace (only after project is opened)
				if (_started)
				{
					if (!GESA::run())
					{
						glfwSetWindowShouldClose(_window, GLFW_TRUE);
						return;
					}
				
					ImGuiViewport* viewport = ImGui::GetMainViewport();
					ImVec2 dockPos = viewport->WorkPos;
					dockPos.y += 60;
					ImVec2 dockSize = viewport->WorkSize;
					dockSize.y -= 60;
					ImGui::SetNextWindowPos(dockPos);
					ImGui::SetNextWindowSize(dockSize);
					ImGui::SetNextWindowViewport(viewport->ID);

					ImGuiWindowFlags dockspaceFlags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoBackground;

					ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
					ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
					ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

					ImGui::Begin("##EditorDockSpace", nullptr, dockspaceFlags);
					ImGui::PopStyleVar(3);

					ImGuiID dockspaceId = ImGui::GetID("EditorDockSpace");
					ImGui::DockSpace(dockspaceId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);

					if (!_dockingLayoutReady)
					{
						setupDockingLayout(dockspaceId);
						_dockingLayoutReady = true;
					}

					ImGui::End();
				}

				if (_startPanel)
				{
					if (_startPanel->getActive())
					{
						_startPanel->onDraw();
					}
				}

				for (IEditorPanel* panel : _panels)
				{
					if (panel->getActive())
					{
						panel->onDraw();
					}
				}

				ImGui::Render();

				int displayW = 0;
				int displayH = 0;
				glfwGetFramebufferSize(_window, &displayW, &displayH);
				glViewport(0, 0, displayW, displayH);
				glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
				glClear(GL_COLOR_BUFFER_BIT);

				ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

				glfwSwapBuffers(_window);
			}
		}

		void EditorApp::shutdown()
		{
			GESA::Event::EventBus::unsubscribe<GESA::Editor::Event::ProjectCreatedEvent>(_subProjectCreated);
			GESA::Event::EventBus::unsubscribe<GESA::Editor::Event::ProjectOpenedEvent>(_subProjectOpened);
			GESA::Event::EventBus::unsubscribe<GESA::Editor::Event::ProjectExitEvent>(_subProjectExit);

			if (_startPanel)
			{
				delete _startPanel;
				_startPanel = nullptr;
			}

			for (int i = 0; i < _panels.size(); ++i)
			{
				_panels[i]->onDestroy();
				delete _panels[i];
			}

			_panels.clear();

			if (_project)
			{
				_project->close();
				delete _project;
				_project = nullptr;
			}

			EditorIcons::unload();

			ImGui_ImplOpenGL3_Shutdown();
			ImGui_ImplGlfw_Shutdown();
			ImGui::DestroyContext();

			if (_window)
			{
				glfwDestroyWindow(_window);
			}

			glfwTerminate();

			if (_started)
			{
				GESA::shutdown();
			}
		}

		void EditorApp::addPanel(IEditorPanel* panel)
		{
			if (!panel)
			{
				return;
			}

			_panels.push_back(panel);
		}

		EditorProject* EditorApp::getProject() const
		{
			return _project;
		}

		bool EditorApp::initGLFW()
		{
			if (!glfwInit())
			{
				return false;
			}

			glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
			glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
			glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
			glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);

			_window = glfwCreateWindow(1280, 720, "GESA Editor", nullptr, nullptr);
			if (!_window)
			{
				glfwTerminate();
				return false;
			}

			glfwMakeContextCurrent(_window);
			glfwSwapInterval(1);

			return true;
		}

		bool EditorApp::initImGui()
		{
			IMGUI_CHECKVERSION();
			ImGui::CreateContext();

			ImGuiIO& io = ImGui::GetIO();
			io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

			ImFont* defaultFont = io.Fonts->AddFontDefault(); 
			defaultFont->Scale = 1.5f; 

			ImGui::StyleColorsDark();

			ImGui_ImplGlfw_InitForOpenGL(_window, true);
			ImGui_ImplOpenGL3_Init("#version 330");

			return true;
		}

		void EditorApp::initEditor()
		{
			if (_startPanel)
			{
				_startPanel->setActive(false);
			}

			//Init engine
			if(!GESA::init(_project->getConfigPath().lexically_normal().generic_string(), "idle"))
			{
				glfwSetWindowShouldClose(_window, GLFW_TRUE);
				GESA_ERROR("Could not init engine with config file" << _project->getConfigPath());
				return;
			}

			EditorIcons::load("resources/icons");

			//Init all registered panels
			std::vector<std::string> panelsName = Editor::PanelsRegistry::getAllPanelsNames();

			for (std::string& s : panelsName)
			{
				IEditorPanel * p = GESA::NameFactory<GESA::Editor::IEditorPanel>::create(s);
				p->setProject(_project);
				p->onInit();
				addPanel(p);
			}
 
			Trash::setRoot(_project->getProjectPath());

			_started = true;
		}

		void EditorApp::setupDockingLayout(unsigned int dockspaceId)
		{
			ImGui::DockBuilderRemoveNode(dockspaceId);
			ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);

			ImGuiViewport* viewport = ImGui::GetMainViewport();
			ImGui::DockBuilderSetNodeSize(dockspaceId, viewport->WorkSize);

			// Split: left panel (20%) | center
			ImGuiID dockLeft = 0;
			ImGuiID dockCenter = 0;
			ImGui::DockBuilderSplitNode(dockspaceId, ImGuiDir_Left, 0.20f, &dockLeft, &dockCenter);

			// Split center: main viewport | bottom (25%)
			ImGuiID dockBottom = 0;
			ImGuiID dockMain = 0;
			ImGui::DockBuilderSplitNode(dockCenter, ImGuiDir_Down, 0.25f, &dockBottom, &dockMain);

			// Split main: center viewport | right panel (25%)
			ImGuiID dockRight = 0;
			ImGuiID dockViewport = 0;
			ImGui::DockBuilderSplitNode(dockMain, ImGuiDir_Right, 0.25f, &dockRight, &dockViewport);

			// Dock known windows
			ImGui::DockBuilderDockWindow("File Explorer", dockLeft);
			ImGui::DockBuilderDockWindow("Scene", dockViewport);
			ImGui::DockBuilderDockWindow("Game", dockViewport);
			ImGui::DockBuilderDockWindow("Inspector", dockRight);
			ImGui::DockBuilderDockWindow("Hierarchy", dockRight);
			ImGui::DockBuilderDockWindow("Console", dockBottom);
			ImGui::DockBuilderDockWindow("Assets", dockBottom);

			ImGui::DockBuilderFinish(dockspaceId);
		}
	}
}
