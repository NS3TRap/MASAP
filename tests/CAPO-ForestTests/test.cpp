#include "gtest/gtest.h"
#include <masap/randomforest/RandomForest.hpp>
#include <masap/linkedtreeserializer/LinkedTreeSerializer.hpp>
#include <masap/capo-forest/CAPO-Forest.hpp>
#include <masap/structures/LinkedTree.hpp>

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <random>
#include <algorithm>
#include <stdexcept>

using namespace masap::mlmodel::randomforest;
using namespace masap::serialization::linkedtreeserializer;
using namespace masap::analyzers::capo_forest;
using namespace masap::interfaces::mlmodel;
using namespace masap::structures::linkedtree;
using namespace masap::mlmodel::decisiontree; // for DTNode type

_STD vector<Sample> loadIrisDataset(
    const _STD string& path)
{
    _STD vector<Sample> dataset;

    _STD ifstream file(path);

    if (!file.is_open())
        throw _STD runtime_error(
            "Cannot open Iris dataset"
        );

    _STD string line;

    // skip header
    _STD getline(file, line);

    while (_STD getline(file, line))
    {
        if (line.empty())
            continue;

        _STD stringstream ss(line);

        _STD string token;

        //
        // SKIP ID
        //
        _STD getline(ss, token, ',');

        _STD vector<double> features;

        //
        // READ 4 FEATURES
        //
        for (int i = 0; i < 4; ++i)
        {
            _STD getline(ss, token, ',');

            features.push_back(
                _STD stod(token)
            );
        }

        //
        // LABEL
        //
        _STD getline(ss, token, ',');

        int label = -1;

        if (token == "Iris-setosa")
        {
            label = 0;
        }
        else if (token == "Iris-versicolor")
        {
            label = 1;
        }
        else if (token == "Iris-virginica")
        {
            label = 2;
        }
        else
        {
            continue;
        }

        dataset.emplace_back(
            features,
            label
        );
    }

    return dataset;
}

static void trainTestSplit(
    _STD vector<Sample> data,
    _STD vector<Sample>& train,
    _STD vector<Sample>& test,
    double trainRatio = 0.8)
{
    _STD mt19937 rng(50);

    _STD shuffle(data.begin(), data.end(), rng);

    size_t trainSize =
        static_cast<size_t>(data.size() * trainRatio);

    train.assign(
        data.begin(),
        data.begin() + trainSize
    );

    test.assign(
        data.begin() + trainSize,
        data.end()
    );
}

class CAPOForest_Iris_Test : public ::testing::Test
{
protected:
    _STD vector<Sample> data;
    _STD vector<Sample> train;
    _STD vector<Sample> test;

    void SetUp() override
    {
        data = loadIrisDataset("Iris.csv");
        trainTestSplit(data, train, test);
    }
};

TEST(CAPO_ForestTests, TrainSerializeAndAnalyzeForest) {
    // Build a tiny dataset: one feature that separates two classes
    _STD vector<Sample> train;
    _STD vector<Sample> test;

    train.emplace_back(_STD vector<double>{0.0}, 0);
    train.emplace_back(_STD vector<double>{0.1}, 0);
    train.emplace_back(_STD vector<double>{0.2}, 0);
    train.emplace_back(_STD vector<double>{0.9}, 1);
    train.emplace_back(_STD vector<double>{1.0}, 1);
    train.emplace_back(_STD vector<double>{1.1}, 1);

    // use a small test set (can be empty)
    test.emplace_back(_STD vector<double>{0.05}, 0);
    test.emplace_back(_STD vector<double>{1.05}, 1);

    // Train RandomForest
    RandomForest rf(3, "gini", 5, 2);
    EXPECT_NO_THROW(rf.fit(train, test));

    // Get forest structure (vector of CStructure references)
    const _STD vector<_STD reference_wrapper<const CStructure>>& forestStruct = rf.getStructure();

    // Serialize each tree to layered NodeMetaData (vec3: forest -> layers -> nodes)
    LinkedTreeSerializer serializer;

    using DTNode = masap::mlmodel::decisiontree::_DTNodeData;

    _STD vector<_STD vector<_STD vector<NodeMetaData>>> forestMeta;
    forestMeta.reserve(forestStruct.size());

    for (const auto& ref : forestStruct) {
        const CStructure& structRef = ref.get();

        const LinkedTree<DTNode>* treePtr = dynamic_cast<const LinkedTree<DTNode>*>(&structRef);
        ASSERT_NE(treePtr, nullptr);

        auto layered = serializer.Serialize(*treePtr);
        forestMeta.push_back(layered);
    }

    // Prepare a sample for CAPO (current sample with class 0)
    _STD vector<Sample> capoSamples;
    capoSamples.emplace_back(_STD vector<double>{0.05}, 0);

    // Analyze with CAPOForest
    CAPOForest capo(forestMeta.size());
    auto res = capo.Analyze(forestMeta, capoSamples);

    _STD cout << "CAPO Forest Analysis Result:\n" << res << _STD endl;
    // Ensure analyzer produced a meaningful result
    EXPECT_TRUE(res.find("\"error\"") == _STD string::npos);
    EXPECT_TRUE(res.find("\"bestFeature\"") != _STD string::npos);
    EXPECT_TRUE(res.find("\"votes\"") != _STD string::npos);
    EXPECT_TRUE(res.find("\"trees\"") != _STD string::npos);
}

TEST_F(CAPOForest_Iris_Test, AnalyzeIrisRandomForest) {
    // Ensure dataset loaded
    ASSERT_FALSE(train.empty());
    ASSERT_FALSE(test.empty());

    // Train RandomForest on Iris
    RandomForest rf(15, "gini", 5, 2);
    EXPECT_NO_THROW(rf.fit(train, test));

    // Get forest structure
    const _STD vector<_STD reference_wrapper<const CStructure>>& forestStruct = rf.getStructure();

    LinkedTreeSerializer serializer;
    _STD vector<_STD vector<_STD vector<NodeMetaData>>> forestMeta;
    forestMeta.reserve(forestStruct.size());

    using DTNode = masap::mlmodel::decisiontree::_DTNodeData;

    for (const auto& ref : forestStruct) {
        const CStructure& structRef = ref.get();
        const LinkedTree<DTNode>* treePtr = dynamic_cast<const LinkedTree<DTNode>*>(&structRef);
        ASSERT_NE(treePtr, nullptr);

        auto layered = serializer.Serialize(*treePtr);
        forestMeta.push_back(layered);
    }

    // Use a few test samples for CAPOForest
    _STD vector<Sample> capoSamples;
    for (size_t i = 0; i < _STD min<size_t>(5, test.size()); ++i)
        capoSamples.push_back(test[i]);

    // Analyze with CAPOForest
    CAPOForest capo(forestMeta.size());
    auto res = capo.Analyze(forestMeta, capoSamples);

    _STD cout << "CAPO Forest (Iris) Analysis Result:\n" << res << _STD endl;

    EXPECT_TRUE(res.find("\"error\"") == _STD string::npos);
    EXPECT_TRUE(res.find("\"bestFeature\"") != _STD string::npos);
    EXPECT_TRUE(res.find("\"votes\"") != _STD string::npos);
    EXPECT_TRUE(res.find("\"trees\"") != _STD string::npos);
}