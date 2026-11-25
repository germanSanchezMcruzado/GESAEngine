#pragma once
#include<imgui.h>

#include "Panels/LogPanel.h"

#include "interfaces/Log.h"


namespace GESA
{
	namespace Editor
	{
		LogPanel::LogPanel()
		{

		}

		void LogPanel::onInit()
		{

		}

		void LogPanel::onDraw()
		{
			ImGui::Begin("Log");

			drawLoggingTable();

			ImGui::End();
		}

		void LogPanel::onDestroy()
		{

		}

		void LogPanel::drawLoggingTable()
		{
			ImGui::BeginChild("##LogTable", ImVec2(0, 0), ImGuiChildFlags_Borders);

			size_t logSize = Logging::Log::getLogCount();
			const Logging::LogEntry* logEntries = Logging::Log::getLogsEntries();

			// Calculate the width needed for the longest message
			float maxMsgWidth = 200.0f;
			for (size_t i = 0; i < logSize; i++)
			{
				float w = ImGui::CalcTextSize(logEntries[i].message.c_str()).x;
				if (w > maxMsgWidth)
				{
					maxMsgWidth = w;
				}
			}

			if (ImGui::BeginTable("##LoggingTable", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollX))
			{
				ImGui::TableSetupColumn("Log", ImGuiTableColumnFlags_WidthFixed, maxMsgWidth + 16.0f);
				ImGui::TableSetupColumn("Level", ImGuiTableColumnFlags_WidthFixed, 80.0f);
				ImGui::TableHeadersRow();

				for (size_t i = 0; i < logSize; i++)
				{
					ImVec4 color;
					const char* levelStr = Logging::Log::levelToString(logEntries[i].level);

					switch (logEntries[i].level)
					{
						case Logging::LogLevel::VERBOSE:
							color = ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
						break;
						case Logging::LogLevel::INFO:
							color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
						break;
						case Logging::LogLevel::WARN:
							color = ImVec4(1.0f, 0.8f, 0.0f, 1.0f);
						break;
						case Logging::LogLevel::ERR:
							color = ImVec4(1.0f, 0.2f, 0.2f, 1.0f);
						break;
						default:
							color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
						break;
					}

					ImGui::TableNextRow();
					ImGui::TableNextColumn();
					ImGui::TextColored(color, "%s", logEntries[i].message.c_str());

					ImGui::TableNextColumn();
					ImGui::TextColored(color, "%s", levelStr);
				}

				ImGui::EndTable();
			}

			ImGui::EndChild();
		}
	}
}