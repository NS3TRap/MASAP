#pragma once
#include <string>
#include <fstream>
#include <sstream>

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
		// mongodb
		_STD string mongoHost = "localhost";
		size_t mongoPort = 27017;
		_STD string mongoDatabase = "masap";
		_STD string mongoCollection = "data";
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