#pragma once

#include <masap/interfaces/mlmodel/MLModel.hpp>
#include <masap/structures/LinkedTree.hpp>
#include <masap/decisiontree/ISplitCriterion.hpp>
#include <string>
#include <vector>
#include <algorithm>
#include <limits>
#include <map>
#include <memory>
#include <cfloat>

using namespace masap::interfaces::mlmodel;
using namespace masap::structures::linkedtree;

#define DT_UTILS_TREE_COMPARATOR \
[](const _DTNodeData& a, const _DTNodeData& b) \
{ return a._score < b._score; }

namespace masap::mlmodel::decisiontree
{
	struct _DTNodeData
	{
		size_t nodeId = 0;
		size_t featureIndex = 0;
		double threshold = 0.0;
		double _score = 0.0;

		double impurity = 0.0;

		size_t samplesCount = 0;
		int predictedClass = -1;
		bool isLeaf = false;

		_DTNodeData(size_t id, size_t index, double th, double score, double imp, size_t count, int predClass, bool leaf) :
			nodeId(id), featureIndex(index), threshold(th), _score{ score }, impurity(imp), samplesCount(count), predictedClass(predClass), isLeaf(leaf) {
		};
	};

	class DecisionTree : public MLModel<CStructure>
	{
	public:
		DecisionTree();
		DecisionTree(_STD string splitCriterion, size_t depth = 10, size_t minSplit = 2);
		DecisionTree(const CStructure& tree);
		virtual ~DecisionTree();

		void fit(const _STD vector<Sample>& train, const _STD vector<Sample>& test) override;
		_STD vector<int> predict(const _STD vector<Sample>& data) override;

		const CStructure& getStructure() const override;
	private:
		struct SplitResult
		{
			size_t featureIndex = 0;
			double threshold = 0.0;

			// score represents gain (higher is better). Initialize to very small value.
			double score = -DBL_MAX;
			double impurity = 0.0;

			_STD vector<Sample> left;
			_STD vector<Sample> right;

			// sizes of left/right for reserving during final split
			size_t leftSize = 0;
			size_t rightSize = 0;

			bool valid = false;
		};

		size_t currentNodeId = 0;
		size_t maxDepth;
		size_t minSamplesSplit;
		_STD unique_ptr<ISplitCriterion> criterion;
		_STD unique_ptr<LinkedTree<_DTNodeData>> tree;

		void buildTreeRecursive(
			typename LinkedTree<_DTNodeData>::iterator node,
			const _STD vector<Sample>& samples,
			size_t depth
		);
		SplitResult findBestSplit(const _STD vector<Sample>& samples);
		bool isPure(const _STD vector<Sample>& samples);
		int majorityClass(const _STD vector<Sample>& samples);
		double calculateImpurity(const _STD vector<Sample>& samples);
		_STD vector<int> extractLabels(const _STD vector<Sample>& samples);

		void splitDataset(
			const _STD vector<Sample>& samples,
			size_t feature,
			double threshold,
			_STD vector<Sample>& left,
			_STD vector<Sample>& right
		);
		void buildTree(const CStructure& data);
		int predictSample(const _STD vector<double>& sample);
	};
}