#include "gtest/gtest.h"
#include <masap/linkedtreeserializer/LinkedTreeSerializer.hpp>
#include <masap/randomforest/RandomForest.hpp>
#include <masap/structures/LinkedTree.hpp>

using namespace masap::serialization::linkedtreeserializer;
using namespace masap::structures::linkedtree;
using namespace masap::mlmodel::decisiontree;
using namespace masap::mlmodel::randomforest;
using namespace masap::schemes;

TEST(LinkedTreeSerializer, EmptyTree) {
    LinkedTree<_DTNodeData> tree(DT_UTILS_TREE_COMPARATOR);
    LinkedTreeSerializer ser;

    auto vec = ser.Serialize(tree);
    EXPECT_TRUE(vec.empty());

    auto tree2 = ser.Deserialize(vec);
    EXPECT_TRUE(tree2.empty());
}

TEST(LinkedTreeSerializer, RoundTripSmallTree) {
    LinkedTree<_DTNodeData> tree(DT_UTILS_TREE_COMPARATOR);

    // build simple tree: root with two leaves
    _DTNodeData root(
        0, // nodeId
        0, // featureIndex
        0.5, // threshold
        0.0, // score
        0.0, // impurity
        1, // samplesCount
        -1, // predictedClass
        false // isLeaf
    );
    auto rootIt = tree.append(root);

    _DTNodeData left(
        1,
        1,
        1.5,
        0.0,
        0.0,
        1,
        0,
        true
    );
    tree.insert(rootIt, left, LinkedTree<_DTNodeData>::InsertDirection::LEFT);

    _DTNodeData right(
        2,
        2,
        2.5,
        0.0,
        0.0,
        1,
        1,
        true
    );
    tree.insert(rootIt, right, LinkedTree<_DTNodeData>::InsertDirection::RIGHT);

    LinkedTreeSerializer ser;
    auto serialized1 = ser.Serialize(tree);
    ASSERT_FALSE(serialized1.empty());

    auto tree2 = ser.Deserialize(serialized1);
    auto serialized2 = ser.Serialize(tree2);

    // Compare sizes
    ASSERT_EQ(serialized1.size(), serialized2.size());

    for (size_t d = 0; d < serialized1.size(); ++d) {
        const auto &v1 = serialized1[d];
        const auto &v2 = serialized2[d];
        ASSERT_EQ(v1.size(), v2.size());
        for (size_t i = 0; i < v1.size(); ++i) {
            const NodeMetaData &a = v1[i];
            const NodeMetaData &b = v2[i];
            EXPECT_EQ(a.id, b.id);
            EXPECT_EQ(a.depth, b.depth);
            EXPECT_EQ(a.isLeaf, b.isLeaf);
            EXPECT_EQ(a.featureIndex, b.featureIndex);
            EXPECT_DOUBLE_EQ(a.threshold, b.threshold);
            EXPECT_EQ(a.predictedClass, b.predictedClass);
            EXPECT_EQ(a.leftChild, b.leftChild);
            EXPECT_EQ(a.rightChild, b.rightChild);
        }
    }
}

TEST(DecisionTreeSerializer, SerializeTrainedDecisionTree) {
    // Prepare a tiny training set that will produce a small tree
    _STD vector<Sample> train;
    train.emplace_back(_STD vector<double>{0.1, 0.2}, 0);
    train.emplace_back(_STD vector<double>{0.2, 0.1}, 0);
    train.emplace_back(_STD vector<double>{1.0, 1.1}, 1);
    train.emplace_back(_STD vector<double>{1.2, 1.3}, 1);

    DecisionTree dt; // default ctor
    dt.fit(train, {});

    // Extract internal structure and cast to LinkedTree<_DTNodeData>
    const CStructure& cs = dt.getStructure();
    const LinkedTree<_DTNodeData>* ltPtr = dynamic_cast<const LinkedTree<_DTNodeData>*>(&cs);
    ASSERT_NE(ltPtr, nullptr);

    LinkedTreeSerializer ser;
    auto serialized = ser.Serialize(*ltPtr);
    // We expect some nodes after training
    ASSERT_FALSE(serialized.empty());

    // Round-trip: deserialize and serialize again
    auto tree2 = ser.Deserialize(serialized);
    auto serialized2 = ser.Serialize(tree2);

    // Compare structures by metadata
    ASSERT_EQ(serialized.size(), serialized2.size());
    for (size_t d = 0; d < serialized.size(); ++d) {
        const auto& v1 = serialized[d];
        const auto& v2 = serialized2[d];
        ASSERT_EQ(v1.size(), v2.size());
        for (size_t i = 0; i < v1.size(); ++i) {
            const NodeMetaData& a = v1[i];
            const NodeMetaData& b = v2[i];
            EXPECT_EQ(a.id, b.id);
            EXPECT_EQ(a.depth, b.depth);
            EXPECT_EQ(a.isLeaf, b.isLeaf);
            EXPECT_EQ(a.featureIndex, b.featureIndex);
            EXPECT_DOUBLE_EQ(a.threshold, b.threshold);
            EXPECT_EQ(a.predictedClass, b.predictedClass);
            EXPECT_EQ(a.leftChild, b.leftChild);
            EXPECT_EQ(a.rightChild, b.rightChild);
        }
    }
}

TEST(RandomForestSerializer, SerializeTrainedRandomForest)
{
    // Небольшой синтетический датасет
    _STD vector<Sample> train;

    train.emplace_back(_STD vector<double>{0.1, 0.2},0);
    train.emplace_back(_STD vector<double>{0.2, 0.1},0);
    train.emplace_back(_STD vector<double>{1.0, 1.1},1);
    train.emplace_back(_STD vector<double>{1.2, 1.3},1);

    // Обучаем лес
    RandomForest rf(3, "gini", 5, 2);

    rf.fit(train, {});

    // Получаем сериализованный лес
    const _STD vector<_STD reference_wrapper<const CStructure>>& forestStructure = rf.getStructure();

    ASSERT_FALSE(forestStructure.empty());

    // Проверяем количество деревьев
    ASSERT_EQ(forestStructure.size(), 3);

    LinkedTreeSerializer serializer;

    // Проверяем каждое дерево отдельно
    for (size_t treeIndex = 0;
        treeIndex < forestStructure.size();
        ++treeIndex)
    {
        const CStructure& cs = forestStructure[treeIndex];

        // Проверка структуры
        const LinkedTree<_DTNodeData>* ltPtr = dynamic_cast<const LinkedTree<_DTNodeData>*>(&cs);

        ASSERT_NE(ltPtr, nullptr);

        // Сериализация
        auto serialized = serializer.Serialize(*ltPtr);

        ASSERT_FALSE(serialized.empty());

        // Десериализация
        auto restoredTree = serializer.Deserialize(serialized);

        // Повторная сериализация
        auto serialized2 = serializer.Serialize(restoredTree);

        // Проверка размеров
        ASSERT_EQ(
            serialized.size(),
            serialized2.size()
        );

        // Полная проверка содержимого
        for (size_t depth = 0;
            depth < serialized.size();
            ++depth)
        {
            const auto& level1 = serialized[depth];
            const auto& level2 = serialized2[depth];

            ASSERT_EQ(
                level1.size(),
                level2.size()
            );

            for (size_t i = 0;
                i < level1.size();
                ++i)
            {
                const NodeMetaData& a = level1[i];
                const NodeMetaData& b = level2[i];

                EXPECT_EQ(a.id, b.id);
                EXPECT_EQ(a.depth, b.depth);
                EXPECT_EQ(a.isLeaf, b.isLeaf);
                EXPECT_EQ(a.featureIndex,b.featureIndex);
                EXPECT_DOUBLE_EQ(a.threshold, b.threshold);
                EXPECT_EQ(a.predictedClass, b.predictedClass);
                EXPECT_EQ(a.leftChild, b.leftChild);
                EXPECT_EQ(a.rightChild, b.rightChild);
            }
        }
    }
}

