#include <masap/core/ConfigManager.hpp>

namespace masap::config
{
    Config& ConfigManager::get()
    {
        return config;
    }

    _STD string Config::getDbConnectionString() const
    {
        return
            "DRIVER={" + dbDriver + "};"
            "SERVER=" + dbServer + ";"
            "DATABASE=" + dbName + ";"
            "Trusted_Connection=" + dbTrusted + ";";
    }

    static _STD string trim(const _STD string& s)
    {
        size_t start = s.find_first_not_of(" \t\r\n");
        size_t end = s.find_last_not_of(" \t\r\n");
        return (start == _STD string::npos) ? "" : s.substr(start, end - start + 1);
    }
    static _STD string toLower(const _STD string& s) {
        _STD string result = s;
        _STD transform(result.begin(), result.end(), result.begin(),
            [](unsigned char c) { return _STD tolower(c); });
        return result;
    }

    // Реализация методов Config
    _STD string Config::getString(const _STD string& key, const _STD string& defaultValue) const {
        // Сначала проверяем специальные поля
        if (key == "logPath") return logPath;
        else if (key == "dbDriver") return dbDriver;
        else if (key == "dbServer") return dbServer;
        else if (key == "dbName") return dbName;
        else if (key == "dbTrusted") return dbTrusted;
        // Затем проверяем extraParams
        auto it = extraParams.find(key);
        if (it != extraParams.end()) {
            return it->second;
        }

        return defaultValue;
    }

    int Config::getInt(const _STD string& key, int defaultValue) const {
        // Проверяем специальные поля
        if (key == "logLevel") return logLevel;
        if (key == "logCount") return logCount;
        if (key == "apiPort") return apiPort;

        // Проверяем extraParams
        auto it = extraParams.find(key);
        if (it != extraParams.end()) {
            try {
                return _STD stoi(it->second);
            }
            catch (const _STD exception& e) {
                _STD cerr << "Failed to convert " << key << "=" << it->second
                    << " to int: " << e.what() << _STD endl;
                return defaultValue;
            }
        }

        return defaultValue;
    }

    bool Config::getBool(const _STD string& key, bool defaultValue) const {
        // Проверяем специальные поля
        if (key == "multithreaded") return multithreaded;

        // Проверяем extraParams
        auto it = extraParams.find(key);
        if (it != extraParams.end()) {
            _STD string value = toLower(trim(it->second));
            if (value == "true" || value == "1" || value == "yes" || value == "on") {
                return true;
            }
            if (value == "false" || value == "0" || value == "no" || value == "off") {
                return false;
            }
            return defaultValue;
        }

        return defaultValue;
    }

    void Config::setString(const _STD string& key, const _STD string& value) {
        // Обновляем специальные поля
        if (key == "logPath")
            logPath = value;
        else if (key == "dbDriver")
            dbDriver = value;
        else if (key == "dbServer")
            dbServer = value;
        else if (key == "dbName")
            dbName = value;
        else if (key == "dbTrusted")
            dbTrusted = value;
        else
            extraParams[key] = value;
    }

    void Config::setInt(const _STD string& key, int value) {
        if (key == "logLevel") {
            logLevel = value;
        }
        else if (key == "logCount") {
            logCount = value;
        }
        else if (key == "apiPort") {
            apiPort = value;
        }
        else {
            extraParams[key] = _STD to_string(value);
        }
    }

    void Config::setBool(const _STD string& key, bool value) {
        if (key == "multithreaded") {
            multithreaded = value;
        }
        else {
            extraParams[key] = value ? "true" : "false";
        }
    }

    bool ConfigManager::load(const _STD string& path)
    {
        _STD ifstream file(path);
        if (!file.is_open())
            return false;

        _STD string line;

        while (_STD getline(file, line))
        {
            line = trim(line);

            if (line.empty() || line[0] == '#')
                continue;

            size_t eq = line.find('=');
            if (eq == _STD string::npos)
                continue;

            _STD string key = trim(line.substr(0, eq));
            _STD string value = trim(line.substr(eq + 1));

            if (key == "logPath")
                config.logPath = value;
            else if (key == "logLevel")
                config.logLevel = _STD stoi(value);
            else if (key == "logCount")
                config.logCount = _STD stoi(value);
            else if (key == "apiPort")
                config.apiPort = _STD stoi(value);
            else if (key == "multithreaded")
                config.multithreaded = (value == "true" || value == "1");
            else if (key == "dbDriver")
                config.dbDriver = value;
            else if (key == "dbServer")
                config.dbServer = value;
            else if (key == "dbName")
                config.dbName = value;
            else if (key == "dbTrusted")
                config.dbTrusted = value;
        }

        return true;
    }

    bool ConfigManager::save(const _STD string& path)
    {
        _STD ofstream file(path);
        if (!file.is_open())
            return false;

        file << "logPath=" << config.logPath << "\n";
        file << "logLevel=" << config.logLevel << "\n";
        file << "logCount=" << config.logCount << "\n";
        file << "apiPort=" << config.apiPort << "\n";
        file << "multithreaded=" << (config.multithreaded ? "true" : "false") << "\n";

        file << "dbDriver=" << config.dbDriver << "\n";
        file << "dbServer=" << config.dbServer << "\n";
        file << "dbName=" << config.dbName << "\n";
        file << "dbTrusted=" << config.dbTrusted << "\n";
        return true;
    }
}