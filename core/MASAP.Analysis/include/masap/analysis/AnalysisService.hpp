#pragma once

#include <masap/interfaces/analysis/IAnalyzer.hpp>
#include <masap/interfaces/mlmodel/MLModel.hpp>
#include <masap/interfaces/repositories/IDBRepository.hpp>

#include <masap/logging/Logger.hpp>
#include <masap/core/ConfigManager.hpp>

#include <masap/capo-forest/CAPO-Forest.hpp>
#include <masap/randomforest/RandomForest.hpp>

#include <nlohmann/json.hpp>

using namespace masap::interfaces::analysis;
using namespace masap::interfaces::mlmodel;

using namespace masap::logging::logger;
using namespace masap::config;

using namespace masap::mlmodel::randomforest;
using namespace masap::analyzers::capo_forest;

namespace masap::analysis
{
	class AnalysisService
	{
	private:
		using json = nlohmann::json;
	public:
		AnalysisService(Config& cfg);
		~AnalysisService() = default;
		_STD string analyze(const _STD string& data);
	private:
		Logger& log;
	};
}