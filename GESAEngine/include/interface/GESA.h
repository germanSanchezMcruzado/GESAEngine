#pragma once
#include <string>

namespace GESA
{
	bool init(const std::string& configAbsoluteFile,const std::string& executionMode);
	bool run();
	void shutdown();
}