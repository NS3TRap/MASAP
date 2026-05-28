#pragma once
#include <crow.h>

#include <masap/service/AnalysisService.hpp>
#include <masap/logging/Logger.hpp>
#include <masap/core/ConfigManager.hpp>

using namespace masap::analysis;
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
		_STD unique_ptr<AnalysisService> analysisService;
		Config& config;
		Logger& log;
		crow::response handleUserCourseRequest(const crow::request& req, const _STD function<nlohmann::json(int, int)>& handler);
		void registerRoutes(crow::SimpleApp& app);
	};
}