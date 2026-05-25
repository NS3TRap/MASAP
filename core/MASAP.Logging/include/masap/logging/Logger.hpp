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
        std::filesystem::path logDirectory;
        std::ofstream logFile;
        std::string currentDate;
        size_t retentionDays;

        std::mutex mutex;

    private:
        Logger(const std::string& directory, size_t retention = 7);

        ~Logger();

    public:
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

        static Logger& getInstance(const std::string& directory = "logs", size_t retention = 7) {
            static Logger instance(directory, retention);
            return instance;
        }
    private:
        std::string getCurrentDate();
        std::string getCurrentTimestamp();

        void openLogFile();
        void cleanupOldLogs();

        const char* levelToString(LogLevel level);

#ifdef _WIN32
        WORD levelToColor(LogLevel level);
#endif

        void rotateIfNeeded();

        void log(LogLevel level, const std::string& message);

    public:
        void Info(const std::string& message);
        void Warning(const std::string& message);
        void Error(const std::string& message);
        void Debug(const std::string& message);
    };
}