#pragma once

#include <masap/interfaces/mlmodel/MLModel.hpp>
#include <masap/decisiontree/DecisionTree.hpp>

#include <memory>
#include <vector>
#include <string>

using namespace masap::interfaces::cstructure;
using namespace masap::mlmodel::decisiontree;
using namespace masap::structures::linkedtree;

namespace masap::mlmodel::randomforest
{
	class RandomForest : public MLModel<_STD vector<_STD reference_wrapper<const CStructure>>>
	{
	public:
		RandomForest();

		RandomForest(
			size_t treesCount,
			_STD string splitCriterion,
			size_t maxDepth,
			size_t minSplit
		);

		RandomForest(const _STD vector<_STD reference_wrapper<const CStructure>>& structure);

		~RandomForest() override;

		void fit(
			const _STD vector<Sample>& train,
			const _STD vector<Sample>& test
		) override;

		_STD vector<int> predict(
			const _STD vector<Sample>& data
		) override;

		const _STD vector<_STD reference_wrapper<const CStructure>>& getStructure() const override;

	private:
		void ensureForestInitialized();

	private:
		size_t treesCount;
		_STD string splitCriterion;
		size_t maxDepth;
		size_t minSplit;

		_STD vector<_STD unique_ptr<DecisionTree>> forest;
		mutable _STD vector<_STD reference_wrapper<const CStructure>> cached;
		mutable bool dirty = true;
	};
}