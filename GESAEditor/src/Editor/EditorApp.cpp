#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <imgui_internal.h>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>

#ifdef _WIN32
    #include <windows.h>
#elif __linux__
    #include <unistd.h>
    #include <limits.h>
#elif __APPLE__
    #include <mach-o/dyld.h>
    #include <limits.h>
#endif

#include "interfaces/Log.h"
#include "Editor/EditorState.h"
#include "Editor/EditorApp.h"
#include "Editor/EditorEvents.h"
#include "Editor/EditorProject.h"
#include "Panels/EditorPanel.h"
#include "Panels/IntroPanel.h"
#include "Panels/PanelsRegistry.h"

namespace GESA
{
	namespace Editor
	{
		EditorApp::EditorApp()
		{
			GESA::Logging::Log::setLevel(GESA::Logging::LogLevel::VERBOSE);

			//First we must init glfw, if something fails we should close the editor
			if (!glfwInit())
			{
				EditorState::_error = true;
				GESA_ERROR("EditorApp::EditorApp - GLFW init error!");
				return;
			}

			//then, we must create the main editor window
			glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
			glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
			glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

			GLFWwindow* window = glfwCreateWindow(1920, 1080, "GESAEditor", nullptr, nullptr);

			if (!window)
			{
				EditorState::_error = true;
				GESA_ERROR("EditorApp::EditorApp - Window should not be created!");
				return;
			}

			EditorState::_editorAppWindow = window;
			EditorState::_running = true;


			glfwMakeContextCurrent(window);
			glfwSwapInterval(1);

			IMGUI_CHECKVERSION();
			ImGui::CreateContext();
			ImGui::StyleColorsDark();
			ImGui_ImplGlfw_InitForOpenGL(window, true);
			ImGui_ImplOpenGL3_Init("#version 330");
			ImGuiIO& io = ImGui::GetIO();
			io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

			//We subscribe to editor events
			_exitEditorSId = GESA::Event::EventBus::subscribe<ExitEditorEvent>([](const ExitEditorEvent& event) {
				EditorState::_running = false;
			});

			_projectCreatedSId = GESA::Event::EventBus::subscribe<CreateProjectEvent>([this](const CreateProjectEvent& event) {
				GESA_LOG("EditorApp - Create project: " << event.projectName << " at " << event.projectPath);
				createProject(event.projectPath, event.projectName);
			});

			_projectOpenedSId = GESA::Event::EventBus::subscribe<OpenProjectEvent>([this](const OpenProjectEvent& event) {
				GESA_LOG("EditorApp - Open project: " << event.projectPath);
				openProject(event.projectPath);
			});

			//We create the intro panel (always when opening the editor we will need to show the intro panel)
			_introPanel = new IntroPanel();
			addChild(_introPanel);

			//Now we get the engine path
			#ifdef _WIN32
				char buffer[MAX_PATH];
				GetModuleFileNameA(NULL, buffer, MAX_PATH);
			#elif __linux__
				char buffer[PATH_MAX];
				readlink("/proc/self/exe", buffer, PATH_MAX);
			#elif __APPLE__
				char buffer[PATH_MAX];
				uint32_t size = PATH_MAX;
				_NSGetExecutablePath(buffer, &size);
			#endif

			std::filesystem::path exePath(buffer);
			std::filesystem::path engineRoot = exePath.parent_path().parent_path().parent_path().parent_path().parent_path();
			EditorState::_enginePath = engineRoot.string();

			GESA_LOG("EditorApp::EditorApp - Editor app correctly created with path set to " << EditorState::_enginePath);
		}

		void EditorApp::onInit()
		{
			for (IEditorSystem* child : _children)
			{
				child->onInit();
			}

			GESA_LOG("EditorApp::onInit - Editor app correctly init!");
		}

		void EditorApp::onDraw()
		{
			if (glfwWindowShouldClose(EditorState::_editorAppWindow) || !EditorState::_running)
			{
				EditorState::_running = false;
				return;
			}

			//we poll events
			glfwPollEvents();

			int w, h;
			glfwGetFramebufferSize(EditorState::_editorAppWindow, &w, &h);
			glViewport(0, 0, w, h);
			glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT);

			//we start imgui frame
			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();

			renderDockSpace();

			for (IEditorSystem* child : _children)
			{
				if (child->isVisible())
				{
					child->onDraw();
				}
			}

			ImGui::Render();
			ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

			glfwSwapBuffers(EditorState::_editorAppWindow);

		}

		void EditorApp::onDestroy()
		{

			//we remove the Subscriptions
			GESA::Event::EventBus::unsubscribe<OpenProjectEvent>(_projectOpenedSId);
			GESA::Event::EventBus::unsubscribe<CreateProjectEvent>(_projectCreatedSId);
			GESA::Event::EventBus::unsubscribe<ExitEditorEvent>(_exitEditorSId);

			//Shutdown runtime
			_runtime.shutdown();

			//Clean up the opened project if any
			if (EditorState::_openedProject != nullptr)
			{
				delete EditorState::_openedProject;
				EditorState::_openedProject = nullptr;
			}

			for (IEditorSystem* child : _children)
			{
				child->onDestroy();
				delete child;
			}

			_children.clear();

			if (_introPanel != nullptr)
			{
				_introPanel = nullptr;
			}

			//we destroy imgui context
			ImGui_ImplOpenGL3_Shutdown();
			ImGui_ImplGlfw_Shutdown();
			ImGui::DestroyContext();

			//We destory the window and free memory
			glfwDestroyWindow(EditorState::_editorAppWindow);
			glfwTerminate();

			EditorState::_editorAppWindow = nullptr;

			GESA_LOG("EditorState::onDestroy - Editor shutting down!");
		}

		void EditorApp::addChild(IEditorSystem* child)
		{
			if (!child)
			{
				return;
			}

			// Only accepts EditorPanel or derived
			EditorPanel* panel = dynamic_cast<EditorPanel*>(child);
			if (!panel)
			{
				return;
			}

			IEditorSystem::addChild(child);
		}

		void EditorApp::removeChild(IEditorSystem* child)
		{
			if (!child)
			{
				return;
			}

			EditorPanel* panel = dynamic_cast<EditorPanel*>(child);
			if (!panel)
			{
				return;
			}

			IEditorSystem::removeChild(child);
		}

		void EditorApp::renderDockSpace()
		{
			ImGuiViewport* viewport = ImGui::GetMainViewport();
			ImGui::SetNextWindowPos(viewport->Pos);
			ImGui::SetNextWindowSize(viewport->Size);

			ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar
				| ImGuiWindowFlags_NoCollapse
				| ImGuiWindowFlags_NoResize
				| ImGuiWindowFlags_NoMove
				| ImGuiWindowFlags_NoBringToFrontOnFocus
				| ImGuiWindowFlags_NoNavFocus
				| ImGuiWindowFlags_MenuBar;

			ImGui::Begin("EditorDockSpace", nullptr, flags);
			ImGui::DockSpace(ImGui::GetID("MainDockSpace"));
			ImGui::End();
		}

		//------ Project management ------

		void EditorApp::openProject(const std::string& fPath)
		{
			if (EditorState::_openedProject != NULL)
			{
				delete EditorState::_openedProject;
			}

			EditorState::_openedProject = new EditorProject();

			if (!EditorState::_openedProject->openProject(fPath))
			{
				GESA_ERROR("EditorApp::openProject -> Could not open project!");
				return;
			}

			if (!_runtime.start())
			{
				GESA_ERROR("EditorApp::openProject -> Runtime failed to start!");
				return;
			}

			_introPanel->setVisible(false);

			spawnPanels();
		}

		void EditorApp::createProject(const std::string& folderPath, const std::string& projectName)
		{
			if (EditorState::_openedProject != NULL)
			{
				delete EditorState::_openedProject;
			}

			EditorState::_openedProject = new EditorProject();

			if (!EditorState::_openedProject->createProject(folderPath, projectName))
			{
				GESA_ERROR("EditorApp::createProject -> Could not create project!");
				return;
			}


			if (!_runtime.start())
			{
				GESA_ERROR("EditorApp::createProject -> Runtime failed to start!");
				return;
			}

			_introPanel->setVisible(false);

			//now we read the registry and create all the panels
			spawnPanels();
		}

		void EditorApp::spawnPanels()
		{
			std::unordered_map<std::type_index, std::function<EditorPanel* ()>>& registry = PanelsRegistry::getRegistry();

			for(std::pair<std::type_index, std::function<EditorPanel* ()>> pair : registry)
			{
				EditorPanel* child = pair.second();
				child->onInit();
				addChild(child);
			}
		}
	}
}