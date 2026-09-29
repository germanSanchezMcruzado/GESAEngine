#pragma once
#include <iostream>

namespace GESA
{
    namespace Logging
    {
        enum class LogLevel
        {
            VERBOSE,
            INFO,
            WARN,
            ERROR,
            NONE
        };

        class Log
        {
            public:
                static void setLevel(LogLevel level) { _level = level; }
                static LogLevel getLevel() { return _level; }

            private:
                friend class Engine;
                static inline LogLevel _level = LogLevel::INFO;
        };
    }
}

#define GESA_VERBOSE(msg) if (GESA::Logging::Log::getLevel() <= GESA::Logging::LogLevel::VERBOSE) std::cout << "[GESA VERBOSE] " << msg << std::endl
#define GESA_LOG(msg) if (GESA::Logging::Log::getLevel() <= GESA::Logging::LogLevel::INFO) std::cout << "[GESA] " << msg << std::endl
#define GESA_WARNING(msg) if (GESA::Logging::Log::getLevel() <= GESA::Logging::LogLevel::WARN) std::cout << "[GESA WARN] " << msg << std::endl
#define GESA_ERROR(msg) if (GESA::Logging::Log::getLevel() <= GESA::Logging::LogLevel::ERROR) std::cerr << "[GESA ERROR] " << msg << std::endl