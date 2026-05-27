#include <masap/decisiontree/DecisionTree.hpp>

#include <unordered_map>
#include <utility>
#include <cfloat>
#include <cmath>
#include <algorithm>
#include <stdexcept>

namespace masap::mlmodel::decisiontree
{
	namespace
	{
		constexpr double MIN_GAIN = 1e-9;

		inline bool isInvalidValue(double v)
		{
			return std::isnan(v) || std::isinf(v);
		}
	}

	DecisionTree::DecisionTree()
	{
		minSamplesSplit = 2;
		maxDepth = 32;
		currentNodeId = 0;
		criterion = _STD make_unique<GiniImpurity>();
		tree = _STD make_unique<LinkedTree<_DTNodeData>>(DT_UTILS_TREE_COMPARATOR);
	}

	DecisionTree::DecisionTree(
		_STD string splitCriterion,
		size_t depth,
		size_t minSplit)
	{
		minSamplesSplit = minSplit;
		maxDepth = depth == 0 ? 32 : depth;
		currentNodeId = 0;

		tree = _STD make_unique<LinkedTree<_DTNodeData>>(
			DT_UTILS_TREE_COMPARATOR
		);

		if (splitCriterion == GINI)
		{
			criterion = _STD make_unique<GiniImpurity>();
		}
		else if (splitCriterion == INFORMATION_GAIN)
		{
			criterion = _STD make_unique<Entropy>();
		}
		else if (splitCriterion == CHI_SQUARE)
		{
			criterion = _STD make_unique<ChiSquare>();
		}
		else
		{
			criterion = _STD make_unique<GiniImpurity>();
		}
	}

	DecisionTree::DecisionTree(const CStructure* existingTree)
	{
		// Initialize default values 
		minSamplesSplit = 2;  
		// Create empty tree and default criterion 
		tree = std::make_unique<LinkedTree<_DTNodeData>>(DT_UTILS_TREE_COMPARATOR); 
		criterion = std::make_unique<GiniImpurity>(); 
		// Copy the existing tree structure 
		if (existingTree) {
			buildTree(*existingTree); 
		}
		maxDepth = tree->depth();
		currentNodeId = tree->size();
	}

	DecisionTree::~DecisionTree()
	{
		tree.reset();
		criterion.reset();
	}

	void DecisionTree::buildTree(const CStructure& data)
	{
		tree->clear();
		currentNodeId = 0;

		const auto* srcTree =
			dynamic_cast<const LinkedTree<_DTNodeData>*>(&data);

		if (!srcTree || srcTree->empty())
			return;

		auto srcRoot = srcTree->croot();
		if (!srcRoot.current)
			return;

		currentNodeId = 0;

		auto root = tree->append(*srcRoot);

		// обычная рекурсивная функция (НЕ std::function)
		auto copyNode =
			[&](auto&& self,
				typename LinkedTree<_DTNodeData>::const_iterator src,
				typename LinkedTree<_DTNodeData>::iterator dst) -> void
			{
				if (!src.current)
					return;

				// LEFT
				if (src.current->getLeft())
				{
					auto lsrc = src;
					lsrc.current = src.current->getLeft();

					auto ldst =
						tree->insert(dst, *lsrc, LinkedTree<_DTNodeData>::LEFT);

					self(self, lsrc, ldst);
				}

				// RIGHT
				if (src.current->getRight())
				{
					auto rsrc = src;
					rsrc.current = src.current->getRight();

					auto rdst =
						tree->insert(dst, *rsrc, LinkedTree<_DTNodeData>::RIGHT);

					self(self, rsrc, rdst);
				}
			};

		copyNode(copyNode, srcRoot, root);
	}

	void DecisionTree::buildTreeRecursive(
		typename LinkedTree<_DTNodeData>::iterator node,
		const _STD vector<Sample>& samples,
		size_t depth)
	{
		if (samples.empty())
			return;

		if (depth >= maxDepth ||
			samples.size() < minSamplesSplit ||
			isPure(samples))
		{
			node->isLeaf = true;
			node->predictedClass = majorityClass(samples);
			return;
		}

		SplitResult bestSplit = findBestSplit(samples);

		if (!bestSplit.valid ||
			bestSplit.left.empty() ||
			bestSplit.right.empty() ||
			bestSplit.score < MIN_GAIN)
		{
			node->isLeaf = true;
			node->predictedClass = majorityClass(samples);
			return;
		}

		node->featureIndex = bestSplit.featureIndex;
		node->threshold = bestSplit.threshold;
		node->_score = bestSplit.score;
		node->impurity = bestSplit.impurity;


		double leftImpurity =
			calculateImpurity(bestSplit.left);

		double rightImpurity =
			calculateImpurity(bestSplit.right);

		// assign unique node ids using the counter
		size_t leftId = ++currentNodeId;
		size_t rightId = ++currentNodeId;

		_DTNodeData leftData(
			leftId,
			bestSplit.featureIndex,
			bestSplit.threshold,
			bestSplit.score,
			leftImpurity,
			bestSplit.left.size(),
			majorityClass(bestSplit.left),
			false
		);

		_DTNodeData rightData(
			rightId,
			bestSplit.featureIndex,
			bestSplit.threshold,
			bestSplit.score,
			rightImpurity,
			bestSplit.right.size(),
			majorityClass(bestSplit.right),
			false
		);

		auto leftNode = tree->insert(
			node,
			leftData,
			LinkedTree<_DTNodeData>::LEFT
		);

		auto rightNode = tree->insert(
			node,
			rightData,
			LinkedTree<_DTNodeData>::RIGHT
		);

		buildTreeRecursive(
			leftNode,
			bestSplit.left,
			depth + 1
		);

		buildTreeRecursive(
			rightNode,
			bestSplit.right,
			depth + 1
		);
	}

	DecisionTree::SplitResult DecisionTree::findBestSplit(
		const _STD vector<Sample>& samples)
	{
		SplitResult best;

		if (samples.empty())
			return best;

		const size_t featureCount =
			samples[0].features.size();

		// Note: parentCounts and parentImpurity must be computed on a per-feature
		// basis using only samples that have valid values for that feature.

		bool isChi =
			(dynamic_cast<ChiSquare*>(criterion.get()) != nullptr);

		for (size_t feature = 0; feature < featureCount; ++feature)
		{
			_STD vector<_STD pair<double, int>> vals;

			vals.reserve(samples.size());

			for (const auto& s : samples)
			{
				double value = s.features[feature];

				if (isInvalidValue(value))
					continue;

				vals.emplace_back(value, s.label);
			}

			if (vals.size() < 2)
				continue;

			_STD sort(
				vals.begin(),
				vals.end(),
				[](const auto& a, const auto& b)
				{
					return a.first < b.first;
				}
			);

			// Build per-feature class label list and counts (only from vals)
			_STD unordered_map<int, int> localParentCounts;
			for (const auto& p : vals)
			{
				localParentCounts[p.second]++;
			}

			_STD unordered_map<int, size_t> labelIdx;
			_STD vector<int> classLabels;
			classLabels.reserve(localParentCounts.size());

			for (const auto& p : localParentCounts)
			{
				labelIdx[p.first] = classLabels.size();
				classLabels.push_back(p.first);
			}

			const size_t numClasses = classLabels.size();

			_STD vector<int> leftCountsVec(numClasses, 0);
			_STD vector<int> rightCountsVec(numClasses, 0);
			_STD vector<int> parentCountsVec(numClasses, 0);

			for (size_t i = 0; i < numClasses; ++i)
			{
				parentCountsVec[i] = localParentCounts[classLabels[i]];
				rightCountsVec[i] = parentCountsVec[i];
			}

			size_t leftSize = 0;
			size_t rightSize = vals.size();

			// compute parent impurity for this feature (only valid vals)
			double parentImpurity =
				criterion->calcFromCounts(localParentCounts, vals.size());

			for (size_t i = 1; i < vals.size(); ++i)
			{
				double curVal = vals[i - 1].first;
				int curLabel = vals[i - 1].second;

				size_t idx = labelIdx[curLabel];

				leftCountsVec[idx]++;
				rightCountsVec[idx]--;

				++leftSize;
				--rightSize;

				if (vals[i].first == curVal)
					continue;

				if (leftSize == 0 || rightSize == 0)
				{
					continue;
				}

				_STD unordered_map<int, int> leftMap;
				_STD unordered_map<int, int> rightMap;

				for (size_t c = 0; c < numClasses; ++c)
				{
					leftMap[classLabels[c]] = leftCountsVec[c];

					rightMap[classLabels[c]] = rightCountsVec[c];
				}

				double leftImpurity =
					criterion->calcFromCounts(leftMap, leftSize);

				double rightImpurity =
					criterion->calcFromCounts(rightMap, rightSize);

				double weighted =
					(leftImpurity * leftSize + rightImpurity * rightSize) /
					static_cast<double>(vals.size());

				double gain = 0.0;

				if (isChi)
				{
					double chi2 = 0.0;

					double total = static_cast<double>(vals.size());

					for (size_t c = 0; c < numClasses; ++c)
					{
						double classTotal = static_cast<double>(parentCountsVec[c]);

						double expectedLeft = classTotal * (static_cast<double>(leftSize) / total);

						double expectedRight = classTotal * (static_cast<double>(rightSize) / total);

						double observedLeft = static_cast<double>(leftCountsVec[c]);

						double observedRight = static_cast<double>(rightCountsVec[c]);

						if (expectedLeft > 0.0)
						{
							chi2 += (observedLeft - expectedLeft) * (observedLeft - expectedLeft) / expectedLeft;
						}

						if (expectedRight > 0.0)
						{
							chi2 += (observedRight - expectedRight) * (observedRight - expectedRight) / expectedRight;
						}
					}

					gain = chi2;
				}
				else
				{
					gain = parentImpurity - weighted;
				}

				if (!best.valid || gain > best.score)
				{
					best.featureIndex = feature;

					best.threshold = (curVal + vals[i].first) / 2.0;

					best.score = gain;
					best.impurity = weighted;

					best.leftSize = leftSize;
					best.rightSize = rightSize;

					best.valid = true;
				}
			}
		}

		if (best.valid)
		{
			splitDataset(
				samples,
				best.featureIndex,
				best.threshold,
				best.left,
				best.right
			);
		}

		return best;
	}

	bool DecisionTree::isPure(
		const _STD vector<Sample>& samples)
	{
		if (samples.empty())
			return true;

		const int label =
			samples[0].label;

		for (const auto& s : samples)
		{
			if (s.label != label)
				return false;
		}

		return true;
	}

	int DecisionTree::majorityClass(
		const _STD vector<Sample>& samples)
	{
		if (samples.empty())
			throw _STD runtime_error(
				"majorityClass(): empty samples"
			);

		_STD unordered_map<int, int> counts;

		for (const auto& s : samples)
			counts[s.label]++;

		int bestClass = counts.begin()->first;
		int bestCount = counts.begin()->second;

		for (const auto& kv : counts)
		{
			if (kv.second > bestCount)
			{
				bestClass = kv.first;
				bestCount = kv.second;
			}
		}

		return bestClass;
	}

	double DecisionTree::calculateImpurity(
		const _STD vector<Sample>& samples)
	{
		if (samples.empty())
			return 0.0;

		return criterion->calc(
			extractLabels(samples)
		);
	}

	_STD vector<int> DecisionTree::extractLabels(
		const _STD vector<Sample>& samples)
	{
		_STD vector<int> labels;

		labels.reserve(samples.size());

		for (const auto& s : samples)
			labels.push_back(s.label);

		return labels;
	}

	void DecisionTree::splitDataset(
		const _STD vector<Sample>& samples,
		size_t feature,
		double threshold,
		_STD vector<Sample>& left,
		_STD vector<Sample>& right)
	{
		left.clear();
		right.clear();

		for (const auto& sample : samples)
		{
			if (feature >= sample.features.size())
				continue;

			double value =
				sample.features[feature];

			if (isInvalidValue(value))
				continue;

			if (value <= threshold)
			{
				left.push_back(sample);
			}
			else
			{
				right.push_back(sample);
			}
		}
	}

	int DecisionTree::predictSample(
		const _STD vector<double>& sample)
	{
		auto current = tree->root();

		while (current.current)
		{
			if (current->isLeaf)
				return current->predictedClass;

			if (current->featureIndex >= sample.size())
				return current->predictedClass;

			double value =
				sample[current->featureIndex];

			if (isInvalidValue(value))
				return current->predictedClass;

			if (value <= current->threshold)
			{
				current.current =
					current.current->getLeft();
			}
			else
			{
				current.current =
					current.current->getRight();
			}
		}

		return -1;
	}

	void DecisionTree::fit(
		const _STD vector<Sample>& train,
		const _STD vector<Sample>& test)
	{
		(void)test;

		if (train.empty())
			return;

		tree->clear();

		// reset node id counter and create root
		currentNodeId = 0;
		_DTNodeData rootData(
			currentNodeId,
			0,
			0.0,
			0.0,
			calculateImpurity(train),
			train.size(),
			majorityClass(train),
			false
		);

		auto root =
			tree->append(rootData);

		buildTreeRecursive(
			root,
			train,
			1
		);
	}

	_STD vector<int> DecisionTree::predict(
		const _STD vector<Sample>& data)
	{
		_STD vector<int> result;

		result.reserve(data.size());

		for (const auto& sample : data)
		{
			result.push_back(
				predictSample(sample.features)
			);
		}

		return result;
	}

	const CStructure& DecisionTree::getStructure() const
	{
		return *tree;
	}
}