#include <masap/linkedtreeserializer/LinkedTreeSerializer.hpp>
#include <queue>
#include <unordered_map>
#include <limits>
#include <algorithm>

namespace masap::serialization::linkedtreeserializer
{
    using Nodeptr = typename LinkedTree<_DTNodeData>::_Nodeptr;

    _STD vector<_STD vector<NodeMetaData>>
        LinkedTreeSerializer::Serialize(const LinkedTree<_DTNodeData>& tree)
    {
        _STD vector<_STD vector<NodeMetaData>> result;

        auto rootIt = tree.croot();
        Nodeptr root = rootIt.current;

        if (!root)
            return result;

        struct QueueItem
        {
            Nodeptr node;
            size_t id;
            size_t depth;
        };

        std::queue<QueueItem> q;
        _STD unordered_map<Nodeptr, size_t> idMap;

        size_t nextId = 0;

        q.push({ root, nextId++, 0 });
        idMap[root] = 0;

        while (!q.empty())
        {
            auto current = q.front();
            q.pop();

            const auto& value = current.node->getValue();

            if (result.size() <= current.depth)
                result.resize(current.depth + 1);

            NodeMetaData meta{};

            meta.id = current.id;
            meta.depth = current.depth;

            meta.isLeaf = value.isLeaf;
            meta.featureIndex = static_cast<int>(value.featureIndex);
            meta.threshold = value.threshold;
            meta.predictedClass = value.predictedClass;

            meta.leftChild = std::numeric_limits<size_t>::max();
            meta.rightChild = std::numeric_limits<size_t>::max();

            if (current.node->getLeft())
            {
                Nodeptr left = current.node->getLeft();

                auto lit = idMap.find(left);
                size_t leftId;
                if (lit == idMap.end()) {
                    leftId = nextId++;
                    idMap[left] = leftId;
                    q.push({ left, leftId, current.depth + 1 });
                } else {
                    leftId = lit->second;
                }

                meta.leftChild = leftId;
            }

            if (current.node->getRight())
            {
                Nodeptr right = current.node->getRight();

                auto rit = idMap.find(right);
                size_t rightId;
                if (rit == idMap.end()) {
                    rightId = nextId++;
                    idMap[right] = rightId;
                    q.push({ right, rightId, current.depth + 1 });
                } else {
                    rightId = rit->second;
                }

                meta.rightChild = rightId;
            }

            result[current.depth].push_back(meta);
        }

        return result;
    }

    LinkedTree<_DTNodeData> LinkedTreeSerializer::Deserialize(const _STD vector<_STD vector<NodeMetaData>>& data) {
        LinkedTree<_DTNodeData> tree(DT_UTILS_TREE_COMPARATOR);

        if (data.empty() || data[0].empty())
            return tree;

        using Iterator = typename LinkedTree<_DTNodeData>::iterator;

        struct PendingNode
        {
            NodeMetaData meta;
            Iterator it;
        };

        _STD unordered_map<size_t, PendingNode> nodes;
        _STD unordered_map<size_t, NodeMetaData> metaById;

        // build id->meta map for O(1) lookup and validate uniqueness
        for (const auto& level : data) {
            for (const auto& m : level) {
                // prefer first occurrence if duplicates; skip duplicates
                if (metaById.find(m.id) == metaById.end())
                    metaById[m.id] = m;
            }
        }

        // ROOT: find any node with depth == 0; prefer data[0][0]
        const NodeMetaData* rootMetaPtr = nullptr;
        for (const auto &m : data[0]) { rootMetaPtr = &m; break; }
        if (!rootMetaPtr) return tree; // defensive
        const NodeMetaData& rootMeta = *rootMetaPtr;

        _DTNodeData rootData(
            rootMeta.id,
            static_cast<size_t>(rootMeta.featureIndex),
            rootMeta.threshold,
            0.0,
            0.0,
            0,
            rootMeta.predictedClass,
            rootMeta.isLeaf
        );

        auto rootIt = tree.append(rootData);
        nodes[rootMeta.id] = { rootMeta, rootIt };

        // Iterate levels in increasing depth and attach children
        for (size_t depth = 0; depth < data.size(); ++depth)
        {
            for (const auto& parentMeta : data[depth])
            {
                auto parentFound = nodes.find(parentMeta.id);

                if (parentFound == nodes.end())
                    continue; // parent not yet created

                auto parentIt = parentFound->second.it;

                // LEFT
                if (parentMeta.leftChild != std::numeric_limits<size_t>::max())
                {
                    size_t childId = parentMeta.leftChild;

                    auto mit = metaById.find(childId);
                    if (mit == metaById.end()) continue; // missing meta

                    // avoid inserting same child twice
                    if (nodes.find(childId) == nodes.end()) {
                        const NodeMetaData& childMeta = mit->second;
                        _DTNodeData nd(
                            childMeta.id,
                            static_cast<size_t>(childMeta.featureIndex),
                            childMeta.threshold,
                            0.0,
                            0.0,
                            0,
                            childMeta.predictedClass,
                            childMeta.isLeaf
                        );

                        auto childIt = tree.insert(
                            parentIt,
                            nd,
                            LinkedTree<_DTNodeData>::LEFT
                        );

                        nodes[childMeta.id] = { childMeta, childIt };
                    }
                }

                // RIGHT
                if (parentMeta.rightChild != std::numeric_limits<size_t>::max())
                {
                    size_t childId = parentMeta.rightChild;

                    auto mit = metaById.find(childId);
                    if (mit == metaById.end()) continue;

                    if (nodes.find(childId) == nodes.end()) {
                        const NodeMetaData& childMeta = mit->second;
                        _DTNodeData nd(
                            childMeta.id,
                            static_cast<size_t>(childMeta.featureIndex),
                            childMeta.threshold,
                            0.0,
                            0.0,
                            0,
                            childMeta.predictedClass,
                            childMeta.isLeaf
                        );

                        auto childIt = tree.insert(
                            parentIt,
                            nd,
                            LinkedTree<_DTNodeData>::RIGHT
                        );

                        nodes[childMeta.id] = { childMeta, childIt };
                    }
                }
            }
        }

        return tree;
    }
}