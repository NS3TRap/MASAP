#include <masap/core/ConfigManager.hpp>

namespace masap::config
{
    Config& ConfigManager::get()
    {
        return config;
    }

    static _STD string trim(const _STD string& s)
    {
        size_t start = s.find_first_not_of(" \t\r\n");
        size_t end = s.find_last_not_of(" \t\r\n");
        return (start == _STD string::npos) ? "" : s.substr(start, end - start + 1);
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

			else if (key == "mongoHost")
				config.mongoHost = value;

			else if (key == "mongoPort")
				config.mongoPort = _STD stoi(value);

            else if (key == "mongoDatabase")
                config.mongoDatabase = value;

            else if (key == "mongoCollection")
				config.mongoCollection = value;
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

        file << "mongoHost=" << config.mongoHost << "\n";
        file << "mongoPort=" << config.mongoPort << "\n";
        file << "mongoDatabase=" << config.mongoDatabase << "\n";
        file << "mongoCollection=" << config.mongoCollection << "\n";

        return true;
    }
}