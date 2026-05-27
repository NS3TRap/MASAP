#include <masap/analysis/AnalysisService.hpp>

namespace masap::analysis
{
	AnalysisService::AnalysisService(Config& cfg) : log(Logger::getInstance(cfg)), config(cfg)
	{
		log.Info("Initializing Analysis Service...");
	}

	json AnalysisService::predict(int userId, int courseId)
	{
		log.Info("Predicting for user " + _STD to_string(userId) + " and course " + _STD to_string(courseId));
		_STD unique_ptr<IDBRepository> dbRepo = _STD make_unique<MSSQLRepository>(config);
		int prediction = -1; // Placeholder for prediction result
		_STD vector<Sample> data;
		LinkedTreeJSONSerializer serializer;

		// ========Fetch data for the user and course========
		_STD string query =
			"SELECT "
			"tr.result, "
			"t.is_control, "
			"t.id AS test_id, "
			"t.title "
			"FROM Test_results tr "
			"INNER JOIN Tests t ON tr.test_id = t.id "
			"WHERE tr.user_id = " + _STD to_string(userId) +
			" AND t.course_id = " + _STD to_string(courseId) +
			" ORDER BY t.id;";

		json rawData = dbRepo->execute(query);

		if (rawData.empty())
		{
			log.Warning("No data found for user " + _STD to_string(userId) + " and course " + _STD to_string(courseId));
			return json{ {"error" , "No data found for user " + _STD to_string(userId)} };
		}

		_STD vector<double> features;
		int label = 0;

		for (const auto& row : rawData)
		{
			double result = row["result"].get<double>();
			bool isControl = row["is_control"].get<bool>();

			if (isControl)
				label = static_cast<int>(result);
			else
				features.push_back(result);
		}

		Sample sample(features, label);

		data.push_back(sample); 
		// ========Predict using the model========
		json filter = { {"courseID", courseId} };
		json result = dbRepo->select("RandomForestModels", filter);
		if (result.empty())
		{
			log.Warning("No model found for course " + _STD to_string(courseId));
			return json{ {"error" , "No model found for course " + _STD to_string(courseId)} };
		}
		int modelId = result[0]["modelID"].get<int>();


		json treesFilter = { {"modelID", modelId} };
		json savedTrees = dbRepo->select("DecisionTrees", treesFilter);
		if (savedTrees.empty())
		{
			log.Warning("No trees found for model " + _STD to_string(modelId));
			return json{ {"error" , "No trees found for model " + _STD to_string(modelId)} };
		}

		_STD vector<_STD unique_ptr<LinkedTree<_DTNodeData>>> storage;
		_STD vector<CStructure*> loadedTrees;

		for (const auto& treeJson : savedTrees)
		{
			_STD string savedJsonStr =
				treeJson["treeJSON"].get<_STD string>();

			json parsedJson = json::parse(savedJsonStr);

			storage.push_back(_STD make_unique<LinkedTree<_DTNodeData>>(serializer.Deserialize(parsedJson)));
			loadedTrees.push_back(storage.back().get());
		}

		_STD unique_ptr<MLModel<CStructureRef>> model = _STD make_unique<RandomForest>(loadedTrees);
		auto predictions = model->predict(data);
		prediction = predictions.empty() ? -1 : predictions[0];
		if (prediction == -1)
		{
			log.Warning("Prediction failed for user " + _STD to_string(userId) + " and course " + _STD to_string(courseId));
			return json{ {"error" , "Prediction failed for user " + _STD to_string(userId)} };
		}

		return json{{"userId", userId}, {"courseId", courseId}, {"prediction", prediction}};
	}

	json AnalysisService::predictWithTrajectory(int userId, int courseId)
	{
		log.Info("Predicting with trajectory for user " + _STD to_string(userId) + " and course " + _STD to_string(courseId));
		return json{{"userId", userId}, {"courseId", courseId}, {"prediction", "some_trajectory_prediction"}};
	}

	bool AnalysisService::dataUpdated(int courseId)
	{
		log.Info("Checking if data updated for course " + _STD to_string(courseId));
		return true; // Placeholder
	}

	json AnalysisService::getRecommendation(int userId, int courseId)
	{
		log.Info("Getting recommendation for user " + _STD to_string(userId) + " and course " + _STD to_string(courseId));
		return json{{"userId", userId}, {"courseId", courseId}, {"recommendation", "some_recommendation"}};
	}
}