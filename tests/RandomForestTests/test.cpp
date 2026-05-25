#include "gtest/gtest.h"
#include "masap/randomforest/RandomForest.hpp"
#include "masap/interfaces/cstructure/CStructure.hpp"
#include <vector>
#include <fstream>
#include <sstream>
#include <random>
#include <algorithm>
#include <stdexcept>
#include <string>

using namespace masap::interfaces::cstructure;
using namespace masap::mlmodel::randomforest;
using namespace masap::interfaces::mlmodel;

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

class RandomForestTests : public ::testing::Test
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

TEST_F(RandomForestTests, ConstructFromStructure)
{
    _STD vector<_STD reference_wrapper<const CStructure>> forestStructure;
    RandomForest rf(forestStructure);

    _STD vector<Sample> data;
    auto preds = rf.predict(data);
    EXPECT_TRUE(preds.empty());

    const _STD vector<_STD reference_wrapper<const CStructure>>& restoredStructure =rf.getStructure();

    EXPECT_TRUE(restoredStructure.empty());
}

TEST_F(RandomForestTests, FitAndPredictSimple) {
	// ѕроста€ бинарна€ выборка по одному признаку
	_STD vector<Sample> train;
	_STD vector<double> f;

	f = { 0.0 }; train.push_back(Sample(f, 0));
	f = { 0.1 }; train.push_back(Sample(f, 0));
	f = { 1.0 }; train.push_back(Sample(f, 1));
	f = { 1.1 }; train.push_back(Sample(f, 1));

	RandomForest rf(5, "gini", 5, 2);
	_STD vector<Sample> test;
	// ќбучаем
	rf.fit(train, test);

	auto preds = rf.predict(train);
	// –азмер совпадает с входом и предсказани€ Ч целые метки
	ASSERT_EQ(preds.size(), train.size());
	for (auto v : preds) {
		// провер€ем, что метки принадлежит ожидаемому набору {0,1}
		EXPECT_TRUE(v == 0 || v == 1);
	}
}

TEST_F(RandomForestTests, DefaultConstructorPredictEmpty)
{
    RandomForest rf;
    _STD vector<Sample> data;
    auto preds = rf.predict(data);
    EXPECT_TRUE(preds.empty());
    const _STD vector<_STD reference_wrapper<const CStructure>>& structure = rf.getStructure();
    EXPECT_TRUE(structure.empty());
}

TEST_F(RandomForestTests, TrainPredictIris) {
    // Ensure dataset loaded
    ASSERT_FALSE(train.empty());
    ASSERT_FALSE(test.empty());

    RandomForest rf(15, "gini", 3, 2);
    rf.fit(train, test);

    auto preds = rf.predict(test);
    ASSERT_EQ(preds.size(), test.size());

    size_t correct = 0;
    for (size_t i = 0; i < test.size(); ++i) {
        if (i < preds.size() && preds[i] == test[i].label)
            ++correct;
    }

    double accuracy = test.empty() ? 0.0 : static_cast<double>(correct) / static_cast<double>(test.size());
    
	_STD cout << "Accuracy on Iris test set: " << accuracy << _STD endl;

    EXPECT_GT(accuracy, 0.7);
}