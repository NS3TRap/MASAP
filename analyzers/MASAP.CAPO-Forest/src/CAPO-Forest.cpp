#include <masap/capo-forest/CAPO-Forest.hpp>

namespace masap::analyzers::capo_forest
{
	CAPOForest::CAPOForest(size_t numTrees) {
		_capoAnalyzers.resize(numTrees);
	}

	_STD string CAPOForest::Analyze(const vec3NodeMetaData& forest, const _STD vector<Sample>& samples) {
		if (forest.empty())
			return R"({"error":"Forest is empty"})";

		if (forest.size() != _capoAnalyzers.size())
			_capoAnalyzers.resize(forest.size());

		_STD vector<_STD future<_STD string>> futures;
		futures.reserve(forest.size());

		// Анализ каждого дерева
		for (size_t i = 0; i < forest.size(); ++i)
		{
			futures.emplace_back(
				_STD async(
					_STD launch::async,
					[this, &forest, &samples, i]()
					{
						// CAPO::Analyze возвращает JSON
						return _capoAnalyzers[i].Analyze(
							forest[i],
							samples
						);
					}
				)
			);
		}

		// feature -> votes
		_STD unordered_map<int, size_t> histogram;

		// feature per tree
		_STD vector<int> treeFeatures;

		// raw json per tree
		_STD vector<_STD string> treeJsons;

		for (auto& future : futures)
		{
			_STD string analysis = future.get();

			treeJsons.push_back(analysis);

			const _STD string key = "\"importantFeature\":";

			size_t pos = analysis.find(key);

			if (pos == _STD string::npos)
				continue;

			pos += key.size();

			size_t endPos =
				analysis.find_first_of(",}", pos);

			if (endPos == _STD string::npos)
				continue;

			_STD string featureStr =
				analysis.substr(pos, endPos - pos);

			int feature = _STD stoi(featureStr);

			treeFeatures.push_back(feature);

			histogram[feature]++;
		}

		int bestFeature = -1;
		size_t maxVotes = 0;

		for (const auto& [feature, votes] : histogram)
		{
			if (votes > maxVotes)
			{
				maxVotes = votes;
				bestFeature = feature;
			}
		}

		_STD ostringstream json;

		json << "{";
		json << R"("bestFeature":)" << bestFeature << ",";
		json << R"("votes":)" << maxVotes << ",";

		json << R"("trees":[)";

		for (size_t i = 0; i < treeJsons.size(); ++i)
		{
			json << "{";
			json << R"("treeIndex":)" << i << ",";
			json << R"("analysis":)" << treeJsons[i];
			json << "}";

			if (i + 1 < treeJsons.size())
				json << ",";
		}

		json << "],";

		json << R"("histogram":[)";

		size_t counter = 0;

		for (const auto& [feature, votes] : histogram)
		{
			json << "{";
			json << R"("feature":)" << feature << ",";
			json << R"("votes":)" << votes;
			json << "}";

			if (++counter < histogram.size())
				json << ",";
		}

		json << "]";
		json << "}";

		return json.str();
	}
}