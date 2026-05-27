#pragma once

#include <masap/interfaces/analysis/IAnalyzer.hpp>
#include <masap/interfaces/mlmodel/MLModel.hpp>
#include <masap/interfaces/repositories/IDBRepository.hpp>

#include <masap/logging/Logger.hpp>
#include <masap/core/ConfigManager.hpp>

#include <masap/mssqlrepository/MSSQLRepository.hpp>
#include <masap/linkedtreejsonserializer/LinkedTreeJSONSerializer.hpp>
#include <masap/capo-forest/CAPO-Forest.hpp>
#include <masap/randomforest/RandomForest.hpp>

#include <nlohmann/json.hpp>

using namespace masap::interfaces::analysis;
using namespace masap::interfaces::mlmodel;
using namespace masap::interfaces::repositories;

using namespace masap::logging::logger;
using namespace masap::config;

using namespace nlohmann;

using namespace masap::serialization::linkedtreejsonserializer;
using namespace masap::repositories::mssql;
using namespace masap::mlmodel::randomforest;
using namespace masap::analyzers::capo_forest;

namespace masap::analysis
{
	class AnalysisService
	{
	private:
		using json = nlohmann::json;
		using CStructureRef = _STD vector<_STD reference_wrapper<const CStructure>>;
		Logger& log;
		Config& config;
	public:
		AnalysisService(Config& cfg);
		~AnalysisService() = default;
		json predict(int userId, int courseId);
		json predictWithTrajectory(int userId, int courseId);
		bool dataUpdated(int courseId);
		json getRecommendation(int userId, int courseId);
	private:
		MLModel<CStructureRef>* loadModelForCourse(int courseId);

	};
}