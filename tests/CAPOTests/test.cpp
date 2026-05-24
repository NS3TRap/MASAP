#include "gtest/gtest.h"
#include <string>
#include <masap/decisiontree/DecisionTree.hpp>
#include <masap/linkedtreeserializer/LinkedTreeSerializer.hpp>
#include <masap/capo/CAPO.hpp>
#include <masap/structures/LinkedTree.hpp>

using namespace masap::mlmodel::decisiontree;
using namespace masap::serialization::linkedtreeserializer;
using namespace masap::analyzers::capo;
using namespace masap::interfaces::mlmodel;
using namespace masap::structures::linkedtree;

TEST(CAPOTests, TrainSerializeAndAnalyze) {
    // Build a tiny dataset: one feature that separates two classes
    _STD vector<Sample> train;
    _STD vector<Sample> test;

    train.emplace_back(_STD vector<double>{0.0}, 0);
    train.emplace_back(_STD vector<double>{0.1}, 0);
    train.emplace_back(_STD vector<double>{1.0}, 1);
    train.emplace_back(_STD vector<double>{1.1}, 1);

    // use a small test set (can be empty)
    test.emplace_back(_STD vector<double>{0.05}, 0);
    test.emplace_back(_STD vector<double>{1.05}, 1);

    // Train decision tree
    DecisionTree tree; // default
    EXPECT_NO_THROW(tree.fit(train, test));

    // Get structure and cast to LinkedTree<_DTNodeData>
    const CStructure& structRef = tree.getStructure();

    using DTNode = masap::mlmodel::decisiontree::_DTNodeData;
    const LinkedTree<DTNode>* treePtr = dynamic_cast<const LinkedTree<DTNode>*>(&structRef);

    ASSERT_NE(treePtr, nullptr);

    // Serialize tree to layered NodeMetaData
    LinkedTreeSerializer serializer;
    auto layered = serializer.Serialize(*treePtr);

    // Prepare a sample for CAPO (current sample with class 0)
    _STD vector<Sample> capoSamples;
    capoSamples.emplace_back(_STD vector<double>{0.05}, 0);

    // Analyze
    CAPO capo;
    auto res = capo.Analyze(layered, capoSamples);

	_STD cout << "CAPO Analysis Result:\n" << res << _STD endl;
    // Ensure analyzer produced a meaningful result
    EXPECT_NE(res, "Empty input");
    EXPECT_NE(res, "No better leaf found");
    EXPECT_NE(res, "No valid path");
    // Ideally should contain "Optimal path found"
    EXPECT_TRUE(res.find("Optimal path found") != _STD string::npos);
}