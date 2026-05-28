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

TEST(DecisionTreeTests, RealDatasetFeatureSelection)
{
    std::vector<Sample> train =
    {
        // label 3
        {
            {
                62, 78, 92, 68, 80,
                64, 76, 55, 70, 85
            },
            3
        },

        // label 3
        {
            {
                58, 76, 66, 91, 69,
                83, 52, 75, 71, 78
            },
            3
        },

        // label 4
        {
            {
                63, 96, 75, 59, 71,
                80, 66, 84, 62, 90
            },
            4
        },

        // label 4
        {
            {
                75, 65, 95, 67, 77,
                48, 79, 72, 90, 63
            },
            4
        },

        // label 2
        {
            {
                82, 64, 50, 85, 74,
                97, 69, 78, 65, 88
            },
            2
        },

        // label 3
        {
            {
                81, 68, 93, 60, 77,
                70, 94, 45, 79, 73
            },
            3
        },

        // label 4
        {
            {
                70, 65, 75, 80, 72,
                78, 74, 69, 71, 73
            },
            4
        }
    };

    DecisionTree tree;

    std::vector<Sample> emptyTest;

    tree.fit(train, emptyTest);

    const auto& structure = tree.getStructure();

    auto linked =
        dynamic_cast<
        const LinkedTree<_DTNodeData>*
        >(&structure);

    ASSERT_NE(linked, nullptr);

    auto root = linked->croot();

    ASSERT_TRUE(root.current != nullptr);

    std::cout
        << "ROOT FEATURE INDEX = "
        << root->featureIndex
        << std::endl;

    std::cout
        << "ROOT THRESHOLD = "
        << root->threshold
        << std::endl;

    ASSERT_TRUE(root.current->getLeft() != nullptr);
    ASSERT_TRUE(root.current->getRight() != nullptr);

    auto left = root;
    left.current = root.current->getLeft();

    auto right = root;
    right.current = root.current->getRight();

    std::cout
        << "LEFT IS LEAF = "
        << left->isLeaf
        << std::endl;

    std::cout
        << "RIGHT IS LEAF = "
        << right->isLeaf
        << std::endl;
}