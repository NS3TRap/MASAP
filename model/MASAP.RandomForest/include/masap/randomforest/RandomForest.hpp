#pragma once

#include <masap/interfaces/mlmodel/MLModel.hpp>
#include <masap/decisiontree/DecisionTree.hpp>

#include <memory>
#include <vector>
#include <string>

using namespace masap::interfaces::cstructure;
using namespace masap::mlmodel::decisiontree;

namespace masap::mlmodel::randomforest
{
	class RandomForest : public MLModel
	{
	public:
		RandomForest();

		RandomForest(
			size_t treesCount,
			_STD string splitCriterion,
			size_t maxDepth,
			size_t minSplit
		);

		RandomForest(const CStructure& structure);

		~RandomForest() override;

		void fit(
			const _STD vector<Sample>& train,
			const _STD vector<Sample>& test
		) override;

		_STD vector<int> predict(
			const _STD vector<Sample>& data
		) override;

		const CStructure& getStructure() const override;

	private:
		void ensureForestInitialized();

	private:
		size_t treesCount;
		_STD string splitCriterion;
		size_t maxDepth;
		size_t minSplit;

		_STD vector<_STD unique_ptr<decisiontree::DecisionTree>> forest;
	};
}