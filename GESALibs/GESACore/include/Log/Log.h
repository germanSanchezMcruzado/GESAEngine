#pragma once
#include <iostream>

namespace GESA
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

#define GESA_VERBOSE(msg) if (GESA::Log::getLevel() <= GESA::LogLevel::VERBOSE) std::cout << "[GESA VERBOSE] " << msg << std::endl
#define GESA_LOG(msg) if (GESA::Log::getLevel() <= GESA::LogLevel::INFO) std::cout << "[GESA] " << msg << std::endl
#define GESA_WARN(msg) if (GESA::Log::getLevel() <= GESA::LogLevel::WARN) std::cout << "[GESA WARN] " << msg << std::endl
#define GESA_ERROR(msg) if (GESA::Log::getLevel() <= GESA::LogLevel::ERROR) std::cerr << "[GESA ERROR] " << msg << std::endl