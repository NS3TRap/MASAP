#pragma once
#include <masap/interfaces/analysis/IAnalyzer.hpp>
#include <masap/schemes/NodeMetaData.h>

#include <queue>
#include <unordered_map>
#include <cmath>
#include <limits>

using namespace masap::interfaces::analysis;
using namespace masap::schemes;

namespace masap::analyzers::capo
{
    struct PathStep
    {
        NodeMetaData node;
        double cost;
        bool passed;
    };

    struct PathInfo
    {
        _STD vector<PathStep> steps;
        double totalCost = 0.0;
        int targetClass = -1;
        double efficiency = -_STD numeric_limits<double>::infinity();
        int importantFeature = -1;
    };

	class CAPO : public IAnalyzer<_STD vector<_STD vector<NodeMetaData>>>
	{
	private:
        using LayeredTree = _STD vector<_STD vector<NodeMetaData>>;
		using vecNodeMetaData = _STD vector<_STD vector<NodeMetaData>>;

        _STD unordered_map<size_t, NodeMetaData> BuildNodeMap(const LayeredTree& tree);
        _STD vector<NodeMetaData> BuildPathToLeaf(const _STD unordered_map<size_t, NodeMetaData>& nodes, size_t leafId);
        double CalculateCost(const Sample& sample, const NodeMetaData& node);
	public:
		CAPO() = default;
		~CAPO() = default;
		_STD string Analyze(const vecNodeMetaData&, const _STD vector<Sample>&) override;
	};
}