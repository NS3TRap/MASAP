#include <masap/randomforest/RandomForest.hpp>
#include <map>
#include <queue>
#include <unordered_map>

namespace masap::mlmodel::randomforest
{
	RandomForest::RandomForest() :
		treesCount(10),
		splitCriterion("gini"),
		maxDepth(10),
		minSplit(2)
	{
		// отложенная инициализация леса
	}

	RandomForest::RandomForest(size_t treesCount, _STD string splitCriterion, size_t maxDepth, size_t minSplit) :
		treesCount(treesCount),
		splitCriterion(splitCriterion),
		maxDepth(maxDepth),
		minSplit(minSplit)
	{
		ensureForestInitialized();
	}

	RandomForest::RandomForest(const _STD vector<_STD reference_wrapper<const CStructure>>& structure) :
		treesCount(0),
		splitCriterion("gini"),
		maxDepth(10),
		minSplit(2)
	{
		// Build forest from provided structures (each should be a LinkedTree)
		forest.clear();
		forest.reserve(structure.size());
		for (const auto& s : structure)
		{
			// DecisionTree has a constructor from CStructure
			forest.push_back(_STD make_unique<DecisionTree>(s));
		}
		treesCount = forest.size();
	}

	RandomForest::~RandomForest() = default;

	void RandomForest::ensureForestInitialized()
	{
		if (!forest.empty()) return;
		if (treesCount == 0) return;
		forest.reserve(treesCount);
		for (size_t i = 0; i < treesCount; ++i)
		{
			forest.push_back(_STD make_unique<DecisionTree>(splitCriterion, maxDepth, minSplit));
		}
	}

	void RandomForest::fit(const _STD vector<Sample>& train, const _STD vector<Sample>& test)
	{
		if (treesCount == 0 && forest.empty()) return;

		ensureForestInitialized();

		// Простая реализация: каждый дерево обучается на полном train (можно заменить на bootstrap)
		for (auto& treePtr : forest)
		{
			if (treePtr)
			{
				treePtr->fit(train, test);
			}
		}
	}

	_STD vector<int> RandomForest::predict(const _STD vector<Sample>& data)
	{
		_STD vector<int> result;
		if (data.empty()) return result;
		if (forest.empty()) return result;

		const size_t n = data.size();
		result.resize(n, 0);

		_STD vector<_STD vector<int>> allPreds;
		allPreds.reserve(forest.size());
		for (auto& treePtr : forest)
		{
			if (treePtr)
			{
				allPreds.push_back(treePtr->predict(data));
			}
		}
		if (allPreds.empty()) return result;

		for (size_t i = 0; i < n; ++i)
		{
			_STD map<int, size_t> counts;
			for (const auto& preds : allPreds)
			{
				if (i < preds.size())
				{
					counts[preds[i]]++;
				}
			}
			int bestLabel = 0;
			size_t bestCount = 0;
			for (const auto& kv : counts)
			{
				if (kv.second > bestCount)
				{
					bestCount = kv.second;
					bestLabel = kv.first;
				}
			}
			result[i] = bestLabel;
		}

		return result;
	}

	const _STD vector<_STD reference_wrapper<const CStructure>>& RandomForest::getStructure() const
	{
		cached.clear();

		for (const auto& treePtr : forest)
		{
			cached.push_back(treePtr->getStructure());
		}

		return cached;
	}
}