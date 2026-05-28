#define NOMINMAX
#include "gtest/gtest.h"
#include <masap/linkedtreejsonserializer/LinkedTreeJSONSerializer.hpp>
#include <masap/randomforest/RandomForest.hpp>
#include <masap/structures/LinkedTree.hpp>

using namespace masap::serialization::linkedtreejsonserializer;
using namespace masap::structures::linkedtree;
using namespace masap::mlmodel::decisiontree;
using namespace masap::mlmodel::randomforest;
using namespace masap::schemes;

TEST(LinkedTreeJSONSerializer, EmptyTree)
{
    LinkedTree<_DTNodeData> tree(DT_UTILS_TREE_COMPARATOR);

    LinkedTreeJSONSerializer ser;

    auto json = ser.Serialize(tree);

    EXPECT_TRUE(json.empty());

    auto tree2 = ser.Deserialize(json);

    EXPECT_TRUE(tree2.empty());
}

TEST(LinkedTreeJSONSerializer, RoundTripSmallTree)
{
    LinkedTree<_DTNodeData> tree(DT_UTILS_TREE_COMPARATOR);

    _DTNodeData root(
        0,
        0,
        0.5,
        0.0,
        0.0,
        1,
        -1,
        false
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

    tree.insert(
        rootIt,
        left,
        LinkedTree<_DTNodeData>::LEFT
    );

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

    tree.insert(
        rootIt,
        right,
        LinkedTree<_DTNodeData>::RIGHT
    );

    LinkedTreeJSONSerializer ser;

    auto serialized1 = ser.Serialize(tree);

    ASSERT_FALSE(serialized1.empty());

    auto tree2 = ser.Deserialize(serialized1);

    auto serialized2 = ser.Serialize(tree2);

    ASSERT_EQ(
        serialized1.size(),
        serialized2.size()
    );

    for (size_t i = 0; i < serialized1.size(); ++i)
    {
        const auto& a = serialized1[i];
        const auto& b = serialized2[i];

        EXPECT_EQ(a["id"], b["id"]);
        EXPECT_EQ(a["featureIndex"], b["featureIndex"]);
        EXPECT_DOUBLE_EQ(a["threshold"], b["threshold"]);
        EXPECT_EQ(a["predictedClass"], b["predictedClass"]);
        EXPECT_EQ(a["isLeaf"], b["isLeaf"]);
        EXPECT_EQ(a["leftChild"], b["leftChild"]);
        EXPECT_EQ(a["rightChild"], b["rightChild"]);
    }
}

TEST(DecisionTreeJSONSerializer, SerializeTrainedDecisionTree)
{
    _STD vector<Sample> train;

    train.emplace_back(_STD vector<double>{0.1, 0.2},0);
    train.emplace_back(_STD vector<double>{1.2, 0.1},0);
    train.emplace_back(_STD vector<double>{1.0, 1.1},1);
    train.emplace_back(_STD vector<double>{1.2, 1.3},1);

    DecisionTree dt;

    dt.fit(train, {});

    const CStructure& cs = dt.getStructure();

    const auto* ltPtr = dynamic_cast<const LinkedTree<_DTNodeData>*>(&cs);
    ASSERT_NE(ltPtr, nullptr);

    LinkedTreeJSONSerializer ser;

    auto serialized = ser.Serialize(*ltPtr);

    ASSERT_FALSE(serialized.empty());

    auto tree2 = ser.Deserialize(serialized);

    DecisionTree dt2(&tree2);
    dt.predict(train);
    auto serialized2 = ser.Serialize(tree2);

    ASSERT_EQ(
        serialized.size(),
        serialized2.size()
    );

    for (size_t i = 0; i < serialized.size(); ++i)
    {
        const auto& a = serialized[i];
        const auto& b = serialized2[i];

        EXPECT_EQ(a["id"], b["id"]);
        EXPECT_EQ(a["featureIndex"], b["featureIndex"]);
        EXPECT_DOUBLE_EQ(a["threshold"], b["threshold"]);
        EXPECT_EQ(a["predictedClass"], b["predictedClass"]);
        EXPECT_EQ(a["isLeaf"], b["isLeaf"]);
        EXPECT_EQ(a["leftChild"], b["leftChild"]);
        EXPECT_EQ(a["rightChild"], b["rightChild"]);
    }
}

TEST(RandomForestJSONSerializer, SerializeTrainedRandomForest)
{
    _STD vector<Sample> train;

    train.emplace_back(_STD vector<double>{0.1, 0.2},0);
    train.emplace_back(_STD vector<double>{1.2, 0.1},0);
    train.emplace_back(_STD vector<double>{1.0, 1.1},1);
    train.emplace_back(_STD vector<double>{1.2, 1.3},1);

    RandomForest rf(
        3,
        "gini",
        5,
        2
    );

    rf.fit(train, {});

    const _STD vector<
        _STD reference_wrapper<const CStructure>
    >& forestStructure = rf.getStructure();

    ASSERT_FALSE(forestStructure.empty());

    ASSERT_EQ(
        forestStructure.size(),
        3
    );

    LinkedTreeJSONSerializer serializer;

    for (size_t treeIndex = 0;
        treeIndex < forestStructure.size();
        ++treeIndex)
    {
        const CStructure& cs =
            forestStructure[treeIndex];

        const auto* ltPtr = dynamic_cast<const LinkedTree<_DTNodeData>*>(&cs);

        ASSERT_NE(ltPtr, nullptr);

        auto serialized =
            serializer.Serialize(*ltPtr);

        ASSERT_FALSE(serialized.empty());

        auto restoredTree =
            serializer.Deserialize(serialized);

        auto serialized2 =
            serializer.Serialize(restoredTree);

        ASSERT_EQ(
            serialized.size(),
            serialized2.size()
        );

        for (size_t i = 0;
            i < serialized.size();
            ++i)
        {
            const auto& a = serialized[i];
            const auto& b = serialized2[i];

            EXPECT_EQ(a["id"], b["id"]);

            EXPECT_EQ(
                a["featureIndex"],
                b["featureIndex"]
            );

            EXPECT_DOUBLE_EQ(
                a["threshold"],
                b["threshold"]
            );

            EXPECT_EQ(
                a["predictedClass"],
                b["predictedClass"]
            );

            EXPECT_EQ(
                a["isLeaf"],
                b["isLeaf"]
            );

            EXPECT_EQ(
                a["leftChild"],
                b["leftChild"]
            );

            EXPECT_EQ(
                a["rightChild"],
                b["rightChild"]
            );
        }
    }
}