#pragma once
#include <crow.h>

#include <masap/logging/Logger.hpp>
#include <masap/core/ConfigManager.hpp>

using namespace masap::config;
using namespace masap::logging::logger;

namespace masap::api::apiserver
{
	class APIServer
	{
	public:
		APIServer(Config& cfg);
		~APIServer() = default;
		void run();
	private:
		Config& config;
		Logger& log;
		void registerRoutes(crow::SimpleApp& app);
	};
}