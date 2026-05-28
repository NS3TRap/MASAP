#pragma once

#include <masap/interfaces/analysis/IAnalyzer.hpp>
#include <masap/interfaces/mlmodel/MLModel.hpp>
#include <masap/interfaces/repositories/IDBRepository.hpp>

#include <masap/logging/Logger.hpp>
#include <masap/core/ConfigManager.hpp>

#include <masap/mssqlrepository/MSSQLRepository.hpp>
#include <masap/linkedtreejsonserializer/LinkedTreeJSONSerializer.hpp>
#include <masap/linkedtreeserializer/LinkedTreeSerializer.hpp>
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
using namespace masap::serialization::linkedtreeserializer;
using namespace masap::repositories::mssql;
using namespace masap::mlmodel::randomforest;
using namespace masap::analyzers::capo_forest;

namespace masap::analysis
{
	using CStructureRef = _STD vector<_STD reference_wrapper<const CStructure>>;
	using CAPOForestCS = _STD vector<_STD vector<_STD vector<NodeMetaData>>>;
	using DTNode = masap::mlmodel::decisiontree::_DTNodeData;

	struct LoadedRandomForest
	{
		_STD vector<_STD unique_ptr<LinkedTree<_DTNodeData>>> storage;
		_STD unique_ptr<MLModel<CStructureRef>> model;
	};

	class AnalysisService
	{
	private:
		_STD string conn =
			"DRIVER={ODBC Driver 17 for SQL Server};"
			"SERVER=localhost;"
			"DATABASE=testGlobal;"
			"Trusted_Connection=Yes;";
		using json = nlohmann::json;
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
		_STD vector<Sample> fetchUsersData(IDBRepository& dbRepo, int courseId, int userId);
		LoadedRandomForest loadRandomForest(IDBRepository& dbRepo, int courseId);
		json makePrediction(MLModel<CStructureRef>& model, const _STD vector<Sample>& data, int userId, int courseId);
		int saveModelMetadata(IDBRepository& dbRepo, int courseId, size_t numTrees);
		json analyze(int userId, int courseId);
	};
}