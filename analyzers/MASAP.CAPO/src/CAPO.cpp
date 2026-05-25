#include <masap/capo/CAPO.hpp>

namespace masap::analyzers::capo
{
    _STD unordered_map<size_t, NodeMetaData>
        CAPO::BuildNodeMap(const vecNodeMetaData& tree)
    {
        _STD unordered_map<size_t, NodeMetaData> map;

        for (const auto& level : tree)
            for (const auto& node : level)
                map[node.id] = node;

        return map;
    }

    _STD vector<NodeMetaData>CAPO::BuildPathToLeaf(const _STD unordered_map<size_t, NodeMetaData>& nodes, size_t leafId) {
        _STD vector<NodeMetaData> path;

        _STD unordered_map<size_t, size_t> parentMap;

        for (const auto& [id, node] : nodes)
        {
            if (!node.isLeaf)
            {
                parentMap[node.leftChild] = id;
                parentMap[node.rightChild] = id;
            }
        }

        size_t current = leafId;

        while (nodes.find(current) != nodes.end())
        {
            path.push_back(nodes.at(current));

            if (parentMap.find(current) == parentMap.end())
                break;

            current = parentMap.at(current);
        }

        _STD reverse(path.begin(), path.end());

        return path;
    }

    InferenceResult CAPO::Infer(
        const vecNodeMetaData& tree,
        const Sample& sample)
    {
        auto nodes = BuildNodeMap(tree);

        size_t current = 0;
        _STD vector<size_t> path;

        // SAFETY: avoid infinite loop
        for (int guard = 0; guard < 1000; ++guard)
        {
            auto it = nodes.find(current);
            if (it == nodes.end())
                break;

            const auto& node = it->second;

            path.push_back(current);

            if (node.isLeaf)
                return { current, path };

            double value = sample.features[node.featureIndex];

            current = (value < node.threshold)
                ? node.leftChild
                : node.rightChild;
        }

        return { current, path };
    }

    double CAPO::CalculateCost(
        const Sample& sample,
        const NodeMetaData& node)
    {
        if (node.featureIndex < 0 ||
            node.featureIndex >= (int)sample.features.size())
            return 0.0;

        return _STD abs(sample.features[node.featureIndex] - node.threshold);
    }

    _STD string CAPO::Analyze(
        const vecNodeMetaData& tree,
        const _STD vector<Sample>& samples)
    {
        if (tree.empty() || samples.empty())
            return R"({"error":"Empty input"})";

        const Sample& sample = samples.front();

        auto nodeMap = BuildNodeMap(tree);
        InferenceResult inf = Infer(tree, sample);

        auto leafIt = nodeMap.find(inf.leafId);
        if (leafIt == nodeMap.end())
            return R"({"error":"Invalid leaf"})";

        int currentClass = leafIt->second.predictedClass;

        _STD unordered_set<size_t> activeNodes(
            inf.path.begin(),
            inf.path.end()
        );

        _STD vector<NodeMetaData> candidateLeaves;

        for (const auto& [id, node] : nodeMap)
        {
            if (node.isLeaf &&
                node.predictedClass > currentClass)
                candidateLeaves.push_back(node);
        }

        if (candidateLeaves.empty())
            return R"({"error":"No better leaf found"})";

        PathInfo bestPath;
        bool found = false;

        for (const auto& leaf : candidateLeaves)
        {
            PathInfo info;
            info.targetClass = leaf.predictedClass;

            auto path = BuildPathToLeaf(nodeMap, leaf.id);

            _STD unordered_map<int, bool> usedFeature;
            double maxCost = -1.0;

            for (const auto& node : path)
            {
                if (node.isLeaf)
                    continue;

                // Allow modifying nodes that are currently on the active path.
                // Previously these nodes were skipped which prevented simple cases
                // (e.g. root split) from producing any valid modification steps.

                double cost = CalculateCost(sample, node);

                bool alreadyUsed =
                    usedFeature.find(node.featureIndex) != usedFeature.end();

                if (!alreadyUsed)
                {
                    info.totalCost += cost;
                    usedFeature[node.featureIndex] = true;
                }

                info.steps.push_back({ node, cost, alreadyUsed });

                if (!alreadyUsed && cost > maxCost)
                {
                    maxCost = cost;
                    info.importantFeature = node.featureIndex;
                }
            }

            if (info.steps.empty() || info.totalCost <= 0.0)
                continue;

            double deltaY =
                (double)(leaf.predictedClass - currentClass);

            info.efficiency = deltaY / info.totalCost;

            if (!found || info.efficiency > bestPath.efficiency)
            {
                bestPath = info;
                found = true;
            }
        }

        if (!found || bestPath.steps.empty())
            return R"({"error":"No valid path"})";

        _STD ostringstream json;

        json << "{";
        json << R"("targetClass":)" << bestPath.targetClass << ",";
        json << R"("efficiency":)" << bestPath.efficiency << ",";
        json << R"("importantFeature":)" << bestPath.importantFeature << ",";
        json << R"("totalCost":)" << bestPath.totalCost << ",";
        json << R"("path":[)";

        for (size_t i = 0; i < bestPath.steps.size(); ++i)
        {
            const auto& step = bestPath.steps[i];

            json << "{";
            json << R"("featureIndex":)" << step.node.featureIndex << ",";
            json << R"("threshold":)" << step.node.threshold << ",";
            json << R"("cost":)" << step.cost << ",";
            json << R"("alreadyModified":)" << step.passed;
            json << "}";

            if (i + 1 < bestPath.steps.size())
                json << ",";
        }

        json << "]}";

        return json.str();
    }
}