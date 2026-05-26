#pragma once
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

namespace masap::logging::logger
{
    enum class LogLevel
    {
        INFO,
        WARNING,
        ERR,
        DEBUG
    };

    class Logger
    {
    private:
        _STD filesystem::path logDirectory;
        _STD ofstream logFile;
        _STD string currentDate;
        size_t retentionDays;

        _STD mutex mutex;

    private:
        Logger(const _STD string& directory, size_t retention = 7);

        ~Logger();

    public:
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

        static Logger& getInstance(const _STD string& directory = "logs", size_t retention = 7) {
            static Logger instance(directory, retention);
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

        void log(LogLevel level, const _STD string& message);

    public:
        void Info(const _STD string& message);
        void Warning(const _STD string& message);
        void Error(const _STD string& message);
        void Debug(const _STD string& message);
    };
}