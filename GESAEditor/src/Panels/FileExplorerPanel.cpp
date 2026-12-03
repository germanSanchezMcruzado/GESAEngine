#include <imgui.h>
#include <fstream>

#include "interfaces/Log.h"
#include "Panels/FileExplorerPanel.h"
#include "EditorIcons.h"
#include "EditorProject.h"
#include "EditorEvents.h"
#include "interfaces/EventBus.h"
#include "Panels/MenuRegistry.h"

namespace GESA
{
	namespace Editor
	{
		FileExplorerPanel::FileExplorerPanel()
		{
			_zoom = 1.0f;
			_baseIconSize = ImVec2(64.0f, 64.0f);
			_actualFolder = "";
			_previousFolder = "";
			_creating = false;
			_renaming = false;
		}

		void FileExplorerPanel::onInit()
		{			
			_actualFolder = _project->getProjectPath();

			_fileIcon = EditorIcons::getIcon(std::string("resources/icons/file.png"));
			_folderIcon = EditorIcons::getIcon(std::string("resources/icons/folder.png"));
			_sceneIcon = EditorIcons::getIcon(std::string("resources/icons/scene.png"));
			_sourceIcon = EditorIcons::getIcon(std::string("resources/icons/cpp.png"));
			_headerIcon = EditorIcons::getIcon(std::string("resources/icons/header.png"));

			_fileCreateRequestSID = GESA::Event::EventBus::subscribe<Event::FileCreateRequestEvent>([this](const Event::FileCreateRequestEvent& e) {
				_creating = true;
				std::strcpy(_inputNameBuffer, e.defaultFileName.c_str());
				_creatingExtension = e.defaultExtension;
			});

			_fileRemoveRequestSID = GESA::Event::EventBus::subscribe<Event::FileRemoveRequestEvent>( [this](const Event::FileRemoveRequestEvent& e) {
				removeFile();
			});

			_fileRenameRequestSID = GESA::Event::EventBus::subscribe<Event::FileRenameRequestEvent>( [this](const Event::FileRenameRequestEvent& e) {
				_renaming = true;
				std::strcpy(_inputNameBuffer, "newName");
			});

		}

		void FileExplorerPanel::onDraw()
		{
			//This panel is divided in 3 parts, the toolbar, the previous view AND the actual view

			ImGui::Begin("File Explorer");

			drawCreateField();
			drawToolBar();
			drawPreviousDirectory();
			if (_previousFolder != "") ImGui::SameLine();
			drawActualDirectory();

			ImGui::End();
		}

		void FileExplorerPanel::onDestroy()
		{
			GESA::Event::EventBus::unsubscribe<Event::FileCreateRequestEvent>(_fileCreateRequestSID);
			GESA::Event::EventBus::unsubscribe<Event::FileRemoveRequestEvent>(_fileRemoveRequestSID);
			GESA::Event::EventBus::unsubscribe<Event::FileRenameRequestEvent>(_fileRenameRequestSID);
		}

		void FileExplorerPanel::drawToolBar()
		{
			ImGui::BeginChild("FileToolBar", ImVec2(0, ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().WindowPadding.y * 2), ImGuiChildFlags_Borders);

			//We draw the Back button
			bool backable = canGoBack();

			if (!backable)
			{
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.1f, 0.1f, 0.1f, 0.5f));
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.1f, 0.1f, 0.1f, 0.5f));
				ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.1f, 0.1f, 0.1f, 0.5f));
			}

			if (ImGui::Button("<- Back"))
			{
				if (backable)
				{
					//Go back
					goToDir(_actualFolder.parent_path());
				}
			}

			if (!backable)
			{
				ImGui::PopStyleColor(3);
			}

			ImGui::SameLine();

			// We draw the zoom controls
			if (ImGui::Button("-"))
			{
				_zoom -= 0.25f;
				if (_zoom < 0.5f)
				{
					_zoom = 0.5f;
				}
			}

			ImGui::SameLine();

			ImGui::Text("%d%%", (int)(_zoom * 100.0f));

			ImGui::SameLine();

			if (ImGui::Button("+"))
			{
				_zoom += 0.25f;
				if (_zoom > 4.0f)
				{
					_zoom = 4.0f;
				}
			}

			ImGui::EndChild();
		}

		void FileExplorerPanel::drawActualDirectory()
		{
			ImGui::BeginChild("##ActualDirectory", _actualChildSize, ImGuiChildFlags_Borders);

			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.3f, 0.3f, 0.5f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.2f, 0.2f, 0.2f, 0.7f));

			ImVec2 finalIconSize = ImVec2(_actualChildIconSize.x * _zoom, _actualChildIconSize.y * _zoom);
			float entryWidth = finalIconSize.x + ImGui::GetStyle().FramePadding.x * 2 + ImGui::GetStyle().ItemSpacing.x;
			float availableWidth = ImGui::GetContentRegionAvail().x;

			int columns = (int)(availableWidth / entryWidth);
			if (columns < 1) columns = 1;

			//We create the table for actual dir
			if (ImGui::BeginTable("##actualTable", columns))
			{
				std::filesystem::directory_iterator dIt(_actualFolder);

				uint64_t element = 0;

				for (const std::filesystem::directory_entry& entry : dIt)
				{
					//we move through rows
					if (element % columns == 0)
					{
						ImGui::TableNextRow();
					}

					ImGui::TableNextColumn();

					element++;

					drawActualElement(entry.path(),finalIconSize);
				}

				ImGui::EndTable();
			}

			ImGui::PopStyleColor(3);

			if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows))
			{
				_actualSelectedPath = "";
			}

			//We control the menu appearing, if we right click we check if deselected then open menu, if not consume the deselection
			if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows))
			{
				if (_actualSelectedPath.empty())
				{
					ImGui::OpenPopup("##FileExplorerOptionsMenu");
				}
				else
				{	
					//if the popup is open just close it, if NOT reset the actual path
					if (!ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId))
					{
						_actualSelectedPath = "";
					}
				}

			}

			if (ImGui::BeginPopup("##FileExplorerOptionsMenu"))
			{
				drawFileExplorerMenuOptions();
				ImGui::EndPopup();
			}

			
			//finally, we draw a rect to perform in folder actions
			ImVec2 remaining = ImGui::GetContentRegionAvail();
			if (remaining.x > 0 && remaining.y > 0)
			{
				ImVec2 start = ImGui::GetCursorScreenPos();
				ImGui::InvisibleButton("##emptyspace", remaining);

				if (ImGui::BeginDragDropTarget())
				{
					ImGui::GetWindowDrawList()->AddRectFilled(start, ImVec2(start.x + remaining.x, start.y + remaining.y),IM_COL32(100, 150, 255, 60));
					ImGui::GetWindowDrawList()->AddRect(start, ImVec2(start.x + remaining.x, start.y + remaining.y),IM_COL32(100, 150, 255, 200), 0.0f, 0, 2.0f);

					if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("FILE_PATH"))
					{
						moveFile(_actualFolder);
					}

					ImGui::EndDragDropTarget();
				}
			}

			ImGui::EndChild();
		}

		void FileExplorerPanel::drawActualElement(const std::filesystem::path& filePath,ImVec2 finalIconSize)
		{
			ImGui::PushID(filePath.string().c_str());

			ImGui::BeginGroup();

			//foreach entry we check if is a directory or file
			//but first mark if is selected
			bool selected = false;
			if (_actualSelectedPath == filePath)
			{
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.4f, 0.7f, 0.5f));
				selected = true;
			}

			bool dir = false;
			if (std::filesystem::is_directory(filePath))
			{
				unsigned int folderIcon = _folderIcon;
				if (ImGui::ImageButton("##folderButton", folderIcon, finalIconSize))
				{
					//selected
					_actualSelectedPath = filePath;
				}

				dir = true;

				//if its a dir we can drop
				if (ImGui::BeginDragDropTarget())
				{
					if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("FILE_PATH"))
					{
						const char* droppedPath = (const char*)payload->Data;
						//move here 
						moveFile(filePath);
					}

					ImGui::EndDragDropTarget();
				}
			}
			else
			{
				unsigned int fileIcon = getFileIconForName(filePath.extension().string());
				if (ImGui::ImageButton("##fileButton", fileIcon, finalIconSize))
				{
					//selected
					_actualSelectedPath = filePath;
				}

			}

			if (ImGui::BeginDragDropSource())
			{
				_movingPath = filePath;
				ImGui::SetDragDropPayload("FILE_PATH", _movingPath.filename().string().c_str(), _movingPath.filename().string().size());
				unsigned int icon = dir ? _folderIcon : getFileIconForName(filePath.extension().string());
				ImGui::ImageButton("##dragDropButton", icon, _actualChildIconSize);
				ImGui::SameLine();
				ImGui::Text("Move: %s", _movingPath.filename().string().c_str());

				ImGui::EndDragDropSource();
			}

			if (ImGui::IsItemHovered())
			{
				ImGui::SetTooltip("%s", filePath.filename().string().c_str());
				if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
				{
					if (dir)
					{
						goToDir(filePath);
					}
					else
					{
						openFile(filePath);
					}
				}

				if (ImGui::IsMouseClicked(ImGuiMouseButton_Right))
				{
					_actualSelectedPath = filePath;
					ImGui::OpenPopup("##FileOptionsMenu");
				}
			}

			if (selected)
			{
				ImGui::PopStyleColor(1);
			}

			//if we are renaming the text is swapped by an input text

			//We draw the text (truncated if too long)
			float columnWidth = finalIconSize.x + ImGui::GetStyle().FramePadding.x * 2;

			if (_renaming && filePath == _actualSelectedPath)
			{
				ImGui::SetNextItemWidth(columnWidth);

				if (ImGui::IsWindowAppearing())
				{
					ImGui::SetKeyboardFocusHere();
				}

				if (ImGui::InputText("##rename", _inputNameBuffer, sizeof(_inputNameBuffer), ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll))
				{
					renameFile();
					_renaming = false;
				}

				if (ImGui::IsKeyPressed(ImGuiKey_Escape))
				{
					_renaming = false;
				}

			}
			else
			{
				std::string name = truncateText(filePath.filename().string(), columnWidth);

				float textWidth = ImGui::CalcTextSize(name.c_str()).x;

				if (textWidth < columnWidth)
				{
					ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (columnWidth - textWidth) * 0.5f);
				}

				ImGui::Text("%s", name.c_str());
			}


			ImGui::EndGroup();

			if (ImGui::BeginPopup("##FileOptionsMenu"))
			{
				drawFileOptions();
				ImGui::EndPopup();
			}

			ImGui::PopID();


		}

		void FileExplorerPanel::drawPreviousDirectory()
		{
			//if we are int the root return (no back)
			if (_previousFolder == "") return;

			//here we will draw ONLY the directories (as this serves to move to toher folders, not to operate)
			std::filesystem::directory_iterator dIt(_previousFolder);

			ImGui::BeginChild("##PreviousDirectory", _previousChildSize);

			if (ImGui::BeginTable("##PreviousDirectoryTable", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable))
			{

				ImGui::TableSetupColumn("Icon", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize, _previousChildIconSize.x * 1.2f);
				ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);

				//foreach DIR we draw a row
				for (std::filesystem::directory_entry entry : dIt)
				{
					if (entry.is_directory())
					{
						ImGui::TableNextRow();
						ImGui::TableNextColumn();
						ImGui::Image(_folderIcon, _previousChildIconSize);
						ImGui::TableNextColumn();

						float w = ImGui::GetContentRegionAvail().x;
						float h = ImGui::GetTextLineHeightWithSpacing(); 

						ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0, 0, 0, 0));  
						ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.5f, 0.8f, 0.4f)); 
						ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.3f, 0.5f, 0.8f, 0.7f));  

						ImGui::Button(truncateText(entry.path().filename().string(), w).c_str(), ImVec2(w, h));

						ImGui::PopStyleColor(3);

						if (ImGui::IsItemHovered())
						{
							ImGui::SetTooltip(entry.path().filename().string().c_str());
						}

						//if its a dir we can drop
						if (ImGui::BeginDragDropTarget())
						{
							if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("FILE_PATH"))
							{
								const char* droppedPath = (const char*)payload->Data;
								//move here 
								moveFile(entry.path());
							}

							ImGui::EndDragDropTarget();
						}

					}
				}

				ImGui::EndTable();
			}

			//finally, we draw a rect to perform in folder actions
			ImVec2 remaining = ImGui::GetContentRegionAvail();
			if (remaining.x > 0 && remaining.y > 0)
			{
				ImVec2 start = ImGui::GetCursorScreenPos();
				ImGui::InvisibleButton("##emptyspace", remaining);

				if (ImGui::BeginDragDropTarget())
				{
					ImGui::GetWindowDrawList()->AddRectFilled(start, ImVec2(start.x + remaining.x, start.y + remaining.y),IM_COL32(100, 150, 255, 60));
					ImGui::GetWindowDrawList()->AddRect(start, ImVec2(start.x + remaining.x, start.y + remaining.y),IM_COL32(100, 150, 255, 200), 0.0f, 0, 2.0f);

					if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("FILE_PATH"))
					{
						moveFile(_previousFolder);
					}

					ImGui::EndDragDropTarget();
				}
			}

			ImGui::EndChild();
		}

		void FileExplorerPanel::drawPreviousIcon(std::string& path)
		{

		}

		//draws the explorer options
		void FileExplorerPanel::drawFileExplorerMenuOptions()
		{
			MenuNode<>* actual = &MenuRegistry<FileExplorerPanel::ExplorerMenu>::getRoot();		
			for (MenuNode<>& child : actual->children)
			{
				drawSubMenu(&child);
			}
		}

		void FileExplorerPanel::drawFileOptions()
		{
			MenuNode<>* actual = &MenuRegistry<FileExplorerPanel::FileMenu>::getRoot();		
			for (MenuNode<>& child : actual->children)
			{
				drawSubMenu(&child);
			}
		}

		void FileExplorerPanel::drawSubMenu(MenuNode<>* node)
		{
			if (node->isLeaf)
			{
				if (ImGui::MenuItem(node->label.c_str()))
				{
					node->callback();
				}
				return;
			}

			if (ImGui::BeginMenu(node->label.c_str()))
			{
				for (MenuNode<>& child : node->children)
				{
					drawSubMenu(&child);
				}
				ImGui::EndMenu();
			}
		}

		//draws the field to create new files
		void FileExplorerPanel::drawCreateField()
		{
			if (!_creating) return;

			ImGui::OpenPopup("##CreatePopup");

			if (ImGui::BeginPopupModal("##CreatePopup", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
			{
				ImGui::Text("Create");

				//sets the focus ONLY the first frame to avoid button collision
				if (ImGui::IsWindowAppearing())
				{
					ImGui::SetKeyboardFocusHere();
				}

				ImGui::InputText("##CreateInput", _inputNameBuffer, sizeof(_inputNameBuffer), ImGuiInputTextFlags_EnterReturnsTrue);
				ImGui::SameLine();
				ImGui::TextDisabled("%s", _creatingExtension.c_str());

				float totalWidth = ImGui::GetContentRegionAvail().x;
				float buttonWidth = 80.0f;
				float spacing = ImGui::GetStyle().ItemSpacing.x;
				float startX = (totalWidth - (buttonWidth * 2 + spacing)) * 0.5f;

				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + startX);

				if (ImGui::Button("OK", ImVec2(buttonWidth, 0)))
				{
					_creating = false;
					createFile();
					ImGui::CloseCurrentPopup();
				}

				ImGui::SameLine();

				if (ImGui::Button("Cancel", ImVec2(buttonWidth, 0)))
				{
					_creating = false;
					ImGui::CloseCurrentPopup();
				}

				ImGui::EndPopup();
			}
		}

		//action
		void FileExplorerPanel::goToDir(const std::filesystem::path& newPath)
		{
			//move to the newpath and update the previous path
			_previousFolder = _actualFolder;
			_actualFolder = newPath;

			_actualSelectedPath = "";
		}

		void FileExplorerPanel::openFile(const std::filesystem::path& filePath)
		{
			std::string fileExtension = filePath.extension().string();

			//if its a scene call an open event with the local path
			if (fileExtension == ".scene")
			{
				std::filesystem::path rPath = std::filesystem::relative(filePath, _project->getProjectPath());
				GESA::Event::EventBus::publish<Event::SceneOpenedEvent>({rPath.generic_string()});
				return;
			}

			#ifdef _WIN32
				system(("start \"\" \"" + filePath.string() + "\"").c_str());
			#elif __linux__
				system(("xdg-open \"" + filePath.string() + "\"").c_str());
			#elif __APPLE__
				system(("open \"" + filePath.string() + "\"").c_str());
			#endif

		}

		void FileExplorerPanel::createFile()
		{
			std::filesystem::path fileCreateWholePath = _actualFolder / std::filesystem::path(_inputNameBuffer + _creatingExtension);

			//if file or folder already exists
			if (std::filesystem::exists(fileCreateWholePath))
			{
				GESA_ERROR("FileExplorerPanel::createFile - File already exists: " << fileCreateWholePath.filename().string());
				return;
			}

			//if its a dir create it
			if (_creatingExtension.empty())
			{
				if (!std::filesystem::create_directory(_actualFolder / _inputNameBuffer))
				{
					GESA_ERROR("FileExplorerPanel::createFile - Could not create file with name " << fileCreateWholePath.filename());
				}

				return;
			}

			std::string fileExtension = fileCreateWholePath.extension().string();

			//if its a scene call the event, the manager will handle all the necessary logic, if its created it will be updated
			if (fileExtension == ".scene")
			{
				std::filesystem::path relativeDirPath = std::filesystem::relative(fileCreateWholePath.parent_path(), _project->getProjectPath());
				std::string relativeStr = (relativeDirPath == ".") ? "" : relativeDirPath.generic_string();
				GESA::Event::EventBus::publish<Event::SceneCreateRequestEvent>({relativeStr,_inputNameBuffer});
				return;
			}

			//if its a component, .comp is a virtual extension only used by the file explorer panel, in the system will be .h a .cpp 
			if (fileExtension == ".comp")
			{
				std::filesystem::path templateDir = "resources/templates/TemplateFiles/";
				std::string name = _inputNameBuffer;

				copyTemplateAndReplace(templateDir / "TemplateComponent.h", _actualFolder / (name + ".h"), "$ComponentName", name);

				copyTemplateAndReplace(templateDir / "TemplateComponent.cpp", _actualFolder / (name + ".cpp"), "$ComponentName", name);

				return;
			}

			//default
			std::ofstream file(fileCreateWholePath);
		}

		void FileExplorerPanel::removeFile()
		{
			if (!std::filesystem::exists(_actualSelectedPath)) return;

			if (_actualFolder != _actualSelectedPath.parent_path())
			{
				GESA_ERROR("Trying to delete a file which is not in the actual folder");
				return;
			}

			if (std::filesystem::is_directory(_actualSelectedPath))
			{
				for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(_actualSelectedPath))
				{
					if (entry.path().extension().string() == ".scene")
					{
						std::filesystem::path rPath = std::filesystem::relative(entry.path(), _project->getProjectPath());
						GESA::Event::EventBus::publish<Event::SceneDeletedEvent>({rPath.generic_string()});
					}
				}

				std::filesystem::remove_all(_actualSelectedPath);
			}
			else
			{
				if (_actualSelectedPath.extension().string() == ".scene")
				{
					std::filesystem::path rPath = std::filesystem::relative(_actualSelectedPath, _project->getProjectPath());
					GESA::Event::EventBus::publish<Event::SceneDeletedEvent>({rPath.generic_string()});
				}

				if (!std::filesystem::remove(_actualSelectedPath))
				{
					GESA_ERROR("Error deleting file: " << _actualSelectedPath.filename().string());
					return;
				}
			}

			_actualSelectedPath.clear();
		}

		void FileExplorerPanel::renameFile()
		{
			if (!std::filesystem::exists(_actualSelectedPath))
			{
				GESA_ERROR("Cannot rename, file does not exist");
				return;
			}

			std::filesystem::path newPath = _actualFolder / (_inputNameBuffer + _actualSelectedPath.extension().string());
			if (std::filesystem::exists(newPath))
			{
				GESA_ERROR("Cannot rename, file name already exists");
				return;
			}

			if (_actualSelectedPath.extension() == ".scene")
			{
				std::string sceneLocalPath = std::filesystem::relative(_actualSelectedPath, _project->getProjectPath()).generic_string();
				if (sceneLocalPath == ".") sceneLocalPath = "";
				GESA::Event::EventBus::publish<Editor::Event::SceneRenameRequestEvent>({sceneLocalPath, _inputNameBuffer});
			}
			else
			{
				if (std::filesystem::is_directory(_actualSelectedPath))
				{
					//if its a dir notify renaming of scene paths
					std::vector<std::string> oldScenePaths;
					for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(_actualSelectedPath))
					{
						if (entry.path().extension() == ".scene")
						{
							oldScenePaths.push_back(std::filesystem::relative(entry.path(), _project->getProjectPath()).generic_string());
						}
					}

					// rename the directory and calc the new paths
					std::filesystem::rename(_actualSelectedPath, newPath);

					std::string oldDirRel = std::filesystem::relative(_actualSelectedPath, _project->getProjectPath()).generic_string();
					std::string newDirRel = std::filesystem::relative(newPath, _project->getProjectPath()).generic_string();

					for (const std::string& oldScene : oldScenePaths)
					{
						std::string newScene = oldScene;
						newScene.replace(0, oldDirRel.size(), newDirRel);
						GESA::Event::EventBus::publish<GESA::Editor::Event::ScenePathChangeRequestEvent>({oldScene, newScene});
					}
				}
				else
				{
					std::filesystem::rename(_actualSelectedPath, newPath);
				}
			}

			std::strcpy(_inputNameBuffer, "");
		}

		//moves the drag drop file or folder to the destiny
		void FileExplorerPanel::moveFile(const std::filesystem::path& destiny)
		{
			int a = 1;
		}

		//helpers
		bool FileExplorerPanel::canGoBack()
		{
			return _actualFolder != _project->getProjectPath();
		}

		void FileExplorerPanel::copyTemplateAndReplace(const std::filesystem::path& templatePath,const std::filesystem::path& destPath,const std::string& placeholder,const std::string& replacement)
		{
			std::filesystem::copy_file(templatePath, destPath);

			std::ifstream in(destPath);
			std::string content((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
			in.close();

			size_t pos = 0;
			while ((pos = content.find(placeholder, pos)) != std::string::npos)
			{
				content.replace(pos, placeholder.length(), replacement);
				pos += replacement.length();
			}

			std::ofstream out(destPath);
			out << content;
		}

		//helper funciton that given a width and an original name gives the truncated version
		std::string FileExplorerPanel::truncateText(const std::string& name, float availiableWidth)
		{
			if (name.size() <= 0) return "";

			float totalWidth = ImGui::CalcTextSize(name.c_str(),name.c_str() + name.size() * sizeof(char)).x;

			if (totalWidth <= availiableWidth)
			{
				return std::string(name);
			}

			std::string shortenedName = "";

			//we can only put X first, 3 dots, X last
			float charWidth =  ImGui::CalcTextSize(name.c_str(),name.c_str() + 1 * sizeof(char)).x;

			int amountChars = availiableWidth / charWidth;

			if (amountChars <= 3)
			{
				return std::string(amountChars, '.');
			}

			int firstChars = amountChars / 2;
			int middle = 3;
			int last = amountChars - firstChars - middle;

			shortenedName.append(name.substr(0, firstChars)).append(std::string(middle,'.')).append(name.substr(name.size() - last, last));

			return shortenedName;
		}

		unsigned int FileExplorerPanel::getFileIconForName(const std::string& extension)
		{
			if (extension == ".scene") return _sceneIcon;
			if (extension == ".cpp" || extension == ".c") return _sourceIcon;
			if (extension == ".h" || extension == ".hpp") return _headerIcon;
			return _fileIcon;
		}

		//Options
		REGISTER_FILE_EXPLORER_CREATE_OPTION("File/Create/Data/Scene", "newScene", ".scene");
		REGISTER_FILE_EXPLORER_CREATE_OPTION("File/Create/File/Code/Header File", "newHeader", ".h");
		REGISTER_FILE_EXPLORER_CREATE_OPTION("File/Create/File/Code/Source File", "newSource", ".cpp");
		REGISTER_FILE_EXPLORER_CREATE_OPTION("File/Create/File/Code/Component", "newComponent", ".comp");
		REGISTER_FILE_EXPLORER_CREATE_OPTION("File/Create/Folder", "newFolder", "");

		REGISTER_FILE_ACTION("Delete", []() {
			GESA::Event::EventBus::publish<GESA::Editor::Event::FileRemoveRequestEvent>({});
		});

		REGISTER_FILE_ACTION("Rename", []() {
			GESA::Event::EventBus::publish<GESA::Editor::Event::FileRenameRequestEvent>({});
		});
	}
}