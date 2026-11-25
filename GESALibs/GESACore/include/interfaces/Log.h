#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <sstream>

namespace GESA
{
    namespace Logging
    {
        enum class LogLevel
        {
            VERBOSE,
            INFO,
            WARN,
            ERR,
            NONE
        };

        struct LogEntry
        {
            std::string message;
            LogLevel level;
        };

        #define MAX_LOG_SIZE 10000

        class Log
        {
            public:

                static const char* levelToString(LogLevel level)
                {
                    switch (level)
                    {
                        case LogLevel::VERBOSE: return "verbose";
                        case LogLevel::INFO: return "info";
                        case LogLevel::WARN: return "warn";
                        case LogLevel::ERR: return "error";
                        default: return "???";
                    }
                }

                static LogLevel stringToLevel(const std::string& levelS)
                {
                    if (levelS == "verbose") return LogLevel::VERBOSE;
			        if (levelS == "info") return LogLevel::INFO;
			        if (levelS == "warn") return LogLevel::WARN;
			        return LogLevel::ERR;
                }

                static void setLevel(LogLevel level)
                { 
                    _level = level;
                }

                static LogLevel getLevel() 
                { 
                    return _level; 
                }

                // read-only access
                static const LogEntry* getLogsEntries()
                {
                    return _logs;
                }

                static size_t getLogCount()
                {
                    return _count;
                }

                // append only
                static void addEntry(LogLevel level, const std::string& msg)
                {
                    if (_count < MAX_LOG_SIZE)
                    {
                        _logs[_count].level = level;
                        _logs[_count].message = msg;
                        _count++;
                    }
                }

            private:
                friend class Engine;
                static inline LogLevel _level = LogLevel::INFO;
                static inline size_t _count = 0;
                static inline LogEntry _logs[MAX_LOG_SIZE] = {};
        };
    }
}

#define GESA_VERBOSE(msg) do { \
    if (GESA::Logging::Log::getLevel() <= GESA::Logging::LogLevel::VERBOSE) { \
        std::ostringstream ss; ss << msg; \
        std::cout << "[GESA VERBOSE] " << ss.str() << std::endl; \
        GESA::Logging::Log::addEntry(GESA::Logging::LogLevel::VERBOSE, ss.str()); \
    } \
} while(0)

#define GESA_LOG(msg) do { \
    if (GESA::Logging::Log::getLevel() <= GESA::Logging::LogLevel::INFO) { \
        std::ostringstream ss; ss << msg; \
        std::cout << "[GESA] " << ss.str() << std::endl; \
        GESA::Logging::Log::addEntry(GESA::Logging::LogLevel::INFO, ss.str()); \
    } \
} while(0)

#define GESA_WARNING(msg) do { \
    if (GESA::Logging::Log::getLevel() <= GESA::Logging::LogLevel::WARN) { \
        std::ostringstream ss; ss << msg; \
        std::cout << "[GESA WARN] " << ss.str() << std::endl; \
        GESA::Logging::Log::addEntry(GESA::Logging::LogLevel::WARN, ss.str()); \
    } \
} while(0)

#define GESA_ERROR(msg) do { \
    if (GESA::Logging::Log::getLevel() <= GESA::Logging::LogLevel::ERR) { \
        std::ostringstream ss; ss << msg; \
        std::cerr << "[GESA ERROR] " << ss.str() << std::endl; \
        GESA::Logging::Log::addEntry(GESA::Logging::LogLevel::ERR, ss.str()); \
    } \
} while(0)