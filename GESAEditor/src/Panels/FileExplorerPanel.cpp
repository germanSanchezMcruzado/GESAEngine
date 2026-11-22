#include <imgui.h>
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <cstring>
#include <sstream>
#include <vector>

#ifdef _WIN32
	#include <windows.h>
	#include <shellapi.h>
#elif __APPLE__
	#include <cstdlib>
#elif __linux__
	#include <cstdlib>
#endif

#include "Panels/FileExplorerPanel.h"
#include "EditorProject.h"
#include "EditorEvents.h"
#include "EditorIcons.h"

#include "interfaces/EventBus.h"
#include "interfaces/Log.h"
#include "Scenes.h"
#include "Scene.h"

// ─── Background context menu (right-click on empty space) ─────────────────────

REGISTER_FILE_EXPLORER_BG_OPTION("Create/Folder", [](GESA::Editor::FileExplorerPanel& p) {
	p.beginCreateModal(GESA::Editor::FileExplorerPanel::PendingAction::CreateFolder, "Create Folder", "");
});

REGISTER_FILE_EXPLORER_BG_OPTION("Create/Code/Header (.h)", [](GESA::Editor::FileExplorerPanel& p) {
	p.beginCreateModal(GESA::Editor::FileExplorerPanel::PendingAction::CreateHeader, "Create Header", ".h");
});

REGISTER_FILE_EXPLORER_BG_OPTION("Create/Code/Source (.cpp)", [](GESA::Editor::FileExplorerPanel& p) {
	p.beginCreateModal(GESA::Editor::FileExplorerPanel::PendingAction::CreateSource, "Create Source", ".cpp");
});

REGISTER_FILE_EXPLORER_BG_OPTION("Create/Code/Component", [](GESA::Editor::FileExplorerPanel& p) {
	p.beginCreateModal(GESA::Editor::FileExplorerPanel::PendingAction::CreateComponent, "Create Component", ".h");
});

REGISTER_FILE_EXPLORER_BG_OPTION("Create/Scene (.scene)", [](GESA::Editor::FileExplorerPanel& p) {
	p.beginCreateModal(GESA::Editor::FileExplorerPanel::PendingAction::CreateScene, "Create Scene", ".scene");
});

REGISTER_FILE_EXPLORER_BG_OPTION("Create/Generic File", [](GESA::Editor::FileExplorerPanel& p) {
	p.beginCreateModal(GESA::Editor::FileExplorerPanel::PendingAction::CreateGeneric, "Create File", "");
});

REGISTER_FILE_EXPLORER_BG_OPTION("Refresh", [](GESA::Editor::FileExplorerPanel& p) {
	p.refreshEntries();
});

REGISTER_FILE_EXPLORER_BG_OPTION("Open in OS", [](GESA::Editor::FileExplorerPanel& p) {
	p.openInOS(p.getCurrentDir());
});

// ─── Item context menu (right-click on a file/folder) ─────────────────────────

REGISTER_FILE_EXPLORER_ITEM_OPTION("Open in OS", [](GESA::Editor::FileExplorerPanel& p) {
	const GESA::Editor::FileExplorerPanel::FileEntry* e = p.getSelectedEntry();
	if (e)
	{
		p.openInOS(e->fullPath);
	}
});

REGISTER_FILE_EXPLORER_ITEM_OPTION("Rename  (F2)", [](GESA::Editor::FileExplorerPanel& p) {
	const GESA::Editor::FileExplorerPanel::FileEntry* e = p.getSelectedEntry();
	if (e)
	{
		p.beginRenameModal(*e);
	}
});

REGISTER_FILE_EXPLORER_ITEM_OPTION("Delete  (Del)", [](GESA::Editor::FileExplorerPanel& p) {
	p.deleteSelected();
});

// ─── Implementation ───────────────────────────────────────────────────────────

namespace GESA
{
	namespace Editor
	{
		// Recursively draws a MenuNode tree as ImGui menus
		static void drawMenuTree(MenuNode<FileExplorerPanel&>& node, FileExplorerPanel& panel)
		{
			for (size_t i = 0; i < node.children.size(); i++)
			{
				MenuNode<FileExplorerPanel&>& child = node.children[i];
				if (child.isLeaf)
				{
					if (ImGui::MenuItem(child.label.c_str()))
					{
						child.callback(panel);
					}
				}
				else
				{
					if (ImGui::BeginMenu(child.label.c_str()))
					{
						drawMenuTree(child, panel);
						ImGui::EndMenu();
					}
				}
			}
		}

		static std::string readFileToString(const std::string& path)
		{
			std::ifstream file(path);
			if (!file)
			{
				return "";
			}

			std::ostringstream ss;
			ss << file.rdbuf();
			return ss.str();
		}

		static void replaceAll(std::string& str, const std::string& from, const std::string& to)
		{
			if (from.empty())
			{
				return;
			}

			size_t pos = 0;
			while ((pos = str.find(from, pos)) != std::string::npos)
			{
				str.replace(pos, from.size(), to);
				pos += to.size();
			}
		}

		// ─── Lifecycle ────────────────────────────────────────────────────────

		FileExplorerPanel::FileExplorerPanel()
		{
			_currentDir = "";
			_selectedIndex = -1;
			_iconZoom = 1.0f;
			_showNameModal = false;
			_modalFocusInput = false;
			std::memset(_modalNameBuffer, 0, sizeof(_modalNameBuffer));
			_pendingAction = PendingAction::None;
			_active = true;
		}

		void FileExplorerPanel::onInit()
		{
			_currentDir = _project->getProjectPath();
			refreshEntries();
		}

		void FileExplorerPanel::onDraw()
		{
			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.18f, 0.18f, 0.20f, 1.0f));
			ImGui::Begin("File Explorer");

			drawToolbar();
			ImGui::Separator();

			bool hasParent = !_parentEntries.empty();

			if (hasParent)
			{
				float totalWidth = ImGui::GetContentRegionAvail().x;
				float parentWidth = totalWidth * 0.25f;
				float currentWidth = totalWidth - parentWidth - 4.0f;

				ImGui::BeginChild("##ParentPreview", ImVec2(parentWidth, 0), ImGuiChildFlags_Borders);
				std::string parentName = std::filesystem::path(_currentDir).parent_path().filename().string();
				ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "< %s", parentName.c_str());
				ImGui::Separator();
				drawParentPreview();
				ImGui::EndChild();

				ImGui::SameLine(0.0f, 4.0f);

				ImGui::BeginChild("##CurrentDir", ImVec2(currentWidth, 0), ImGuiChildFlags_None);
				drawEntries();
				ImGui::EndChild();
			}
			else
			{
				drawEntries();
			}

			if (_showNameModal)
			{
				ImGui::OpenPopup("##NameModal");
				_showNameModal = false;
			}
			drawNameModal();

			ImGui::End();
			ImGui::PopStyleColor();
		}

		void FileExplorerPanel::onDestroy()
		{
		}

		// ─── Public accessors ─────────────────────────────────────────────────

		const std::string& FileExplorerPanel::getCurrentDir() const
		{
			return _currentDir;
		}

		const FileExplorerPanel::FileEntry* FileExplorerPanel::getSelectedEntry() const
		{
			if (_selectedIndex >= 0 && _selectedIndex < (int)_entries.size())
			{
				return &_entries[_selectedIndex];
			}
			return nullptr;
		}

		// ─── Public actions ───────────────────────────────────────────────────

		void FileExplorerPanel::deleteSelected()
		{
			if (_selectedIndex >= 0 && _selectedIndex < (int)_entries.size())
			{
				onDelete(_entries[_selectedIndex]);
				refreshEntries();
			}
		}

		void FileExplorerPanel::openSelected()
		{
			if (_selectedIndex >= 0 && _selectedIndex < (int)_entries.size())
			{
				onDoubleClick(_entries[_selectedIndex]);
			}
		}

		void FileExplorerPanel::openInOS(const std::string& path)
		{
			#ifdef _WIN32
				ShellExecuteA(NULL, "open", path.c_str(), NULL, NULL, SW_SHOWNORMAL);
			#elif __APPLE__
				std::string command = "open \"" + path + "\"";
				std::system(command.c_str());
			#elif __linux__
				std::string command = "xdg-open \"" + path + "\" &";
				std::system(command.c_str());
			#endif
		}

		// ─── Entries ──────────────────────────────────────────────────────────

		void FileExplorerPanel::refreshEntries()
		{
			_entries.clear();
			_parentEntries.clear();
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

			std::string parentStr = std::filesystem::path(_currentDir).parent_path().string();
			if (isInsideRoot(parentStr))
			{
				std::vector<FileEntry> parentDirs;
				std::vector<FileEntry> parentFiles;

				for (std::filesystem::directory_iterator it(parentStr); it != std::filesystem::directory_iterator(); ++it)
				{
					FileEntry entry;
					entry.name = it->path().filename().string();
					entry.fullPath = it->path().string();
					entry.isDirectory = it->is_directory();

					if (entry.isDirectory)
					{
						parentDirs.push_back(entry);
					}
					else
					{
						parentFiles.push_back(entry);
					}
				}

				std::sort(parentDirs.begin(), parentDirs.end(), [](const FileEntry& a, const FileEntry& b) { return a.name < b.name; });
				std::sort(parentFiles.begin(), parentFiles.end(), [](const FileEntry& a, const FileEntry& b) { return a.name < b.name; });

				for (size_t i = 0; i < parentDirs.size(); i++)
				{
					_parentEntries.push_back(parentDirs[i]);
				}
				for (size_t i = 0; i < parentFiles.size(); i++)
				{
					_parentEntries.push_back(parentFiles[i]);
				}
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

		// ─── Drawing ──────────────────────────────────────────────────────────

		void FileExplorerPanel::drawToolbar()
		{
			bool canGoBack = (_currentDir != _project->getProjectPath()) && isInsideRoot(std::filesystem::path(_currentDir).parent_path().string());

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

			if (canGoBack && ImGui::BeginDragDropTarget())
			{
				const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("FILE_ENTRY");
				if (payload)
				{
					std::string sourcePath(static_cast<const char*>(payload->Data));
					std::string parentDir = std::filesystem::path(_currentDir).parent_path().string();
					onMove(sourcePath, parentDir);
					refreshEntries();
				}
				ImGui::EndDragDropTarget();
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
			std::string relativePath = std::filesystem::relative(_currentDir, _project->getProjectPath()).string();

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

			int pendingDeleteIndex = -1;
			std::string pendingMoveSource = "";
			std::string pendingMoveDest = "";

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

				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip("%s", entry.name.c_str());
				}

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
					ImGui::SetDragDropPayload("FILE_ENTRY", entry.fullPath.c_str(), entry.fullPath.size() + 1);
					ImGui::Text("%s", entry.name.c_str());
					ImGui::EndDragDropSource();
				}

				if (entry.isDirectory && ImGui::BeginDragDropTarget())
				{
					const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("FILE_ENTRY");
					if (payload)
					{
						pendingMoveSource = std::string((const char*)payload->Data);
						pendingMoveDest = entry.fullPath;
					}
					ImGui::EndDragDropTarget();
				}

				if (isSelected && ImGui::IsKeyPressed(ImGuiKey_Delete))
				{
					pendingDeleteIndex = i;
				}
				if (isSelected && ImGui::IsKeyPressed(ImGuiKey_F2))
				{
					beginRenameModal(entry);
				}

				if (iconTex != 0)
				{
					float iconX = cellStart.x + (cellWidth - iconSize) * 0.5f;
					float iconY = cellStart.y + 2.0f;
					ImGui::GetWindowDrawList()->AddImage((ImTextureID)(intptr_t)iconTex, ImVec2(iconX, iconY), ImVec2(iconX + iconSize, iconY + iconSize));
				}

				float textTop = cellStart.y + iconSize + 4.0f;
				drawEntryLabel(cellStart.x, textTop, cellWidth, entry.name);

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
						pendingMoveSource = std::string((const char*)payload->Data);
						pendingMoveDest = _currentDir;
					}
					ImGui::EndDragDropTarget();
				}
			}

			if (pendingDeleteIndex >= 0 && pendingDeleteIndex < (int)_entries.size())
			{
				onDelete(_entries[pendingDeleteIndex]);
				refreshEntries();
			}
			else if (!pendingMoveSource.empty() && !pendingMoveDest.empty())
			{
				onMove(pendingMoveSource, pendingMoveDest);
				refreshEntries();
			}

			if (openItemMenu)
			{
				ImGui::OpenPopup("##ItemContext");
			}
			drawItemContextMenu();
			drawBackgroundContextMenu();

			ImGui::EndChild();
		}

		void FileExplorerPanel::drawParentPreview()
		{
			float iconSize = 32.0f;
			float textHeight = ImGui::GetTextLineHeight() * 2.0f;
			float cellWidth = iconSize + 16.0f;
			float cellHeight = iconSize + textHeight + 8.0f;
			float padding = 4.0f;

			float availWidth = ImGui::GetContentRegionAvail().x;
			int columns = (int)(availWidth / (cellWidth + padding));
			if (columns < 1)
			{
				columns = 1;
			}

			int col = 0;
			std::string pendingMoveSource = "";
			std::string pendingMoveDest = "";

			for (int i = 0; i < (int)_parentEntries.size(); i++)
			{
				FileEntry& entry = _parentEntries[i];
				ImGui::PushID(10000 + i);

				unsigned int iconTex = getIconForEntry(entry);

				bool isCurrentFolder = (entry.fullPath == _currentDir);

				ImVec2 cellStart = ImGui::GetCursorScreenPos();

				if (isCurrentFolder)
				{
					ImGui::GetWindowDrawList()->AddRectFilled(cellStart, ImVec2(cellStart.x + cellWidth, cellStart.y + cellHeight), IM_COL32(50, 80, 130, 180), 4.0f);
				}

				ImGui::InvisibleButton("##parentCell", ImVec2(cellWidth, cellHeight));

				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip("%s", entry.name.c_str());
				}

				if (entry.isDirectory && ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
				{
					navigateTo(entry.fullPath);
				}

				if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None))
				{
					ImGui::SetDragDropPayload("FILE_ENTRY", entry.fullPath.c_str(), entry.fullPath.size() + 1);
					ImGui::Text("%s", entry.name.c_str());
					ImGui::EndDragDropSource();
				}

				if (entry.isDirectory && ImGui::BeginDragDropTarget())
				{
					const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("FILE_ENTRY");
					if (payload)
					{
						pendingMoveSource = std::string((const char*)payload->Data);
						pendingMoveDest = entry.fullPath;
					}
					ImGui::EndDragDropTarget();
				}

				if (iconTex != 0)
				{
					float iconX = cellStart.x + (cellWidth - iconSize) * 0.5f;
					float iconY = cellStart.y + 2.0f;
					ImGui::GetWindowDrawList()->AddImage((ImTextureID)(intptr_t)iconTex, ImVec2(iconX, iconY), ImVec2(iconX + iconSize, iconY + iconSize));
				}

				float textTop = cellStart.y + iconSize + 4.0f;
				drawEntryLabel(cellStart.x, textTop, cellWidth, entry.name);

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
				ImGui::InvisibleButton("##parentEmptySpace", remaining);

				if (ImGui::BeginDragDropTarget())
				{
					const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("FILE_ENTRY");
					if (payload)
					{
						pendingMoveSource = std::string((const char*)payload->Data);
						std::string parentDir = std::filesystem::path(_currentDir).parent_path().string();
						pendingMoveDest = parentDir;
					}
					ImGui::EndDragDropTarget();
				}
			}

			if (!pendingMoveSource.empty() && !pendingMoveDest.empty())
			{
				onMove(pendingMoveSource, pendingMoveDest);
				refreshEntries();
			}
		}

		void FileExplorerPanel::drawEntryLabel(float cellX, float textTop, float cellWidth, const std::string& name)
		{
			ImDrawList* drawList = ImGui::GetWindowDrawList();
			ImU32 color = IM_COL32(220, 220, 220, 255);

			const int maxLines = 2;
			float lineHeight = ImGui::GetTextLineHeight();

			std::vector<std::string> lines;
			std::string current = "";

			for (size_t i = 0; i < name.size(); i++)
			{
				std::string candidate = current + name[i];
				if (ImGui::CalcTextSize(candidate.c_str()).x > cellWidth && !current.empty())
				{
					lines.push_back(current);
					current = std::string(1, name[i]);

					if ((int)lines.size() == maxLines)
					{
						break;
					}
				}
				else
				{
					current = candidate;
				}
			}

			if ((int)lines.size() < maxLines)
			{
				lines.push_back(current);
			}
			else
			{
				size_t consumed = 0;
				for (size_t i = 0; i < lines.size(); i++)
				{
					consumed += lines[i].size();
				}

				if (consumed < name.size())
				{
					std::string last = lines[maxLines - 1];
					while (!last.empty() && ImGui::CalcTextSize((last + "...").c_str()).x > cellWidth)
					{
						last.erase(last.size() - 1);
					}
					lines[maxLines - 1] = last + "...";
				}
			}

			float y = textTop;
			for (size_t i = 0; i < lines.size(); i++)
			{
				ImVec2 size = ImGui::CalcTextSize(lines[i].c_str());
				float x = cellX + (cellWidth - size.x) * 0.5f;
				if (x < cellX)
				{
					x = cellX;
				}
				drawList->AddText(ImVec2(x, y), color, lines[i].c_str());
				y += lineHeight;
			}
		}

		void FileExplorerPanel::drawItemContextMenu()
		{
			if (!ImGui::BeginPopup("##ItemContext"))
			{
				return;
			}

			const FileEntry* entry = getSelectedEntry();
			if (!entry)
			{
				ImGui::EndPopup();
				return;
			}

			if (entry->isDirectory)
			{
				if (ImGui::MenuItem("Open"))
				{
					navigateTo(entry->fullPath);
				}
				ImGui::Separator();
			}

			MenuNode<FileExplorerPanel&>& root = MenuRegistry<FileExplorerItemDomain, FileExplorerPanel&>::getRoot();
			bool firstDone = false;
			for (size_t i = 0; i < root.children.size(); i++)
			{
				MenuNode<FileExplorerPanel&>& child = root.children[i];
				if (child.isLeaf)
				{
					if (ImGui::MenuItem(child.label.c_str()))
					{
						child.callback(*this);
					}

					if (!firstDone)
					{
						ImGui::Separator();
						firstDone = true;
					}
				}
				else
				{
					if (ImGui::BeginMenu(child.label.c_str()))
					{
						drawMenuTree(child, *this);
						ImGui::EndMenu();
					}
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

			MenuNode<FileExplorerPanel&>& root = MenuRegistry<FileExplorerBgDomain, FileExplorerPanel&>::getRoot();

			bool hasSubmenus = false;
			for (size_t i = 0; i < root.children.size(); i++)
			{
				MenuNode<FileExplorerPanel&>& child = root.children[i];
				if (!child.isLeaf)
				{
					if (ImGui::BeginMenu(child.label.c_str()))
					{
						drawMenuTree(child, *this);
						ImGui::EndMenu();
					}
					hasSubmenus = true;
				}
			}

			if (hasSubmenus)
			{
				ImGui::Separator();
			}

			for (size_t i = 0; i < root.children.size(); i++)
			{
				MenuNode<FileExplorerPanel&>& child = root.children[i];
				if (child.isLeaf)
				{
					if (ImGui::MenuItem(child.label.c_str()))
					{
						child.callback(*this);
					}
				}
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
				_pendingAction = PendingAction::None;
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
				confirmNameModal(finalName);
				ImGui::CloseCurrentPopup();
			}
			if (!valid)
			{
				ImGui::EndDisabled();
			}

			ImGui::EndPopup();
		}

		// ─── Modal setup ──────────────────────────────────────────────────────

		void FileExplorerPanel::beginCreateModal(PendingAction action, const std::string& title, const std::string& extension)
		{
			_pendingAction = action;
			_modalTitle = title;
			_modalExtension = extension;
			_modalFocusInput = true;
			_renameSourcePath = "";
			std::memset(_modalNameBuffer, 0, sizeof(_modalNameBuffer));
			_showNameModal = true;
		}

		void FileExplorerPanel::beginRenameModal(const FileEntry& entry)
		{
			_pendingAction = PendingAction::Rename;
			_modalTitle = "Rename";
			_modalFocusInput = true;
			_renameSourcePath = entry.fullPath;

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

			_showNameModal = true;
		}

		void FileExplorerPanel::confirmNameModal(const std::string& finalName)
		{
			switch (_pendingAction)
			{
				case PendingAction::CreateFolder:
					createFolder(_currentDir, finalName);
					break;
				case PendingAction::CreateHeader:
					createFile(_currentDir, finalName, "#pragma once\n\n");
					break;
				case PendingAction::CreateSource:
					createFile(_currentDir, finalName, "\n");
					break;
				case PendingAction::CreateComponent:
				{
					std::string baseName = std::filesystem::path(finalName).stem().string();
					createComponent(_currentDir, baseName);
					break;
				}
				case PendingAction::CreateScene:
					createScene(_currentDir, finalName);
					break;
				case PendingAction::CreateGeneric:
					createFile(_currentDir, finalName, "");
					break;
				case PendingAction::Rename:
					renameEntry(finalName);
					break;
				default:
					break;
			}

			_pendingAction = PendingAction::None;
			refreshEntries();
		}

		// ─── File operations ──────────────────────────────────────────────────

		void FileExplorerPanel::createFolder(const std::string& dir, const std::string& name)
		{
			std::string path = (std::filesystem::path(dir) / name).string();

			if (std::filesystem::exists(path))
			{
				GESA_WARNING("FileExplorerPanel::createFolder - already exists: " + path);
				return;
			}

			std::error_code ec;
			std::filesystem::create_directory(path, ec);
			if (ec)
			{
				GESA_WARNING("FileExplorerPanel::createFolder - failed: " + ec.message());
			}
		}

		void FileExplorerPanel::createFile(const std::string& dir, const std::string& name, const std::string& content)
		{
			std::string path = (std::filesystem::path(dir) / name).string();

			if (std::filesystem::exists(path))
			{
				GESA_WARNING("FileExplorerPanel::createFile - already exists: " + path);
				return;
			}

			std::ofstream file(path);
			if (!file)
			{
				GESA_WARNING("FileExplorerPanel::createFile - failed to create: " + path);
				return;
			}

			if (!content.empty())
			{
				file << content;
			}

			file.close();

			if (isCodeFile(name))
			{
				CodeFileCreatedEvent event;
				event.filePath = path;
				Event::EventBus::publish(event);
			}
		}

		void FileExplorerPanel::createComponent(const std::string& dir, const std::string& baseName)
		{
			std::string hPath = (std::filesystem::path(dir) / (baseName + ".h")).string();
			std::string cppPath = (std::filesystem::path(dir) / (baseName + ".cpp")).string();

			if (std::filesystem::exists(hPath) || std::filesystem::exists(cppPath))
			{
				GESA_WARNING("FileExplorerPanel::createComponent - file already exists for: " + baseName);
				return;
			}

			std::string templateH = readFileToString("resources/templates/TemplateFiles/TemplateComponent.h");
			std::string templateCpp = readFileToString("resources/templates/TemplateFiles/TemplateComponent.cpp");

			if (templateH.empty() || templateCpp.empty())
			{
				GESA_WARNING("FileExplorerPanel::createComponent - could not read template files");
				return;
			}

			replaceAll(templateH, "$ComponentName", baseName);
			replaceAll(templateCpp, "$ComponentName", baseName);

			{
				std::ofstream file(hPath);
				if (!file)
				{
					GESA_WARNING("FileExplorerPanel::createComponent - failed to create: " + hPath);
					return;
				}
				file << templateH;
				file.close();

				CodeFileCreatedEvent event;
				event.filePath = hPath;
				Event::EventBus::publish(event);
			}

			{
				std::ofstream file(cppPath);
				if (!file)
				{
					GESA_WARNING("FileExplorerPanel::createComponent - failed to create: " + cppPath);
					return;
				}
				file << templateCpp;
				file.close();

				CodeFileCreatedEvent event;
				event.filePath = cppPath;
				Event::EventBus::publish(event);
			}
		}

		void FileExplorerPanel::createScene(const std::string& dir, const std::string& name)
		{
			std::string baseName = stripSceneExtension(name);
			std::string relDir = getRelativePath(dir);

			SceneCreatedEvent event;
			event.folderPath = relDir;
			event.sceneName = baseName;
			Event::EventBus::publish(event);
		}

		void FileExplorerPanel::renameEntry(const std::string& finalName)
		{
			if (_renameSourcePath.empty())
			{
				return;
			}

			std::string oldName = std::filesystem::path(_renameSourcePath).filename().string();
			if (finalName == oldName)
			{
				return;
			}

			std::string folder = std::filesystem::path(_renameSourcePath).parent_path().string();
			std::string newPath = (std::filesystem::path(folder) / finalName).string();

			if (std::filesystem::exists(newPath))
			{
				GESA_WARNING("FileExplorerPanel::renameEntry - destination already exists: " + newPath);
				return;
			}

			// === Scene -> Scene: update registry, rename file, save JSON ======
			//
			// Three things must change for a scene rename to stick:
			//   1. Registry name/path maps        (in memory)
			//   2. File on disk                   (filesystem)
			//   3. "name" field inside the JSON   (file contents)
			//
			// If we skip step 3, reloading the scene from disk restores the old
			// name because deserialization reads it back from the file.
			if (isSceneFile(oldName) && isSceneFile(finalName))
			{
				std::string oldBase = stripSceneExtension(oldName);
				std::string newBase = stripSceneExtension(finalName);

				uint64_t sceneId = Scene::Scenes::getSceneIdByName(oldBase);

				if (sceneId == UINT64_MAX)
				{
					GESA_WARNING("FileExplorerPanel::renameEntry - scene not registered: " + oldBase);
					return;
				}

				// Step 1: registry rename (updates name maps and rebuilds the path)
				if (!Scene::Scenes::renameSceneById(sceneId, newBase))
				{
					GESA_WARNING("FileExplorerPanel::renameEntry - registry rename failed");
					return;
				}

				// Step 2: file on disk
				std::error_code ec;
				std::filesystem::rename(_renameSourcePath, newPath, ec);
				if (ec)
				{
					GESA_WARNING("FileExplorerPanel::renameEntry - file rename failed: " + ec.message());
					return;
				}

				// Step 3: save so the JSON contents get the new name too.
				// If the scene is not loaded, load it briefly so saveScene has
				// an instance to serialize (otherwise the file keeps the old name).
				bool wasLoaded = Scene::Scenes::isSceneLoadedById(sceneId);
				if (!wasLoaded)
				{
					Scene::Scenes::loadAdditiveById(sceneId);
				}

				Scene::Scene* s = Scene::Scenes::getSceneById(sceneId);
				if (s != nullptr)
				{
					Scene::Scenes::renameSceneById(s->getBuildIndex(), newBase);
					Scene::Scenes::saveSceneById(sceneId);
				}

				if (!wasLoaded)
				{
					Scene::Scenes::unloadAdditiveById(sceneId);
				}

				return;
			}

			// === Non-scene: just rename the file =============================
			std::error_code ec;
			std::filesystem::rename(_renameSourcePath, newPath, ec);
			if (ec)
			{
				GESA_WARNING("FileExplorerPanel::renameEntry - file rename failed: " + ec.message());
				return;
			}

			// Scene -> non-scene: the file is no longer a scene, unregister it
			if (isSceneFile(oldName) && !isSceneFile(finalName))
			{
				std::string oldBase = stripSceneExtension(oldName);
				uint64_t sceneId = Scene::Scenes::getSceneIdByName(oldBase);
				if (sceneId != UINT64_MAX)
				{
					Scene::Scenes::removeSceneById(sceneId);

					SceneDeletedEvent event;
					event.filePath = getRelativePath(_renameSourcePath);
					Event::EventBus::publish(event);
				}
			}

			// Non-scene -> scene: register a new scene with the new file
			if (!isSceneFile(oldName) && isSceneFile(finalName))
			{
				std::string baseName = stripSceneExtension(finalName);
				std::string relFolder = getRelativePath(folder);

				SceneCreatedEvent event;
				event.folderPath = relFolder;
				event.sceneName = baseName;
				Event::EventBus::publish(event);
			}

			if (isCodeFile(oldName))
			{
				CodeFileDeletedEvent event;
				event.filePath = _renameSourcePath;
				Event::EventBus::publish(event);
			}
			if (isCodeFile(finalName))
			{
				CodeFileCreatedEvent event;
				event.filePath = newPath;
				Event::EventBus::publish(event);
			}
		}

		// ─── Entry actions ────────────────────────────────────────────────────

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
				event.filePath = getRelativePath(entry.fullPath);
				Event::EventBus::publish(event);
				return;
			}

			openInOS(entry.fullPath);
		}

		void FileExplorerPanel::onDelete(const FileEntry& entry)
		{
			// === Scene: refuse to delete the default, otherwise unregister ====
			if (isSceneFile(entry.name))
			{
				std::string relPath = getRelativePath(entry.fullPath);
				uint64_t sceneId = Scene::Scenes::getSceneIdByPath(relPath);

				if (sceneId != UINT64_MAX)
				{
					// Can't delete the default scene; something must remain as default.
					if (sceneId == Scene::Scenes::getDefaultSceneIndex())
					{
						GESA_WARNING("FileExplorerPanel::onDelete - cannot delete default scene: " + relPath);
						return;
					}

					if (!Scene::Scenes::removeSceneById(sceneId))
					{
						GESA_WARNING("FileExplorerPanel::onDelete - failed to remove scene from registry: " + relPath);
						return;
					}

					SceneDeletedEvent event;
					event.filePath = relPath;
					Event::EventBus::publish(event);
				}
				else
				{
					GESA_WARNING("FileExplorerPanel::onDelete - scene not in registry, deleting file anyway: " + relPath);
				}
			}

			// === Delete on disk ==============================================
			std::error_code ec;
			std::filesystem::remove_all(entry.fullPath, ec);
			if (ec)
			{
				GESA_WARNING("FileExplorerPanel::onDelete - delete failed: " + ec.message());
				return;
			}

			if (isCodeFile(entry.name))
			{
				CodeFileDeletedEvent event;
				event.filePath = entry.fullPath;
				Event::EventBus::publish(event);
			}
		}

		void FileExplorerPanel::onMove(const std::string& sourcePath, const std::string& destDir)
		{
			std::string fileName = std::filesystem::path(sourcePath).filename().string();
			std::string destPath = (std::filesystem::path(destDir) / fileName).string();

			if (std::filesystem::path(sourcePath).parent_path() == std::filesystem::path(destDir))
			{
				return;
			}

			if (!std::filesystem::exists(sourcePath))
			{
				return;
			}

			if (std::filesystem::exists(destPath))
			{
				GESA_WARNING("FileExplorerPanel::onMove - destination already exists: " + destPath);
				return;
			}

			// === Scene: update registry path, then move the file =============
			if (isSceneFile(fileName))
			{
				std::string oldRelPath = getRelativePath(sourcePath);
				std::string newRelPath = getRelativePath(destPath);

				uint64_t sceneId = Scene::Scenes::getSceneIdByPath(oldRelPath);

				if (sceneId == UINT64_MAX)
				{
					GESA_WARNING("FileExplorerPanel::onMove - scene not registered at: " + oldRelPath);
				}
				else
				{
					if (!Scene::Scenes::moveSceneById(sceneId, newRelPath))
					{
						GESA_WARNING("FileExplorerPanel::onMove - registry move failed");
						return;
					}
				}
			}

			std::error_code ec;
			std::filesystem::rename(sourcePath, destPath, ec);
			if (ec)
			{
				GESA_WARNING("FileExplorerPanel::onMove - file move failed: " + ec.message());
				return;
			}

			if (isCodeFile(fileName))
			{
				CodeFileDeletedEvent delEvent;
				delEvent.filePath = sourcePath;
				Event::EventBus::publish(delEvent);

				CodeFileCreatedEvent createEvent;
				createEvent.filePath = destPath;
				Event::EventBus::publish(createEvent);
			}
		}

		// ─── Utilities ────────────────────────────────────────────────────────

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
				rootCanonical = std::filesystem::weakly_canonical(_project->getProjectPath());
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

		std::string FileExplorerPanel::stripSceneExtension(const std::string& name) const
		{
			const std::string ext = ".scene";
			if (name.size() > ext.size() && name.substr(name.size() - ext.size()) == ext)
			{
				return name.substr(0, name.size() - ext.size());
			}
			return name;
		}

		std::string FileExplorerPanel::getRelativePath(const std::string& absolutePath) const
		{
			std::string rel = std::filesystem::relative(absolutePath, _project->getProjectPath()).string();
			std::replace(rel.begin(), rel.end(), '\\', '/');

			if (rel == ".")
			{
				return "";
			}
			return rel;
		}
	}
}