#pragma once
#include <string>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <iostream>
#include <algorithm>
#include <cctype>

namespace masap::config
{
    struct Config
    {
        // logger
        _STD string logPath = "../logs";
        int logLevel = 7;
		size_t logCount = 5;
		// api server
        size_t apiPort = 18080;
        bool multithreaded = true;
        _STD string dbDriver = "ODBC Driver 17 for SQL Server";
        _STD string dbServer = "localhost";
        _STD string dbName = "testGlobal";
        _STD string dbTrusted = "Yes";

        // Дополнительные параметры для гибкости
        _STD unordered_map<_STD string, _STD string> extraParams;

        // Методы для безопасного доступа к параметрам
        _STD string getString(const _STD string& key, const _STD string& defaultValue = "") const;
        int getInt(const _STD string& key, int defaultValue = 0) const;
        bool getBool(const _STD string& key, bool defaultValue = false) const;
        _STD string getDbConnectionString() const;
        // Методы для установки параметров
        void setString(const _STD string& key, const _STD string& value);
        void setInt(const _STD string& key, int value);
        void setBool(const _STD string& key, bool value);
    };

    class ConfigManager
    {
    public:
        static Config& get();

        static bool load(const _STD string& path);
        static bool save(const _STD string& path);

    private:
        static inline Config config;
    };
}