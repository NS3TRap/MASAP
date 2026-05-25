#include "gtest/gtest.h"
#include <string>
#include <masap/decisiontree/DecisionTree.hpp>
#include <masap/linkedtreeserializer/LinkedTreeSerializer.hpp>
#include <masap/capo/CAPO.hpp>
#include <masap/structures/LinkedTree.hpp>

#include <vector>
#include <fstream>
#include <sstream>
#include <random>
#include <algorithm>
#include <stdexcept>

using namespace masap::mlmodel::decisiontree;
using namespace masap::serialization::linkedtreeserializer;
using namespace masap::analyzers::capo;
using namespace masap::interfaces::mlmodel;
using namespace masap::structures::linkedtree;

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

class CAPO_Iris_Test : public ::testing::Test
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

TEST(CAPOTests, TrainSerializeAndAnalyze) {
    // original small synthetic test (kept)
    _STD vector<Sample> train;
    _STD vector<Sample> test;

    train.emplace_back(_STD vector<double>{0.0}, 0);
    train.emplace_back(_STD vector<double>{0.1}, 0);
    train.emplace_back(_STD vector<double>{1.0}, 1);
    train.emplace_back(_STD vector<double>{1.1}, 1);

    test.emplace_back(_STD vector<double>{0.05}, 0);
    test.emplace_back(_STD vector<double>{1.05}, 1);

    DecisionTree tree; // default
    EXPECT_NO_THROW(tree.fit(train, test));

    const CStructure& structRef = tree.getStructure();

    using DTNode = masap::mlmodel::decisiontree::_DTNodeData;
    const LinkedTree<DTNode>* treePtr = dynamic_cast<const LinkedTree<DTNode>*>(&structRef);

    ASSERT_NE(treePtr, nullptr);

    LinkedTreeSerializer serializer;
    auto layered = serializer.Serialize(*treePtr);

    _STD vector<Sample> capoSamples;
    capoSamples.emplace_back(_STD vector<double>{0.05}, 0);

    CAPO capo;
    auto res = capo.Analyze(layered, capoSamples);

    _STD cout << "CAPO Analysis Result:\n" << res << _STD endl;
    EXPECT_TRUE(res.find("\"error\"") == _STD string::npos);
    EXPECT_TRUE(res.find("\"targetClass\"") != _STD string::npos);
    EXPECT_TRUE(res.find("\"efficiency\"") != _STD string::npos);
    EXPECT_TRUE(res.find("\"importantFeature\"") != _STD string::npos);
    EXPECT_TRUE(res.find("\"path\"") != _STD string::npos);
}

TEST_F(CAPO_Iris_Test, AnalyzeIrisDecisionTree) {
    // Ensure dataset loaded
    ASSERT_FALSE(train.empty());
    ASSERT_FALSE(test.empty());

    // Train decision tree on Iris
    DecisionTree tree("gini", 15, 2);
    EXPECT_NO_THROW(tree.fit(train, test));

    const CStructure& structRef = tree.getStructure();

    using DTNode = masap::mlmodel::decisiontree::_DTNodeData;
    const LinkedTree<DTNode>* treePtr = dynamic_cast<const LinkedTree<DTNode>*>(&structRef);

    ASSERT_NE(treePtr, nullptr);

    LinkedTreeSerializer serializer;
    auto layered = serializer.Serialize(*treePtr);

    // Use first few test samples for CAPO analysis
    _STD vector<Sample> capoSamples;
    for (size_t i = 0; i < _STD min<size_t>(3, test.size()); ++i)
        capoSamples.push_back(test[i]);

    CAPO capo;
    auto res = capo.Analyze(layered, capoSamples);

    _STD cout << "CAPO (Iris) Analysis Result:\n" << res << _STD endl;

    EXPECT_TRUE(res.find("\"error\"") == _STD string::npos);
    EXPECT_TRUE(res.find("\"targetClass\"") != _STD string::npos);
    EXPECT_TRUE(res.find("\"efficiency\"") != _STD string::npos);
    EXPECT_TRUE(res.find("\"importantFeature\"") != _STD string::npos);
    EXPECT_TRUE(res.find("\"path\"") != _STD string::npos);
}