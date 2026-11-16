#include <imgui.h>
#include <filesystem>
#include <algorithm>
#include <fstream>

#include "Panels/FileExplorerPanel.h"
#include "Panels/FileExplorerCommands.h"
#include "EditorApp.h"
#include "EditorEvents.h"

#include "interfaces/EventBus.h"
#include "interfaces/Log.h"

#ifdef _WIN32
	#include <windows.h>
	#include <shellapi.h>
#elif __APPLE__
	#include <mach-o/dyld.h>
	#include <cstdlib>
#elif __linux__
	#include <cstdlib>
	#include <unistd.h>
#endif

namespace
{
	struct MenuNode
	{
		std::string label;
		std::vector<MenuNode> children;
		std::function<void(const std::string&)> callback;
		bool isLeaf;

		MenuNode()
		{
			isLeaf = false;
		}
	};

	void insertNode(MenuNode& root, const std::string& path, std::function<void(const std::string&)> cb)
	{
		size_t slash = path.find('/');
		if (slash == std::string::npos)
		{
			MenuNode leaf;
			leaf.label = path;
			leaf.callback = cb;
			leaf.isLeaf = true;
			root.children.push_back(leaf);
			return;
		}

		std::string segment = path.substr(0, slash);
		std::string rest = path.substr(slash + 1);

		for (size_t i = 0; i < root.children.size(); i++)
		{
			if (root.children[i].label == segment && !root.children[i].isLeaf)
			{
				insertNode(root.children[i], rest, cb);
				return;
			}
		}

		MenuNode node;
		node.label = segment;
		root.children.push_back(node);
		insertNode(root.children.back(), rest, cb);
	}

	bool renderTree(MenuNode& node, const std::string& dir)
	{
		bool invoked = false;
		for (size_t i = 0; i < node.children.size(); i++)
		{
			MenuNode& child = node.children[i];
			if (child.isLeaf)
			{
				if (ImGui::MenuItem(child.label.c_str()))
				{
					child.callback(dir);
					invoked = true;
				}
			}
			else
			{
				if (ImGui::BeginMenu(child.label.c_str()))
				{
					if (renderTree(child, dir))
					{
						invoked = true;
					}
					ImGui::EndMenu();
				}
			}
		}
		return invoked;
	}

	struct PendingCreate
	{
		bool active = false;
		std::string title;
		std::string extension;
		std::string dir;
		std::function<GESA::Editor::ICommand*(const std::string&, const std::string&)> makeCommand;
		std::function<void(const std::string&, const std::string&)> onSuccess;
	};

	PendingCreate& getPendingCreate()
	{
		static PendingCreate pending;
		return pending;
	}
}

namespace GESA
{
	namespace Editor
	{
		std::vector<FileExplorerPanel::FileMenuOption>& FileExplorerPanel::getMenuOptions()
		{
			static std::vector<FileMenuOption> options;
			return options;
		}

		void FileExplorerPanel::registerMenuOption(const std::string& menuPath, std::function<void(const std::string&)> callback)
		{
			FileMenuOption option;
			option.path = menuPath;
			option.callback = callback;
			getMenuOptions().push_back(option);
		}

		FileExplorerPanel::FileExplorerPanel(const std::string& projectRoot)
		{
			_projectRoot = projectRoot;
			_currentDir = projectRoot;
			_selectedIndex = -1;
			_iconZoom = 1.0f;
			_showNameModal = false;
			_modalFocusInput = false;
			std::memset(_modalNameBuffer, 0, sizeof(_modalNameBuffer));
			_active = true;
			_fileCommandExecutioner = new CommandExecutioner();
		}

		void FileExplorerPanel::onInit()
		{
			refreshEntries();
		}

		void FileExplorerPanel::onDraw()
		{
			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.18f, 0.18f, 0.20f, 1.0f));
			ImGui::Begin("File Explorer");
			drawToolbar();
			ImGui::Separator();
			drawEntries();

			PendingCreate& pending = getPendingCreate();
			if (pending.active)
			{
				_modalTitle = pending.title;
				_modalExtension = pending.extension;
				_modalFocusInput = true;
				std::memset(_modalNameBuffer, 0, sizeof(_modalNameBuffer));

				std::string dir = pending.dir;
				std::function<ICommand*(const std::string&, const std::string&)> makeCmd = pending.makeCommand;
				std::function<void(const std::string&, const std::string&)> onSuccess = pending.onSuccess;

				_modalCallback = [this, dir, makeCmd, onSuccess](const std::string& finalName) {
					if (!makeCmd)
					{
						refreshEntries();
						return;
					}

					ICommand* cmd = makeCmd(dir, finalName);
					if (!cmd)
					{
						refreshEntries();
						return;
					}

					if (_fileCommandExecutioner->execute(cmd))
					{
						if (onSuccess)
						{
							onSuccess(dir, finalName);
						}
					}

					refreshEntries();
				};

				_showNameModal = true;
				pending.active = false;
			}

			if (_showNameModal)
			{
				ImGui::OpenPopup("##NameModal");
				_showNameModal = false;
			}
			drawNameModal();

			handleShortcuts();

			ImGui::End();
			ImGui::PopStyleColor();
		}

		void FileExplorerPanel::onDestroy()
		{
			delete _fileCommandExecutioner;
			_fileCommandExecutioner = nullptr;
		}

		void FileExplorerPanel::handleShortcuts()
		{
			if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
			{
				return;
			}

			ImGuiIO& io = ImGui::GetIO();
			if (io.WantTextInput)
			{
				return;
			}

			bool ctrl = io.KeyCtrl;
			bool shift = io.KeyShift;

			if (ctrl && !shift && ImGui::IsKeyPressed(ImGuiKey_Z, false))
			{
				_fileCommandExecutioner->undo();
				refreshEntries();
			}
			else if ((ctrl && shift && ImGui::IsKeyPressed(ImGuiKey_Z, false)) || (ctrl && ImGui::IsKeyPressed(ImGuiKey_Y, false)))
			{
				_fileCommandExecutioner->redo();
				refreshEntries();
			}
		}

		void FileExplorerPanel::refreshEntries()
		{
			_entries.clear();
			_selectedIndex = -1;

			if (!std::filesystem::exists(_currentDir))
			{
				return;
			}

			std::vector<FileEntry> dirs;
			std::vector<FileEntry> files;

			for (std::filesystem::directory_iterator it(_currentDir); it != std::filesystem::directory_iterator(); ++it)
			{
				FileEntry entry;
				entry.name = it->path().filename().string();
				entry.fullPath = it->path().string();
				entry.isDirectory = it->is_directory();

				if (entry.isDirectory)
				{
					dirs.push_back(entry);
				}
				else
				{
					files.push_back(entry);
				}
			}

			std::sort(dirs.begin(), dirs.end(), [](const FileEntry& a, const FileEntry& b) { return a.name < b.name; });
			std::sort(files.begin(), files.end(), [](const FileEntry& a, const FileEntry& b) { return a.name < b.name; });

			for (size_t i = 0; i < dirs.size(); i++)
			{
				_entries.push_back(dirs[i]);
			}

			for (size_t i = 0; i < files.size(); i++)
			{
				_entries.push_back(files[i]);
			}
		}

		void FileExplorerPanel::navigateTo(const std::string& directory)
		{
			if (!isInsideRoot(directory))
			{
				return;
			}
			_currentDir = directory;
			refreshEntries();
		}

		void FileExplorerPanel::navigateBack()
		{
			std::string parentStr = std::filesystem::path(_currentDir).parent_path().string();
			if (!isInsideRoot(parentStr))
			{
				return;
			}
			_currentDir = parentStr;
			refreshEntries();
		}

		void FileExplorerPanel::drawToolbar()
		{
			bool canGoBack = (_currentDir != _projectRoot) && isInsideRoot(std::filesystem::path(_currentDir).parent_path().string());

			if (!canGoBack)
			{
				ImGui::BeginDisabled();
			}
			if (ImGui::Button("< Back"))
			{
				navigateBack();
			}
			if (!canGoBack)
			{
				ImGui::EndDisabled();
			}

			ImGui::SameLine();

			bool canUndo = _fileCommandExecutioner->canUndo();
			if (!canUndo)
			{
				ImGui::BeginDisabled();
			}
			if (ImGui::Button("Undo"))
			{
				_fileCommandExecutioner->undo();
				refreshEntries();
			}
			if (!canUndo)
			{
				ImGui::EndDisabled();
			}

			ImGui::SameLine();

			bool canRedo = _fileCommandExecutioner->canRedo();
			if (!canRedo)
			{
				ImGui::BeginDisabled();
			}
			if (ImGui::Button("Redo"))
			{
				_fileCommandExecutioner->redo();
				refreshEntries();
			}
			if (!canRedo)
			{
				ImGui::EndDisabled();
			}

			ImGui::SameLine();

			if (ImGui::Button("-"))
			{
				_iconZoom -= 0.1f;
				if (_iconZoom < 0.5f)
				{
					_iconZoom = 0.5f;
				}
			}

			ImGui::SameLine();
			ImGui::Text("%.0f%%", _iconZoom * 100.0f);
			ImGui::SameLine();

			if (ImGui::Button("+"))
			{
				_iconZoom += 0.1f;
				if (_iconZoom > 3.0f)
				{
					_iconZoom = 3.0f;
				}
			}

			ImGui::SameLine();
			std::string relativePath = std::filesystem::relative(_currentDir, _projectRoot).string();

			if (relativePath == ".")
			{
				relativePath = "/";
			}
			else
			{
				relativePath = "/" + relativePath;
			}

			ImGui::Text("  %s", relativePath.c_str());
		}

		unsigned int FileExplorerPanel::getIconForEntry(const FileEntry& entry) const
		{
			if (entry.isDirectory)
			{
				return EditorIcons::getIcon(std::string("resources/icons/folder.png"));
			}
			if (isSceneFile(entry.name))
			{
				return EditorIcons::getIcon(std::string("resources/icons/scene.png"));
			}
			if (entry.name.size() > 2 && entry.name.substr(entry.name.size() - 2) == ".h")
			{
				return EditorIcons::getIcon(std::string("resources/icons/header.png"));
			}
			if (entry.name.size() > 4 && entry.name.substr(entry.name.size() - 4) == ".cpp")
			{
				return EditorIcons::getIcon(std::string("resources/icons/cpp.png"));
			}
			return EditorIcons::getIcon(std::string("resources/icons/file.png"));
		}

		void FileExplorerPanel::drawEntries()
		{
			float iconSize = 48.0f * _iconZoom;
			float textHeight = ImGui::GetTextLineHeight() * 2.0f;
			float cellWidth = iconSize + 16.0f;
			float cellHeight = iconSize + textHeight + 8.0f;
			float padding = 4.0f;

			ImGui::BeginChild("##FileList", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_None);

			float availWidth = ImGui::GetContentRegionAvail().x;
			int columns = (int)(availWidth / (cellWidth + padding));
			if (columns < 1)
			{
				columns = 1;
			}

			int col = 0;
			bool clickedOnItem = false;
			bool openItemMenu = false;

			for (int i = 0; i < (int)_entries.size(); i++)
			{
				FileEntry& entry = _entries[i];
				ImGui::PushID(i);

				unsigned int iconTex = getIconForEntry(entry);
				bool isSelected = (_selectedIndex == i);

				ImVec2 cellStart = ImGui::GetCursorScreenPos();

				if (isSelected)
				{
					ImGui::GetWindowDrawList()->AddRectFilled(cellStart, ImVec2(cellStart.x + cellWidth, cellStart.y + cellHeight), IM_COL32(50, 80, 130, 180), 4.0f);
				}

				ImGui::InvisibleButton("##cell", ImVec2(cellWidth, cellHeight));

				if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
				{
					_selectedIndex = i;
					clickedOnItem = true;
					onDoubleClick(entry);
				}
				else if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
				{
					_selectedIndex = i;
					clickedOnItem = true;
				}

				if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
				{
					_selectedIndex = i;
					clickedOnItem = true;
					openItemMenu = true;
				}

				if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None))
				{
					_dragSourcePath = entry.fullPath;
					ImGui::SetDragDropPayload("FILE_ENTRY", _dragSourcePath.c_str(), _dragSourcePath.size() + 1);
					ImGui::Text("%s", entry.name.c_str());
					ImGui::EndDragDropSource();
				}

				if (entry.isDirectory && ImGui::BeginDragDropTarget())
				{
					const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("FILE_ENTRY");
					if (payload)
					{
						std::string sourcePath((const char*)payload->Data);
						std::string srcDir = std::filesystem::path(sourcePath).parent_path().string();
						std::string fileName = std::filesystem::path(sourcePath).filename().string();
						std::string destDir = entry.fullPath;

						if (srcDir != destDir && std::filesystem::exists(sourcePath))
						{
							FileMoveCommand* moveCmd = new FileMoveCommand(srcDir, fileName, destDir);
							_fileCommandExecutioner->execute(moveCmd);
							refreshEntries();
						}
					}
					ImGui::EndDragDropTarget();
				}

				if (isSelected && ImGui::IsKeyPressed(ImGuiKey_Delete))
				{
					onDelete(entry);
				}
				if (isSelected && ImGui::IsKeyPressed(ImGuiKey_F2))
				{
					onRename(entry);
				}

				if (iconTex != 0)
				{
					float iconX = cellStart.x + (cellWidth - iconSize) * 0.5f;
					float iconY = cellStart.y + 2.0f;
					ImGui::GetWindowDrawList()->AddImage((ImTextureID)(intptr_t)iconTex, ImVec2(iconX, iconY), ImVec2(iconX + iconSize, iconY + iconSize));
				}

				float textY = cellStart.y + iconSize + 4.0f;
				ImVec2 textSize = ImGui::CalcTextSize(entry.name.c_str());
				float textX = cellStart.x + (cellWidth - textSize.x) * 0.5f;
				if (textX < cellStart.x)
				{
					textX = cellStart.x;
				}

				ImGui::PushClipRect(ImVec2(cellStart.x, textY), ImVec2(cellStart.x + cellWidth, textY + textHeight), true);
				ImGui::GetWindowDrawList()->AddText(ImVec2(textX, textY), IM_COL32(220, 220, 220, 255), entry.name.c_str());
				ImGui::PopClipRect();

				if (col < columns - 1)
				{
					ImGui::SameLine(0.0f, padding);
					col++;
				}
				else
				{
					col = 0;
				}

				ImGui::PopID();
			}

			ImVec2 remaining = ImGui::GetContentRegionAvail();
			if (remaining.y > 0)
			{
				ImGui::InvisibleButton("##emptySpace", remaining);

				if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && !clickedOnItem)
				{
					_selectedIndex = -1;
				}
				if (ImGui::IsItemClicked(ImGuiMouseButton_Right) && !clickedOnItem)
				{
					_selectedIndex = -1;
					ImGui::OpenPopup("##BackgroundContext");
				}

				if (ImGui::BeginDragDropTarget())
				{
					const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("FILE_ENTRY");
					if (payload)
					{
						std::string sourcePath((const char*)payload->Data);
						std::string srcDir = std::filesystem::path(sourcePath).parent_path().string();
						std::string fileName = std::filesystem::path(sourcePath).filename().string();
						std::string destDir = _currentDir;

						if (srcDir != destDir && std::filesystem::exists(sourcePath))
						{
							FileMoveCommand* moveCmd = new FileMoveCommand(srcDir, fileName, destDir);
							_fileCommandExecutioner->execute(moveCmd);
							refreshEntries();
						}
					}
					ImGui::EndDragDropTarget();
				}
			}

			if (openItemMenu)
			{
				ImGui::OpenPopup("##ItemContext");
			}
			drawItemContextMenu();
			drawBackgroundContextMenu();

			ImGui::EndChild();
		}

		void FileExplorerPanel::drawItemContextMenu()
		{
			if (!ImGui::BeginPopup("##ItemContext"))
			{
				return;
			}

			if (_selectedIndex >= 0 && _selectedIndex < (int)_entries.size())
			{
				FileEntry& entry = _entries[_selectedIndex];

				if (entry.isDirectory)
				{
					if (ImGui::MenuItem("Open"))
					{
						onDoubleClick(entry);
					}
					ImGui::Separator();
				}

				if (ImGui::MenuItem("Open in OS"))
				{
					openFileWithOS(entry.fullPath);
				}
				ImGui::Separator();
				if (ImGui::MenuItem("Rename  (F2)"))
				{
					onRename(entry);
				}
				if (ImGui::MenuItem("Delete  (Del)"))
				{
					onDelete(entry);
				}
			}

			ImGui::EndPopup();
		}

		void FileExplorerPanel::drawBackgroundContextMenu()
		{
			if (!ImGui::BeginPopup("##BackgroundContext"))
			{
				return;
			}

			std::vector<FileMenuOption>& options = getMenuOptions();
			if (!options.empty())
			{
				MenuNode root;
				for (size_t i = 0; i < options.size(); i++)
				{
					insertNode(root, options[i].path, options[i].callback);
				}
				renderTree(root, _currentDir);
				ImGui::Separator();
			}

			if (ImGui::MenuItem("Refresh"))
			{
				refreshEntries();
			}
			if (ImGui::MenuItem("Open in OS"))
			{
				openFileWithOS(_currentDir);
			}

			ImGui::EndPopup();
		}

		void FileExplorerPanel::drawNameModal()
		{
			ImVec2 center = ImGui::GetMainViewport()->GetCenter();
			ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
			ImGui::SetNextWindowSize(ImVec2(350, 0));

			if (!ImGui::BeginPopupModal("##NameModal", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar))
			{
				return;
			}

			ImGui::TextUnformatted(_modalTitle.c_str());
			ImGui::Separator();
			ImGui::Spacing();

			if (_modalFocusInput)
			{
				ImGui::SetKeyboardFocusHere();
				_modalFocusInput = false;
			}

			bool hasExt = !_modalExtension.empty();
			float extWidth = hasExt ? ImGui::CalcTextSize(_modalExtension.c_str()).x + 8.0f : 0.0f;
			ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - extWidth);
			bool enterPressed = ImGui::InputText("##modalName", _modalNameBuffer, sizeof(_modalNameBuffer), ImGuiInputTextFlags_EnterReturnsTrue);

			if (hasExt)
			{
				ImGui::SameLine();
				ImGui::TextUnformatted(_modalExtension.c_str());
			}

			ImGui::Spacing();
			ImGui::Separator();
			ImGui::Spacing();

			float btnW = 80.0f;
			float spacing = 8.0f;
			ImGui::SetCursorPosX(ImGui::GetWindowWidth() - btnW * 2 - spacing - 16.0f);

			if (ImGui::Button("Cancel", ImVec2(btnW, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape))
			{
				ImGui::CloseCurrentPopup();
			}

			ImGui::SameLine(0.0f, spacing);

			bool valid = std::strlen(_modalNameBuffer) > 0;
			if (!valid)
			{
				ImGui::BeginDisabled();
			}
			if (ImGui::Button("OK", ImVec2(btnW, 0)) || (enterPressed && valid))
			{
				std::string finalName = std::string(_modalNameBuffer) + _modalExtension;
				if (_modalCallback)
				{
					_modalCallback(finalName);
				}
				ImGui::CloseCurrentPopup();
			}
			if (!valid)
			{
				ImGui::EndDisabled();
			}

			ImGui::EndPopup();
		}

		void FileExplorerPanel::onDoubleClick(const FileEntry& entry)
		{
			if (entry.isDirectory)
			{
				navigateTo(entry.fullPath);
				return;
			}

			if (isSceneFile(entry.name))
			{
				SceneOpenedEvent event;
				event.filePath = std::filesystem::relative(entry.fullPath, _projectRoot).lexically_normal().string();
				std::replace(event.filePath.begin(), event.filePath.end(), '\\', '/');
				Event::EventBus::publish(event);
				return;
			}

			openFileWithOS(entry.fullPath);
		}

		void FileExplorerPanel::onDelete(const FileEntry& entry)
		{
			std::string dirPath = std::filesystem::path(entry.fullPath).parent_path().string();

			FileRemoveCommand* removeCommand = new FileRemoveCommand(dirPath, entry.name);

			if (_fileCommandExecutioner->execute(removeCommand))
			{
				if (isSceneFile(entry.name))
				{
					SceneDeletedEvent event;
					event.filePath = entry.fullPath;
					Event::EventBus::publish(event);
				}
				if (isCodeFile(entry.name))
				{
					CodeFileDeletedEvent event;
					event.filePath = entry.fullPath;
					Event::EventBus::publish(event);
				}
			}

			refreshEntries();
		}

		void FileExplorerPanel::onRename(const FileEntry& entry)
		{
			_modalTitle = "Rename";
			_modalFocusInput = true;

			std::string name = entry.name;
			_modalExtension = "";

			if (!entry.isDirectory)
			{
				size_t dot = name.rfind('.');
				if (dot != std::string::npos && dot > 0)
				{
					_modalExtension = name.substr(dot);
					name = name.substr(0, dot);
				}
			}

			std::strncpy(_modalNameBuffer, name.c_str(), sizeof(_modalNameBuffer) - 1);
			_modalNameBuffer[sizeof(_modalNameBuffer) - 1] = '\0';

			std::string oldFullPath = entry.fullPath;
			std::string oldName = entry.name;
			_modalCallback = [this, oldFullPath, oldName](const std::string& newName) {
				if (newName == oldName)
				{
					return;
				}

				std::string folder = std::filesystem::path(oldFullPath).parent_path().string();
				FileRenameCommand* renameCommand = new FileRenameCommand(folder, oldName, newName);

				if (!_fileCommandExecutioner->execute(renameCommand))
				{
					refreshEntries();
					return;
				}

				std::string newPath = (std::filesystem::path(folder) / newName).string();

				if (isSceneFile(oldName) && !isSceneFile(newName))
				{
					SceneDeletedEvent evt;
					evt.filePath = oldFullPath;
					Event::EventBus::publish(evt);
				}
				if (isCodeFile(oldName))
				{
					CodeFileDeletedEvent evt;
					evt.filePath = oldFullPath;
					Event::EventBus::publish(evt);
				}
				if (isCodeFile(newName))
				{
					CodeFileCreatedEvent evt;
					evt.filePath = newPath;
					Event::EventBus::publish(evt);
				}

				refreshEntries();
			};

			_showNameModal = true;
		}

		void FileExplorerPanel::openFileWithOS(const std::string& filePath)
		{
			#ifdef _WIN32
				ShellExecuteA(NULL, "open", filePath.c_str(), NULL, NULL, SW_SHOWNORMAL);
			#elif __APPLE__
				std::string command = "open \"" + filePath + "\"";
				std::system(command.c_str());
			#elif __linux__
				std::string command = "xdg-open \"" + filePath + "\" &";
				std::system(command.c_str());
			#endif
		}

		bool FileExplorerPanel::isSceneFile(const std::string& filePath) const
		{
			if (filePath.size() < 6)
			{
				return false;
			}
			return filePath.substr(filePath.size() - 6) == ".scene";
		}

		bool FileExplorerPanel::isCodeFile(const std::string& filePath) const
		{
			if (filePath.size() < 2)
			{
				return false;
			}
			if (filePath.size() >= 4 && filePath.substr(filePath.size() - 4) == ".cpp")
			{
				return true;
			}
			if (filePath.size() >= 4 && filePath.substr(filePath.size() - 4) == ".hpp")
			{
				return true;
			}
			if (filePath.substr(filePath.size() - 2) == ".h")
			{
				return true;
			}
			if (filePath.substr(filePath.size() - 2) == ".c")
			{
				return true;
			}
			return false;
		}

		bool FileExplorerPanel::isInsideRoot(const std::string& path) const
		{
			std::filesystem::path canonical;
			std::filesystem::path rootCanonical;

			try
			{
				canonical = std::filesystem::weakly_canonical(path);
				rootCanonical = std::filesystem::weakly_canonical(_projectRoot);
			}
			catch (...)
			{
				return false;
			}

			std::string canonicalStr = canonical.string();
			std::string rootStr = rootCanonical.string();
			if (canonicalStr.size() < rootStr.size())
			{
				return false;
			}
			return canonicalStr.substr(0, rootStr.size()) == rootStr;
		}

		std::string FileExplorerPanel::getIconsPath() const
		{
			std::string exePath;

			#ifdef _WIN32
				char buffer[MAX_PATH];
				GetModuleFileNameA(NULL, buffer, MAX_PATH);
				exePath = std::string(buffer);
			#elif __APPLE__
				char buffer[1024];
				uint32_t size = sizeof(buffer);
				_NSGetExecutablePath(buffer, &size);
				exePath = std::string(buffer);
			#elif __linux__
				char buffer[1024];
				ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
				if (len != -1)
				{
					buffer[len] = '\0';
					exePath = std::string(buffer);
				}
			#endif

			std::filesystem::path exeDir = std::filesystem::path(exePath).parent_path();
			return exeDir.string() + "/resources/icons";
		}

		REGISTER_FILE_MENU_OPTION("Create/Folder", [](const std::string& dir) {
			PendingCreate& p = getPendingCreate();
			p.active = true;
			p.title = "Create Folder";
			p.extension = "";
			p.dir = dir;
			p.makeCommand = [](const std::string& d, const std::string& name) -> GESA::Editor::ICommand* {
				return new GESA::Editor::CreateDirectoryCommand(d, name);
			};
			p.onSuccess = nullptr;
		});

		REGISTER_FILE_MENU_OPTION("Create/Code/Header (.h)", [](const std::string& dir) {
			PendingCreate& p = getPendingCreate();
			p.active = true;
			p.title = "Create Header";
			p.extension = ".h";
			p.dir = dir;
			p.makeCommand = [](const std::string& d, const std::string& name) -> ICommand* {
				return new CreateFileCommand(d, name, "#pragma once\n\n");
			};
			p.onSuccess = [](const std::string& d, const std::string& name) {
				CodeFileCreatedEvent event;
				event.filePath = (std::filesystem::path(d) / name).string();
				Event::EventBus::publish(event);
			};
		});

		REGISTER_FILE_MENU_OPTION("Create/Code/Source (.cpp)", [](const std::string& dir) {
			PendingCreate& p = getPendingCreate();
			p.active = true;
			p.title = "Create Source";
			p.extension = ".cpp";
			p.dir = dir;
			p.makeCommand = [](const std::string& d, const std::string& name) -> ICommand* {
				return new CreateFileCommand(d, name, "\n");
			};
			p.onSuccess = [](const std::string& d, const std::string& name) {
				CodeFileCreatedEvent event;
				event.filePath = (std::filesystem::path(d) / name).string();
				Event::EventBus::publish(event);
			};
		});

		REGISTER_FILE_MENU_OPTION("Create/Data/Scene (.scene)", [](const std::string& dir) {
			PendingCreate& p = getPendingCreate();
			p.active = true;
			p.title = "Create Scene";
			p.extension = ".scene";
			p.dir = dir;
			p.makeCommand = [](const std::string& d, const std::string& name) -> ICommand* {
				std::string baseName = name;
				size_t dot = baseName.rfind('.');
				if (dot != std::string::npos)
				{
					baseName = baseName.substr(0, dot);
				}
				std::string content = "{\n";
				content += "    \"name\": \"" + baseName + "\",\n";
				content += "    \"bi\": 0,\n";
				content += "    \"gameObjects\": []\n";
				content += "}\n";
				return new CreateFileCommand(d, name, content);
			};
			p.onSuccess = [](const std::string& d, const std::string& name) {
				std::string baseName = name;
				size_t dot = baseName.rfind('.');
				if (dot != std::string::npos)
				{
					baseName = baseName.substr(0, dot);
				}
				SceneCreatedEvent event;
				event.folderPath = d;
				event.sceneName = baseName;
				Event::EventBus::publish(event);
			};
		});

		REGISTER_FILE_MENU_OPTION("Create/Generic File", [](const std::string& dir) {
			PendingCreate& p = getPendingCreate();
			p.active = true;
			p.title = "Create File";
			p.extension = "";
			p.dir = dir;
			p.makeCommand = [](const std::string& d, const std::string& name) -> ICommand* {
				return new CreateFileCommand(d, name);
			};
			p.onSuccess = nullptr;
		});
	}
}