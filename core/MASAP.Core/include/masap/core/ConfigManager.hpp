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
        int apiPort = 18080;
        bool multithreaded = true;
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