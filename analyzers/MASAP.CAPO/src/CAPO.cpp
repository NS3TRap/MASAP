#include <masap/capo/CAPO.hpp>

namespace masap::analyzers::capo
{
    _STD unordered_map<size_t, NodeMetaData> CAPO::BuildNodeMap(const LayeredTree& tree) {
        _STD unordered_map<size_t, NodeMetaData> map;

        for (const auto& level : tree)
        {
            for (const auto& node : level)
            {
                map[node.id] = node;
            }
        }

        return map;
    }

    _STD vector<NodeMetaData> CAPO::BuildPathToLeaf(const _STD unordered_map<size_t, NodeMetaData>& nodes, size_t leafId) {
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

            // if current has no parent -> reached root, stop
            if (parentMap.find(current) == parentMap.end())
                break;

            current = parentMap.at(current);
        }

        _STD reverse(path.begin(), path.end());

        return path;
    }

    double CAPO::CalculateCost(
        const Sample& sample,
        const NodeMetaData& node)
    {
        if (node.featureIndex < 0 ||
            node.featureIndex >= sample.features.size())
        {
            return 0.0;
        }

        double xi = sample.features[node.featureIndex];

        return _STD abs(xi - node.threshold);
    }

    _STD string CAPO::Analyze(
        const vecNodeMetaData& tree,
        const _STD vector<Sample>& samples)
    {
        if (tree.empty() || samples.empty())
            return "Empty input";

        const auto nodeMap = BuildNodeMap(tree);

        const Sample& currentSample = samples.front();

        int currentClass = currentSample.label;

        _STD vector<NodeMetaData> candidateLeaves;

        // 1. Найти листья y > y_current
        for (const auto& [id, node] : nodeMap)
        {
            if (node.isLeaf &&
                node.predictedClass > currentClass)
            {
                candidateLeaves.push_back(node);
            }
        }

        if (candidateLeaves.empty())
            return "No better leaf found";

        PathInfo bestPath;

        // 2-4. Анализ путей
        for (const auto& leaf : candidateLeaves)
        {
            auto path = BuildPathToLeaf(nodeMap, leaf.id);

            PathInfo info;

            info.targetClass = leaf.predictedClass;

            _STD unordered_map<int, bool> passedFeatures;

            for (const auto& node : path)
            {
                if (node.isLeaf)
                    continue;

                double cost = CalculateCost(currentSample, node);

                bool alreadyPassed =
                    passedFeatures.find(node.featureIndex) != passedFeatures.end();

                info.steps.push_back({
                    node,
                    cost,
                    alreadyPassed
                    });

                // учитываем стоимость только первого изменения
                if (!alreadyPassed)
                {
                    info.totalCost += cost;
                    passedFeatures[node.featureIndex] = true;
                }
            }

            double deltaY =
                static_cast<double>(
                    leaf.predictedClass - currentClass);

            if (info.totalCost > 0.0)
            {
                // 3. path_eff = Δy / Σcost_i
                info.efficiency = deltaY / info.totalCost;
            }

            // Определение самого важного признака
            //
            // Берём:
            // 1) самый близкий к корню
            // 2) который ещё НЕ был изменён ранее
            // 3) с максимальным вкладом в стоимость

            double maxCost = -1.0;

            for (const auto& step : info.steps)
            {
                if (step.passed)
                    continue;

                if (step.cost > maxCost)
                {
                    maxCost = step.cost;
                    info.importantFeature =
                        step.node.featureIndex;
                }
            }

            // 4. Выбор оптимального пути
            if (info.efficiency > bestPath.efficiency)
            {
                bestPath = info;
            }
        }

        if (bestPath.steps.empty())
            return "No valid path";

        _STD string result;

        result += "Optimal path found\n";
        result += "Target class: "
            + _STD to_string(bestPath.targetClass) + "\n";

        result += "Efficiency: "
            + _STD to_string(bestPath.efficiency) + "\n";

        result += "Important feature: "
            + _STD to_string(bestPath.importantFeature) + "\n";

        result += "\nPath:\n";

        for (const auto& step : bestPath.steps)
        {
            result +=
                "Feature "
                + _STD to_string(step.node.featureIndex)
                + " threshold="
                + _STD to_string(step.node.threshold)
                + " cost="
                + _STD to_string(step.cost);

            if (step.passed)
            {
                result += " (already modified)";
            }

            result += "\n";
        }

        return result;
    }
}