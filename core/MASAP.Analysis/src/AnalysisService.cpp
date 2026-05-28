#include <masap/service/AnalysisService.hpp>

namespace masap::analysis
{
	AnalysisService::AnalysisService(Config& cfg) : log(Logger::getInstance(cfg)), config(cfg)
	{
		log.Info("Initializing Analysis Service...");
	}

	_STD vector<Sample> AnalysisService::fetchUsersData(IDBRepository& dbRepo, int courseId, int userId) {
		_STD string query =
			"SELECT "
			"tr.user_id, "
			"tr.score, "
			"tr.grade, "
			"t.is_control "
			"FROM Test_results tr "
			"INNER JOIN Tests t "
			"ON tr.test_id = t.id "
			"WHERE t.course_id = " +
			_STD to_string(courseId);

		if (userId != -1)
			query +=" AND tr.user_id = " +_STD to_string(userId);

		query +=" ORDER BY tr.user_id, t.id;";
		log.Debug("Executing query: " + query);
		json rawData = dbRepo.executeQuery(query);

		if (rawData.empty())
		{
			log.Warning("No data found for course " +_STD to_string(courseId));
			return {};
		}

		log.Debug("rawData type: " + _STD to_string(static_cast<int>(rawData.type())));
		log.Debug("rawData size: " + _STD to_string(rawData.size()));

		_STD unordered_map<int,_STD vector<double>> featuresMap;
		_STD unordered_map<int, int> labelsMap;

		for (const auto& row : rawData)
		{
			try {
				int currentUserId = row["user_id"].get<int>();
				double score = row["score"].get<double>();
				int grade = row["grade"].get<int>();
				bool isControl = row["is_control"].get<int>() != 0;

				if (isControl)
					labelsMap[currentUserId] = static_cast<int>(grade);
				else
					featuresMap[currentUserId].push_back(score);
			}
			catch (const _STD exception& e) {
				log.Error("Row data: " + row.dump());
			}
		}

		_STD vector<Sample> data;

		for (const auto& [id, features] : featuresMap)
		{
			auto labelIt = labelsMap.find(id);

			if (labelIt == labelsMap.end())
				continue;

			data.emplace_back(features,labelIt->second);
		}

		return data;
	}

	LoadedRandomForest AnalysisService::loadRandomForest(IDBRepository& dbRepo,int courseId) {
		LinkedTreeJSONSerializer serializer;
		json filter = {{"courseID", courseId}};
		json result = dbRepo.select("RandomForestModels",filter);

		if (result.empty())
		{
			log.Warning("No model found for course " +_STD to_string(courseId));
			return {};
		}

		int modelId = result[0]["modelID"].get<int>();

		json treesFilter = {{"modelID", modelId}};
		json savedTrees = dbRepo.select("DecisionTrees",treesFilter);

		if (savedTrees.empty())
		{
			log.Warning("No trees found for model " +_STD to_string(modelId));
			return {};
		}

		LoadedRandomForest forest;
		_STD vector<CStructure*> loadedTrees;
		_STD vector<_STD unique_ptr<LinkedTree<_DTNodeData>>> storage;
		try
		{
			for (const auto& treeJson : savedTrees)
			{
				_STD string savedJsonStr = treeJson["treeJSON"].get<_STD string>();
				json parsedJson = json::parse(savedJsonStr);

				storage.push_back(_STD make_unique<LinkedTree<_DTNodeData>>(serializer.Deserialize(parsedJson)));
				loadedTrees.push_back(storage.back().get());
			}
		} catch (const _STD exception& ex) {
				log.Error("Failed to deserialize tree: " +_STD string(ex.what()));
		}

		forest.model =_STD make_unique<RandomForest>(loadedTrees);

		return forest;
	}

	json AnalysisService::makePrediction(MLModel<CStructureRef>& model,const _STD vector<Sample>& data,int userId,int courseId) {
		auto predictions = model.predict(data);
		int prediction = predictions.empty()? -1 : predictions[0];

		if (prediction == -1)
		{
			log.Warning("Prediction failed for user " +_STD to_string(userId) +" and course " +_STD to_string(courseId));
			return json{ {"error","Prediction failed for user " + _STD to_string(userId)} };
		}

		log.Info("Prediction for user " + _STD to_string(userId) + " and course " + _STD to_string(courseId) + ": " + _STD to_string(prediction));
		return json{
			{"userId", userId},
			{"courseId", courseId},
			{"prediction", prediction}
		};
	}

	json AnalysisService::analyze(int userId, int courseId) {
		log.Info("Getting recommendation for user " + _STD to_string(userId) + " and course " + _STD to_string(courseId));
		_STD unique_ptr<IDBRepository> dbRepo = _STD make_unique<MSSQLRepository>(config);
		dbRepo->connect(config.getDbConnectionString());
		_STD vector<Sample> data = fetchUsersData(*dbRepo, courseId, userId);

		if (data.empty()) {
			log.Warning("[CAPO] No data found for course " + _STD to_string(courseId));
			return json{ {"error","No data found for course " + _STD to_string(courseId)} };
		}

		auto loadedForest = loadRandomForest(*dbRepo, courseId);

		if (!loadedForest.model) {
			log.Warning("Failed to load RandomForest model for course " + _STD to_string(courseId));
			return json{ {"error","Failed to load RandomForest model"} };
		}

		const CStructureRef& forestStruct = loadedForest.model->getStructure();
		LinkedTreeSerializer serializer;

		_STD vector<_STD vector<_STD vector<NodeMetaData>>> forestMeta;
		forestMeta.reserve(forestStruct.size());

		for (const auto& ref : forestStruct) {
			const CStructure& structRef = ref.get();

			const LinkedTree<DTNode>* treePtr = dynamic_cast<const LinkedTree<DTNode>*>(&structRef);
			if (!treePtr) {
				log.Error("Failed to cast tree structure for recommendation");
				return json{ {"error","Failed to process tree structure for recommendation"} };
			}

			auto layered = serializer.Serialize(*treePtr);
			forestMeta.push_back(layered);
		}

		_STD unique_ptr<IAnalyzer<CAPOForestCS>> capoAnalyzer = _STD make_unique<CAPOForest>(forestMeta.size());
		json analysisResult;
		auto res = capoAnalyzer->Analyze(forestMeta, data);
		
		try {
			analysisResult = json::parse(res);
		}
		catch (const _STD exception&) {
			log.Error("Failed to parse CAPO Forest response");
			return json{ {"error", "Invalid CAPO Forest response"} };
		}

		if (!analysisResult.contains("bestFeature") || analysisResult["bestFeature"].get<int>() == -1)
		{
			log.Info("CAPO Forest returned no optimal solution");
			return json{
				{"error", "no_solution"},
				{"message", "No confident recommendation found"},
				{"data", analysisResult}
			};
		}
		return analysisResult;
	}

	json AnalysisService::predict(int userId, int courseId)
	{
		log.Info("Predicting for user " + _STD to_string(userId) + " and course " + _STD to_string(courseId));

		_STD unique_ptr<IDBRepository> dbRepo = _STD make_unique<MSSQLRepository>(config);
		dbRepo->connect(config.getDbConnectionString());
		_STD vector<Sample> data = fetchUsersData(*dbRepo, courseId, userId);

		log.Debug("Fetched data for prediction: " + _STD to_string(data.size()) + " samples");

		if (data.empty()) {
			log.Warning("No data found for course " + _STD to_string(courseId));
			return json{ {"error","No data found for course " + _STD to_string(courseId)} };
		}

		auto loadedForest = loadRandomForest(*dbRepo, courseId);
		log.Debug("Loaded RandomForest model for course " + _STD to_string(courseId));
		if (!loadedForest.model) {
			log.Warning("Failed to load RandomForest model for course " + _STD to_string(courseId));
			return json{ {"error","Failed to load RandomForest model"} };
		}
		log.Debug("RandomForest model loaded successfully, making prediction");

		return makePrediction(*loadedForest.model,data,userId,courseId);
	}

	json AnalysisService::predictWithTrajectory(int userId, int courseId)
	{
		log.Info("Predicting with trajectory for user " + _STD to_string(userId) + " and course " + _STD to_string(courseId));
		json predictJSON = predict(userId, courseId);
		if (predictJSON.find("error") != predictJSON.end())
			return predictJSON;

		log.Debug("Prediction successful, proceeding to analysis for trajectory");

		json analysisResult = analyze(userId, courseId);
		if (analysisResult.find("error") != analysisResult.end())
			return analysisResult;

		log.Debug("Analysis successful, preparing final response");
		int prediction = predictJSON["prediction"].get<int>();

		json paths;

		if (analysisResult.contains("trees"))
			paths = analysisResult["trees"];
		else
			paths = json::array();

		return json{
			{"userId", userId},
			{"courseId", courseId},
			{"prediction", prediction},
			{"trajectorys", paths}
		};
	}

	int AnalysisService::saveModelMetadata(IDBRepository& dbRepo,int courseId,size_t numTrees) {
		json modelDoc = {
			{"numTrees", static_cast<int>(numTrees)},
			{"courseID", courseId}
		};

		try{
			dbRepo.insert("RandomForestModels",modelDoc);
		}
		catch (const _STD exception&) {
			log.Error("Failed to insert model metadata for course " +_STD to_string(courseId));
			return -1;
		}

		_STD string query =
			"SELECT TOP 1 * FROM RandomForestModels "
			"WHERE courseID = " + _STD to_string(courseId) +
			" ORDER BY modelID DESC";

		json result = dbRepo.executeQuery(query);

		if (result.empty())
		{
			log.Error("Failed to retrieve model metadata after insertion for course " + _STD to_string(courseId));
			return -1;
		}

		return result[0]["modelID"].get<int>();
	}

	bool AnalysisService::dataUpdated(int courseId)
	{
		log.Info("Checking if data updated for course " + _STD to_string(courseId));
		LinkedTreeJSONSerializer serializer;
		_STD unique_ptr<IDBRepository> dbRepo = _STD make_unique<MSSQLRepository>(config);
		dbRepo->connect(config.getDbConnectionString());
		_STD vector<Sample> data = fetchUsersData(*dbRepo, courseId, -1);

		if (data.empty()) {
			log.Warning("No data found for course " + _STD to_string(courseId));
			return false;
		}
		// ====== Обучение модели и сохранение в БД ======
		_STD vector<Sample> dataTrain, dataTest;
		//TODO : Параметры должны быть с конфигурации
		_STD unique_ptr<MLModel<CStructureRef>> model = _STD make_unique<RandomForest>();
		trainTestSplit(data, dataTrain, dataTest);
		model->fit(dataTrain, dataTest);

		log.Info("Model trained for course " + _STD to_string(courseId));
		const auto& treeStructures = model->getStructure();
		size_t numTrees = treeStructures.size();

		if (!dbRepo->beginTransaction())
		{
			log.Error("Failed to start transaction");
			return false;
		}

		try
		{
			json modelFilter = { {"courseID", courseId} };
			json existingModels = dbRepo->select("RandomForestModels", modelFilter);

			if (!existingModels.empty())
			{
				int existingModelId = existingModels[0]["modelID"].get<int>();

				log.Info(
					"Existing model found for course " +
					_STD to_string(courseId) +
					", removing old trees and model"
				);

				json treesFilter = { {"modelID", existingModelId} };

				if (!dbRepo->remove("DecisionTrees", treesFilter))
				{
					dbRepo->rollbackTransaction();
					log.Error("Failed to remove old trees");
					return false;
				}

				if (!dbRepo->remove("RandomForestModels", { {"modelID", existingModelId} }))
				{
					dbRepo->rollbackTransaction();
					log.Error("Failed to remove old model metadata");
					return false;
				}
			}

			int modelId = saveModelMetadata(
				*dbRepo,
				courseId,
				numTrees
			);

			if (modelId == -1)
			{
				dbRepo->rollbackTransaction();
				return false;
			}

			for (size_t i = 0; i < numTrees; ++i)
			{
				const CStructure& structureRef = treeStructures[i];

				const LinkedTree<_DTNodeData>* ltPtr =
					dynamic_cast<const LinkedTree<_DTNodeData>*>(&structureRef);

				if (!ltPtr)
				{
					dbRepo->rollbackTransaction();
					log.Error("Failed to cast tree structure");
					return false;
				}

				json treeJson = serializer.Serialize(*ltPtr);
				_STD string jsonString = treeJson.dump();

				json treeRecord = {
					{"modelID", modelId},
					{"treeIndex", static_cast<int>(i)},
					{"treeJSON", jsonString}
				};

				if (!dbRepo->insert("DecisionTrees", treeRecord))
				{
					dbRepo->rollbackTransaction();

					log.Error("Failed to insert tree " + _STD to_string(i) +
						" for model " + _STD to_string(modelId)
					);
					return false;
				}
			}

			json treesFilter = { {"modelID", modelId} };
			json savedTrees = dbRepo->select("DecisionTrees", treesFilter);

			if (savedTrees.size() != numTrees)
			{
				dbRepo->rollbackTransaction();
				log.Error("Mismatch in number of trees saved for model " + _STD to_string(modelId) +
					": expected " + _STD to_string(numTrees) + ", got " +_STD to_string(savedTrees.size())
				);
				return false;
			}

			if (!dbRepo->commitTransaction())
			{
				log.Error("Failed to commit transaction");
				return false;
			}

			log.Info("Successfully saved RandomForest model for course " +_STD to_string(courseId));
		}
		catch (const _STD exception& ex)
		{
			dbRepo->rollbackTransaction();
			log.Error("Exception while saving model: " +_STD string(ex.what()));
			return false;
		}
		
		return true;
	}

	json AnalysisService::getRecommendation(int userId, int courseId)
	{
		json analysisResult = analyze(userId, courseId);
		if (analysisResult.find("error") != analysisResult.end())
			return analysisResult;

		log.Debug("Analysis successful, preparing recommendation");
		int bestFeature = analysisResult["bestFeature"].get<int>();
		int votes = analysisResult["votes"].get<int>();

		_STD string recommendation ="Feature " +_STD to_string(bestFeature) +" should be improved. "
			+ "It was selected by " + _STD to_string(votes) + " trees.";

		return json{
			{"userId", userId},
			{"courseId", courseId},
			{"bestFeature", bestFeature},
			{"votes", votes},
			{"recommendation", recommendation}
		};
	}
}