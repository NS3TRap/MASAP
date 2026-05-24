#include <gtest/gtest.h>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <random>
#include <unordered_map>

#include <masap/decisiontree/DecisionTree.hpp>
#include <masap/interfaces/mlmodel/MLModel.hpp>

using namespace masap::mlmodel::decisiontree;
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

class DecisionTreeTest : public ::testing::Test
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

TEST_F(DecisionTreeTest, FitDoesNotCrash)
{
    DecisionTree tree;

    EXPECT_NO_THROW({
        tree.fit(train, test);
        });
}

TEST_F(DecisionTreeTest, PredictReturnsCorrectSize)
{
    DecisionTree tree;
    tree.fit(train, test);

    auto preds = tree.predict(test);

    EXPECT_EQ(preds.size(), test.size());
}

TEST_F(DecisionTreeTest, AccuracyAboveBaselineGINI)
{
    DecisionTree tree(GINI, 15, 2);
    tree.fit(train, test);

    auto preds = tree.predict(test);

    int correct = 0;

    for (size_t i = 0; i < test.size(); i++)
    {
        if (preds[i] == test[i].label)
            correct++;
    }

    double accuracy =
        (double)correct / test.size();

    std::cout << "GINI Accuracy: " << accuracy << std::endl;

    EXPECT_GT(accuracy, 0.7); // Iris обычно 0.85Ц0.98
}

TEST_F(DecisionTreeTest, AccuracyAboveBaselineIG)
{
    DecisionTree tree(INFORMATION_GAIN, 15, 2);
    tree.fit(train, test);

    auto preds = tree.predict(test);

    int correct = 0;

    for (size_t i = 0; i < test.size(); i++)
    {
        if (preds[i] == test[i].label)
            correct++;
    }

    double accuracy =
        (double)correct / test.size();

    std::cout << "IG Accuracy: " << accuracy << std::endl;

    EXPECT_GT(accuracy, 0.7); // Iris обычно 0.85Ц0.98
}

TEST_F(DecisionTreeTest, AccuracyAboveBaselineCHS)
{
    DecisionTree tree(CHI_SQUARE, 15, 2);
    tree.fit(train, test);

    auto preds = tree.predict(test);

    int correct = 0;

    for (size_t i = 0; i < test.size(); i++)
    {
        if (preds[i] == test[i].label)
            correct++;
    }

    double accuracy =
        (double)correct / test.size();

	std::cout << "CHI_SQUARE Accuracy: " << accuracy << std::endl;

    EXPECT_GT(accuracy, 0.7); // Iris обычно 0.85Ц0.98
}

TEST_F(DecisionTreeTest, OverfitCheck)
{
    DecisionTree tree(GINI, 20, 1);
    tree.fit(train, test);

    auto preds = tree.predict(train);

    int correct = 0;

    for (size_t i = 0; i < train.size(); i++)
        if (preds[i] == train[i].label)
            correct++;

    double acc =
        (double)correct / train.size();

    EXPECT_GT(acc, 0.95);
}

TEST_F(DecisionTreeTest, TreeIsBuilt)
{
    DecisionTree tree;
    tree.fit(train, test);

    const auto& structure = tree.getStructure();

    auto* treePtr =
        dynamic_cast<
        const LinkedTree<_DTNodeData>*
        >(&structure);

    ASSERT_NE(treePtr, nullptr);

    EXPECT_GT(treePtr->size(), 1);
}