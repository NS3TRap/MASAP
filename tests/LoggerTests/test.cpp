#include "gtest/gtest.h"

#include <masap/logging/Logger.hpp>

#include <filesystem>
#include <fstream>
#include <string>

using namespace masap::logging::logger;
namespace fs = _STD filesystem;

class LoggerTests : public ::testing::Test
{
protected:
    const _STD string logDir = "test_logs";

    void SetUp() override
    {
        fs::create_directories(logDir);
    }

    _STD string getCurrentDateFile()
    {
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

        return logDir + "/" + oss.str() + ".log";
    }
};

TEST_F(LoggerTests, LoggerCreatesLogDirectory)
{
    auto& logger =
        masap::logging::logger::Logger::getInstance(
            logDir,
            7);

    EXPECT_TRUE(fs::exists(logDir));
}

TEST_F(LoggerTests, LoggerCreatesLogFile)
{
    auto& logger =
        masap::logging::logger::Logger::getInstance(
            logDir,
            7);

    logger.Info("Test message");

    _STD string logFile = getCurrentDateFile();

    EXPECT_TRUE(fs::exists(logFile));
}

TEST_F(LoggerTests, LoggerWritesInfoMessage)
{
    auto& logger =
        masap::logging::logger::Logger::getInstance(
            logDir,
            7);

    logger.Info("Info test");

    _STD ifstream file(getCurrentDateFile());

    ASSERT_TRUE(file.is_open());

    _STD stringstream buffer;
    buffer << file.rdbuf();

    _STD string content = buffer.str();

    EXPECT_TRUE(
        content.find("[INFO]") != _STD string::npos);

    EXPECT_TRUE(
        content.find("Info test") != _STD string::npos);
}

TEST_F(LoggerTests, LoggerWritesWarningMessage)
{
    auto& logger =
        masap::logging::logger::Logger::getInstance(
            logDir,
            7);

    logger.Warning("Warning test");

    _STD ifstream file(getCurrentDateFile());

    ASSERT_TRUE(file.is_open());

    _STD stringstream buffer;
    buffer << file.rdbuf();

    _STD string content = buffer.str();

    EXPECT_TRUE(
        content.find("[WARNING]") != _STD string::npos);

    EXPECT_TRUE(
        content.find("Warning test") != _STD string::npos);
}

TEST_F(LoggerTests, LoggerWritesErrorMessage)
{
    auto& logger =
        masap::logging::logger::Logger::getInstance(
            logDir,
            7);

    logger.Error("Error test");

    _STD ifstream file(getCurrentDateFile());

    ASSERT_TRUE(file.is_open());

    _STD stringstream buffer;
    buffer << file.rdbuf();

    _STD string content = buffer.str();

    EXPECT_TRUE(
        content.find("[ERROR]") != _STD string::npos);

    EXPECT_TRUE(
        content.find("Error test") != _STD string::npos);
}

TEST_F(LoggerTests, LoggerWritesDebugMessage)
{
    auto& logger =
        masap::logging::logger::Logger::getInstance(
            logDir,
            7);

    logger.Debug("Debug test");

    _STD ifstream file(getCurrentDateFile());

    ASSERT_TRUE(file.is_open());

    _STD stringstream buffer;
    buffer << file.rdbuf();

    _STD string content = buffer.str();

    EXPECT_TRUE(
        content.find("[DEBUG]") != _STD string::npos);

    EXPECT_TRUE(
        content.find("Debug test") != _STD string::npos);
}

TEST_F(LoggerTests, LoggerSingletonReturnsSameInstance)
{
    auto& logger1 =
        masap::logging::logger::Logger::getInstance(
            logDir,
            7);

    auto& logger2 =
        masap::logging::logger::Logger::getInstance(
            "another_logs",
            30);

    EXPECT_EQ(&logger1, &logger2);
}