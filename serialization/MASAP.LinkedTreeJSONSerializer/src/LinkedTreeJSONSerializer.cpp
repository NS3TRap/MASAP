#include <masap/linkedtreejsonserializer/LinkedTreeJSONSerializer.hpp>

namespace masap::serialization::linkedtreejsonserializer
{
    nlohmann::json LinkedTreeJSONSerializer::Serialize(
        const LinkedTree<_DTNodeData>& tree)
    {
        nlohmann::json result = nlohmann::json::array();

        auto rootIt = tree.croot();
        Nodeptr root = rootIt.current;

        if (!root)
            return result;

        struct QueueItem
        {
            Nodeptr node;
            size_t id;
        };

        std::queue<QueueItem> q;
        std::unordered_map<Nodeptr, size_t> idMap;

        size_t nextId = 0;

        q.push({ root, nextId });
        idMap[root] = nextId++;

        while (!q.empty())
        {
            auto current = q.front();
            q.pop();

            nlohmann::json jsonNode;

            const auto& value = current.node->getValue();

            SerializeNode(value, jsonNode);

            jsonNode["id"] = current.id;

            jsonNode["leftChild"] =
                std::numeric_limits<size_t>::max();

            jsonNode["rightChild"] =
                std::numeric_limits<size_t>::max();

            if (current.node->getLeft())
            {
                Nodeptr left = current.node->getLeft();

                auto lit = idMap.find(left);

                size_t leftId;

                if (lit == idMap.end())
                {
                    leftId = nextId++;

                    idMap[left] = leftId;

                    q.push({ left, leftId });
                }
                else
                {
                    leftId = lit->second;
                }

                jsonNode["leftChild"] = leftId;
            }

            if (current.node->getRight())
            {
                Nodeptr right = current.node->getRight();

                auto rit = idMap.find(right);

                size_t rightId;

                if (rit == idMap.end())
                {
                    rightId = nextId++;

                    idMap[right] = rightId;

                    q.push({ right, rightId });
                }
                else
                {
                    rightId = rit->second;
                }

                jsonNode["rightChild"] = rightId;
            }

            result.push_back(jsonNode);
        }

        return result;
    }

    LinkedTree<_DTNodeData> LinkedTreeJSONSerializer::Deserialize(
        const nlohmann::json& data)
    {
        LinkedTree<_DTNodeData> tree(DT_UTILS_TREE_COMPARATOR);

        if (!data.is_array() || data.empty())
            return tree;

        using Iterator = typename LinkedTree<_DTNodeData>::iterator;

        struct PendingNode
        {
            nlohmann::json meta;
            Iterator it;
        };

        std::unordered_map<size_t, PendingNode> nodes;
        std::unordered_map<size_t, nlohmann::json> metaById;

        // build id -> json map
        for (const auto& node : data)
        {
            if (!node.contains("id"))
                continue;

            size_t id = node["id"];

            if (metaById.find(id) == metaById.end())
                metaById[id] = node;
        }

        // root = first element
        const auto& rootJson = data[0];

        _DTNodeData rootData = DeserializeNode(rootJson);

        auto rootIt = tree.append(rootData);

        size_t rootId = rootJson["id"];

        nodes[rootId] = { rootJson, rootIt };

        std::queue<size_t> q;

        q.push(rootId);

        while (!q.empty())
        {
            size_t parentId = q.front();
            q.pop();

            auto parentFound = nodes.find(parentId);

            if (parentFound == nodes.end())
                continue;

            auto parentIt = parentFound->second.it;

            const auto& parentJson = parentFound->second.meta;

            // LEFT
            if (parentJson.contains("leftChild"))
            {
                size_t leftId = parentJson["leftChild"];

                if (leftId != std::numeric_limits<size_t>::max())
                {
                    auto mit = metaById.find(leftId);

                    if (mit != metaById.end() &&
                        nodes.find(leftId) == nodes.end())
                    {
                        _DTNodeData leftData =
                            DeserializeNode(mit->second);

                        auto leftIt = tree.insert(
                            parentIt,
                            leftData,
                            LinkedTree<_DTNodeData>::LEFT
                        );

                        nodes[leftId] =
                        {
                            mit->second,
                            leftIt
                        };

                        q.push(leftId);
                    }
                }
            }

            // RIGHT
            if (parentJson.contains("rightChild"))
            {
                size_t rightId = parentJson["rightChild"];

                if (rightId != std::numeric_limits<size_t>::max())
                {
                    auto mit = metaById.find(rightId);

                    if (mit != metaById.end() &&
                        nodes.find(rightId) == nodes.end())
                    {
                        _DTNodeData rightData =
                            DeserializeNode(mit->second);

                        auto rightIt = tree.insert(
                            parentIt,
                            rightData,
                            LinkedTree<_DTNodeData>::RIGHT
                        );

                        nodes[rightId] =
                        {
                            mit->second,
                            rightIt
                        };

                        q.push(rightId);
                    }
                }
            }
        }

        return tree;
    }

    void LinkedTreeJSONSerializer::SerializeNode(
        const _DTNodeData& nodeData,
        nlohmann::json& jsonNode)
    {
        jsonNode["featureIndex"] =
            nodeData.featureIndex;

        jsonNode["threshold"] =
            nodeData.threshold;

        jsonNode["predictedClass"] =
            nodeData.predictedClass;

        jsonNode["isLeaf"] =
            nodeData.isLeaf;
    }

    _DTNodeData LinkedTreeJSONSerializer::DeserializeNode(const nlohmann::json& jsonNode) {
        // Проверяем существование поля featureIndex
        size_t featureIndex = 0;
        if (jsonNode.contains("featureIndex") && !jsonNode["featureIndex"].is_null())
        {
            featureIndex = jsonNode["featureIndex"].get<size_t>();
        }

        return _DTNodeData(
            jsonNode.value("id", 0),
            featureIndex,  // Используем корректно полученное значение
            jsonNode.value("threshold", 0.0),
            0.0,
            0.0,
            0,
            jsonNode.value("predictedClass", 0),
            jsonNode.value("isLeaf", false)
        );
    }
}