#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <imgui_internal.h>
#include <filesystem>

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
		}

		// ---- Setup ----

		void EditorApp::onInit()
		{
			if (!initWindow())
			{
				EditorState::setError(true);
				return;
			}

			initImGui();
			discoverEnginePath();
			subscribeEvents();

			// Create the intro panel (always shown when editor opens)
			_introPanel = new IntroPanel();
			addChild(_introPanel);

			for (IEditorSystem* child : _children)
			{
				child->onInit();
			}

			GESA_LOG("EditorApp::onInit - Editor initialized");
		}

		bool EditorApp::initWindow()
		{
			if (!glfwInit())
			{
				GESA_ERROR("EditorApp::initWindow - GLFW init failed");
				return false;
			}

			glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
			glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
			glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

			GLFWwindow* window = glfwCreateWindow(1920, 1080, "GESAEditor", nullptr, nullptr);
			if (!window)
			{
				GESA_ERROR("EditorApp::initWindow - Window creation failed");
				glfwTerminate();
				return false;
			}

			EditorState::setWindow(window);
			EditorState::setRunning(true);

			glfwMakeContextCurrent(window);
			glfwSwapInterval(1);

			return true;
		}

		void EditorApp::initImGui()
		{
			IMGUI_CHECKVERSION();
			ImGui::CreateContext();
			ImGui::StyleColorsDark();
			ImGui_ImplGlfw_InitForOpenGL(EditorState::getWindow(), true);
			ImGui_ImplOpenGL3_Init("#version 330");

			ImGuiIO& io = ImGui::GetIO();
			io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
		}

		void EditorApp::discoverEnginePath()
		{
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
			EditorState::setEnginePath(engineRoot.string());

			GESA_LOG("EditorApp::discoverEnginePath - " << EditorState::getEnginePath());
		}

		void EditorApp::subscribeEvents()
		{
			_exitEditorSId = Event::EventBus::subscribe<ExitEditorEvent>([](const ExitEditorEvent&) {
				EditorState::setRunning(false);
			});

			_projectCreatedSId = Event::EventBus::subscribe<CreateProjectEvent>([this](const CreateProjectEvent& event) {
				GESA_LOG("EditorApp - Create project: " << event.projectName << " at " << event.projectPath);
				createProject(event.projectPath, event.projectName);
			});

			_projectOpenedSId = Event::EventBus::subscribe<OpenProjectEvent>([this](const OpenProjectEvent& event) {
				GESA_LOG("EditorApp - Open project: " << event.projectPath);
				openProject(event.projectPath);
			});

			_saveProjectSId = Event::EventBus::subscribe<SaveProjectEvent>([this](const SaveProjectEvent&) {
				saveProject();
			});

			_structureChangedSId = Event::EventBus::subscribe<ProjectStructureChangedEvent>([this](const ProjectStructureChangedEvent&) {
				onStructureChanged();
			});
		}

		// ---- Main loop ----

		void EditorApp::onDraw()
		{
			if (glfwWindowShouldClose(EditorState::getWindow()) || !EditorState::getRunning())
			{
				EditorState::setRunning(false);
				return;
			}

			glfwPollEvents();

			int w, h;
			glfwGetFramebufferSize(EditorState::getWindow(), &w, &h);
			glViewport(0, 0, w, h);
			glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT);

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
			glfwSwapBuffers(EditorState::getWindow());
		}

		void EditorApp::onDestroy()
		{
			// Unsubscribe all events
			Event::EventBus::unsubscribe<OpenProjectEvent>(_projectOpenedSId);
			Event::EventBus::unsubscribe<CreateProjectEvent>(_projectCreatedSId);
			Event::EventBus::unsubscribe<ExitEditorEvent>(_exitEditorSId);
			Event::EventBus::unsubscribe<SaveProjectEvent>(_saveProjectSId);
			Event::EventBus::unsubscribe<ProjectStructureChangedEvent>(_structureChangedSId);

			// Shutdown runtime and project
			closeCurrentProject();

			// Destroy children
			for (IEditorSystem* child : _children)
			{
				child->onDestroy();
				delete child;
			}
			_children.clear();
			_introPanel = nullptr;

			// Shutdown ImGui
			ImGui_ImplOpenGL3_Shutdown();
			ImGui_ImplGlfw_Shutdown();
			ImGui::DestroyContext();

			// Shutdown GLFW
			glfwDestroyWindow(EditorState::getWindow());
			glfwTerminate();
			EditorState::setWindow(nullptr);

			GESA_LOG("EditorApp::onDestroy - Editor shut down");
		}

		// ---- Children ----

		void EditorApp::addChild(IEditorSystem* child)
		{
			if (!child) return;

			EditorPanel* panel = dynamic_cast<EditorPanel*>(child);
			if (!panel) return;

			IEditorSystem::addChild(child);
		}

		void EditorApp::removeChild(IEditorSystem* child)
		{
			if (!child) return;

			EditorPanel* panel = dynamic_cast<EditorPanel*>(child);
			if (!panel) return;

			IEditorSystem::removeChild(child);
		}

		// ---- UI ----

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

		void EditorApp::spawnPanels()
		{
			std::unordered_map<std::type_index, std::function<EditorPanel* ()>>& registry = PanelsRegistry::getRegistry();

			for (std::pair<std::type_index, std::function<EditorPanel* ()>> pair : registry)
			{
				EditorPanel* child = pair.second();
				child->onInit();
				addChild(child);
			}
		}

		// ---- Project lifecycle ----

		void EditorApp::closeCurrentProject()
		{
			_runtime.shutdown();

			EditorProject* project = EditorState::getOpenedProject();
			if (project)
			{
				delete project;
				EditorState::setOpenedProject(nullptr);
			}
		}

		void EditorApp::openProject(const std::string& fPath)
		{
			closeCurrentProject();

			EditorProject* project = new EditorProject();
			if (!project->openProject(fPath))
			{
				GESA_ERROR("EditorApp::openProject - Failed to open project");
				delete project;
				return;
			}

			EditorState::setOpenedProject(project);

			if (!_runtime.start(project->getEngineConfig(), project->getProjectFolder()))
			{
				GESA_ERROR("EditorApp::openProject - Runtime failed to start");
				return;
			}

			_introPanel->setVisible(false);
			spawnPanels();

			uint64_t defaultIdx = EditorState::getOpenedProject()->getEngineConfig()["engine"]["scenes"]["defaultSceneIndex"].get<uint64_t>();
			for (const auto& s : EditorState::getOpenedProject()->getEngineConfig()["engine"]["scenes"]["scenes"])
			{
				if (s["bi"].get<uint64_t>() == defaultIdx)
				{
					Event::EventBus::publish<SceneOpenedEvent>({ EditorState::getOpenedProject()->getProjectFolder() + "/" + s["path"].get<std::string>()});
					break;
				}
			}
		}

		void EditorApp::createProject(const std::string& folderPath, const std::string& projectName)
		{
			closeCurrentProject();

			EditorProject* project = new EditorProject();
			if (!project->createProject(folderPath, projectName))
			{
				GESA_ERROR("EditorApp::createProject - Failed to create project");
				delete project;
				return;
			}

			EditorState::setOpenedProject(project);

			if (!_runtime.start(project->getEngineConfig(), project->getProjectFolder()))
			{
				GESA_ERROR("EditorApp::createProject - Runtime failed to start");
				return;
			}

			_introPanel->setVisible(false);
			spawnPanels();

			uint64_t defaultIdx = EditorState::getOpenedProject()->getEngineConfig()["engine"]["scenes"]["defaultSceneIndex"].get<uint64_t>();
			for (const auto& s : EditorState::getOpenedProject()->getEngineConfig()["engine"]["scenes"]["scenes"])
			{
				if (s["bi"].get<uint64_t>() == defaultIdx)
				{
					Event::EventBus::publish<SceneOpenedEvent>({ EditorState::getOpenedProject()->getProjectFolder() + "/" + s["path"].get<std::string>()});
					break;
				}
			}
		}

		void EditorApp::saveProject()
		{
			EditorProject* project = EditorState::getOpenedProject();
			if (!project) return;

			// Get current scene state from runtime and merge into project config
			if (_runtime.isRunning())
			{
				nlohmann::json scenesConfig = _runtime.dumpScenesConfig();
				project->updateScenesConfig(scenesConfig);
			}

			project->save();
		}

		void EditorApp::onStructureChanged()
		{
			EditorProject* project = EditorState::getOpenedProject();
			if (!project) return;

			project->parseProjectFiles();
			project->save();
		}
	}
}
