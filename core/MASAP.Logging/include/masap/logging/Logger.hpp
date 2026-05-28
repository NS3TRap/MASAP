#pragma once
#include <masap/core/ConfigManager.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <memory>

#ifdef _WIN32
#include <Windows.h>
#endif

using namespace masap::config;

namespace masap::logging::logger
{
    enum class LogLevel
    {
        DEBUG = 0,
        INFO = 1,
        WARNING = 2,
        ERR = 3
    };

    class Logger
    {
    private:
        _STD filesystem::path logDirectory;
        _STD ofstream logFile;
        _STD string currentDate;
        size_t retentionDays;
        LogLevel logLevel;

		Config& config;
        _STD mutex mutex;

    private:
        Logger(Config& cfg);

        ~Logger();

    public:
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

        static Logger& getInstance(Config& cfg) {
            static Logger instance(cfg);
            return instance;
        }
    private:
        _STD string getCurrentDate();
        _STD string getCurrentTimestamp();

        void openLogFile();
        void cleanupOldLogs();

        const char* levelToString(LogLevel level);

#ifdef _WIN32
        WORD levelToColor(LogLevel level);
#endif

        void rotateIfNeeded();
        bool shouldLog(LogLevel messageLevel) const;
        void log(LogLevel level, const _STD string& message);

    public:
        void Info(const _STD string& message);
        void Warning(const _STD string& message);
        void Error(const _STD string& message);
        void Debug(const _STD string& message);
    };
}