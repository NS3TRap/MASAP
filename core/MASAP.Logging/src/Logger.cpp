#include <masap/logging/Logger.hpp>

namespace masap::logging::logger {

    Logger::Logger(Config& cfg) : config(cfg){
        logDirectory = cfg.getString("logPath", "../../logs");
        logLevel = static_cast<LogLevel>(cfg.getInt("logLevel", 7));
        retentionDays = cfg.getInt("logCount", 5);

        try {
            if (!_STD filesystem::exists(logDirectory)) {
                _STD filesystem::create_directories(logDirectory);
            }
        }
        catch (const _STD filesystem::filesystem_error& e) {
            _STD cerr << "Failed to create log directory: " << e.what() << _STD endl;
            logDirectory = ".";
        }

        cleanupOldLogs();
        openLogFile();
    }

    Logger::~Logger() {
        if (logFile.is_open())
        {
            logFile.close();
        }
    }

    _STD string Logger::getCurrentDate() {
        auto now = _STD chrono::system_clock::now();
        auto time = _STD chrono::system_clock::to_time_t(now);

        _STD tm localTime{};

#ifdef _WIN32
        localtime_s(&localTime, &time);
#else
        localtime_r(&time, &localTime);
#endif

        _STD ostringstream oss;
        oss << _STD put_time(&localTime, "%d-%m-%Y");

        return oss.str();
    }

    _STD string Logger::getCurrentTimestamp() {
        auto now = _STD chrono::system_clock::now();
        auto time = _STD chrono::system_clock::to_time_t(now);

        _STD tm localTime{};

#ifdef _WIN32
        localtime_s(&localTime, &time);
#else
        localtime_r(&time, &localTime);
#endif

        _STD ostringstream oss;
        oss << _STD put_time(&localTime, "%H:%M:%S - %d:%m:%Y");

        return oss.str();
    }

    void Logger::openLogFile() {
        currentDate = getCurrentDate();

        _STD filesystem::path filePath =
            logDirectory / (currentDate + ".log");

        if (logFile.is_open())
        {
            logFile.close();
        }

        logFile.open(filePath, _STD ios::app);

        if (!logFile.is_open())
        {
            throw _STD runtime_error(
                "Failed to open log file: " + filePath.string());
        }
    }

    void Logger::cleanupOldLogs()
    {
        auto now =
            _STD filesystem::file_time_type::clock::now();

        for (const auto& entry :
            _STD filesystem::directory_iterator(logDirectory))
        {
            if (!entry.is_regular_file())
                continue;

            auto lastWrite =
                _STD filesystem::last_write_time(entry);

            auto age =
                now - lastWrite;

            auto days =
                _STD chrono::duration_cast<
                _STD chrono::hours>(age).count() / 24;

            if (days > retentionDays)
            {
                _STD filesystem::remove(entry.path());
            }
        }
    }

    const char* Logger::levelToString(LogLevel level)
    {
        switch (level)
        {
        case LogLevel::INFO:
            return "INFO";

        case LogLevel::WARNING:
            return "WARNING";

        case LogLevel::ERR:
            return "ERROR";

        case LogLevel::DEBUG:
            return "DEBUG";

        default:
            return "UNKNOWN";
        }
    }

#ifdef _WIN32
    WORD Logger::levelToColor(LogLevel level)
    {
        switch (level)
        {
        case LogLevel::INFO:
            return FOREGROUND_GREEN | FOREGROUND_INTENSITY;

        case LogLevel::WARNING:
            return FOREGROUND_RED |
                FOREGROUND_GREEN |
                FOREGROUND_INTENSITY;

        case LogLevel::ERR:
            return FOREGROUND_RED | FOREGROUND_INTENSITY;

        case LogLevel::DEBUG:
            return FOREGROUND_BLUE |
                FOREGROUND_GREEN |
                FOREGROUND_INTENSITY;

        default:
            return FOREGROUND_RED |
                FOREGROUND_GREEN |
                FOREGROUND_BLUE;
        }
    }
#endif

    void Logger::rotateIfNeeded()
    {
        _STD string nowDate = getCurrentDate();

        if (nowDate != currentDate)
        {
            openLogFile();
            cleanupOldLogs();
        }
    }

    bool Logger::shouldLog(LogLevel messageLevel) const {
        // Чем выше числовое значение, тем важнее уровень
        // Предполагаем порядок: DEBUG(0) < INFO(1) < WARNING(2) < ERROR(3)
        return static_cast<int>(messageLevel) >= static_cast<int>(logLevel);
    }

    void Logger::log(LogLevel level, const _STD string& message)
    {
        if (!shouldLog(level)) {
            return;
        }
        _STD lock_guard<_STD mutex> lock(mutex);

        rotateIfNeeded();

        _STD ostringstream logStream;

        logStream
            << "["
            << getCurrentTimestamp()
            << "] "
            << "["
            << levelToString(level)
            << "]"
            << " - "
            << message;

        _STD string finalMessage = logStream.str();

#ifdef _WIN32
        HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

        CONSOLE_SCREEN_BUFFER_INFO consoleInfo;
        GetConsoleScreenBufferInfo(hConsole, &consoleInfo);

        WORD defaultColor = consoleInfo.wAttributes;

        _STD cout << "["
            << getCurrentTimestamp()
            << "] ";

        SetConsoleTextAttribute(
            hConsole,
            levelToColor(level));

        _STD cout << "["
            << levelToString(level)
            << "]";

        SetConsoleTextAttribute(
            hConsole,
            defaultColor);

        _STD cout << " - "
            << message
            << _STD endl;
#else
        _STD cout << finalMessage << _STD endl;
#endif

        if (logFile.is_open())
        {
            logFile << finalMessage << _STD endl;
            logFile.flush();
        }
    }

    void Logger::Info(const _STD string& message)
    {
        log(LogLevel::INFO, message);
    }

    void Logger::Warning(const _STD string& message)
    {
        log(LogLevel::WARNING, message);
    }

    void Logger::Error(const _STD string& message)
    {
        log(LogLevel::ERR, message);
    }

    void Logger::Debug(const _STD string& message)
    {
        log(LogLevel::DEBUG, message);
    }

}