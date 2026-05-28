#include "gtest/gtest.h"

#include <masap/mssqlrepository/MSSQLRepository.hpp>
#include <masap/core/ConfigManager.hpp>
#include <masap/linkedtreejsonserializer/LinkedTreeJSONSerializer.hpp>
#include <masap/randomforest/RandomForest.hpp>
#include <masap/decisiontree/DecisionTree.hpp>
#include <masap/structures/LinkedTree.hpp>
#include <vector>

using namespace masap::serialization::linkedtreejsonserializer;
using namespace masap::structures::linkedtree;
using namespace masap::mlmodel::decisiontree;
using namespace masap::mlmodel::randomforest;
using namespace masap::schemes;

using namespace masap::config;
using json = nlohmann::json;
using namespace masap::repositories::mssql;

class MSSQLRepositoryTest : public ::testing::Test {
protected:
    Config config;

    _STD unique_ptr<MSSQLRepository> repo;

    void SetUp() override {
        ConfigManager::load("../../Config.conf");
        config = ConfigManager::get();

        repo = _STD make_unique<MSSQLRepository>(config);

        _STD string conn =
            "DRIVER={ODBC Driver 17 for SQL Server};"
            "SERVER=localhost;"
            "DATABASE=test;"
            "Trusted_Connection=Yes;";

        ASSERT_TRUE(repo->connect(conn));
    }

    void TearDown() override {
        repo->execute("DELETE FROM DecisionTrees");
        repo->execute("DELETE FROM RandomForestModels");
        repo->disconnect();
    }
};

TEST_F(MSSQLRepositoryTest, SaveSingleTreeToDatabase) {
    // Arrange
    LinkedTreeJSONSerializer serializer;
    _STD vector<Sample> train;
    _STD vector<double> f;

    train.emplace_back(_STD vector<double>{0.1, 0.2}, 0);
    train.emplace_back(_STD vector<double>{1.2, 0.1}, 0);
    train.emplace_back(_STD vector<double>{1.0, 1.1}, 1);
    train.emplace_back(_STD vector<double>{1.2, 1.3}, 1);

    DecisionTree dt;
    _STD vector<Sample> test;
    // Обучаем
    dt.fit(train, test);

    const CStructure& cs = dt.getStructure();
    const LinkedTree<_DTNodeData>* ltPtr = dynamic_cast<const LinkedTree<_DTNodeData>*>(&cs);
    ASSERT_NE(ltPtr, nullptr);

    json treeJson = serializer.Serialize(*ltPtr);

    _STD string jsonString = treeJson.dump();

    // Создаем модель
    json modelDoc = {
        {"ModelName", "TestModel_SingleTree"},
        {"NumTrees", 1},
        {"Description", "Test model with single tree"}
    };

    ASSERT_TRUE(repo->insert("RandomForestModels", modelDoc));

    // Получаем ModelID
    json filter = { {"ModelName", "TestModel_SingleTree"} };
    json result = repo->select("RandomForestModels", filter);
    ASSERT_FALSE(result.empty());
    int modelId = result[0]["ModelID"].get<int>();

    // Act - сохраняем дерево
    json treeRecord = {
        {"ModelID", modelId},
        {"TreeIndex", 0},
        {"TreeJSON", jsonString}
    };

    bool inserted = repo->insert("DecisionTrees", treeRecord);

    // Assert
    ASSERT_TRUE(inserted);

    // Проверяем сохранение
    json treesFilter = { {"ModelID", modelId} };
    json savedTrees = repo->select("DecisionTrees", treesFilter);

    ASSERT_EQ(savedTrees.size(), 1);
    ASSERT_TRUE(savedTrees[0].contains("TreeJSON"));

    // Проверяем десериализацию
    _STD string savedJson = savedTrees[0]["TreeJSON"].get<_STD string>();
    json parsedJson = json::parse(savedJson);

    auto deserializedTree = serializer.Deserialize(parsedJson);

    DecisionTree dt2(&deserializedTree);
    dt2.predict(train);

    ASSERT_NE(deserializedTree.croot().current, nullptr);
}

TEST_F(MSSQLRepositoryTest, SaveRandomForestToDatabase) {
    // Arrange
    LinkedTreeJSONSerializer serializer;

    // Подготовка данных для обучения
    _STD vector<Sample> train;
    _STD vector<double> f;

    // Создаем синтетические данные для бинарной классификации
    train.emplace_back(_STD vector<double>{0.1, 0.2}, 0);
    train.emplace_back(_STD vector<double>{1.2, 0.1}, 0);
    train.emplace_back(_STD vector<double>{1.0, 1.1}, 1);
    train.emplace_back(_STD vector<double>{1.2, 1.3}, 1);

    // Обучаем RandomForest
    RandomForest rf;
    _STD vector<Sample> test;
    rf.fit(train, test);

    // Получаем структуры деревьев
    const auto& treeStructures = rf.getStructure();
    size_t numTrees = treeStructures.size();

    ASSERT_GT(numTrees, 0) << "RandomForest should have at least one tree";

    // Создаем запись модели в БД
    json modelDoc = {
        {"ModelName", "TestRandomForest"},
        {"NumTrees", static_cast<int>(numTrees)},
        {"Description", "Random forest test model"}
    };

    ASSERT_TRUE(repo->insert("RandomForestModels", modelDoc));

    // Получаем ModelID
    json filter = { {"ModelName", "TestRandomForest"} };
    json result = repo->select("RandomForestModels", filter);
    ASSERT_FALSE(result.empty());
    int modelId = result[0]["ModelID"].get<int>();

    // Act - сохраняем каждое дерево
    for (size_t i = 0; i < numTrees; ++i) {
        // Получаем ссылку на дерево из reference_wrapper
        const CStructure& structureRef = treeStructures[i];

        // Приводим к LinkedTree
        const LinkedTree<_DTNodeData>* ltPtr =
            dynamic_cast<const LinkedTree<_DTNodeData>*>(&structureRef);

        ASSERT_NE(ltPtr, nullptr) << "Failed to cast tree " << i << " to LinkedTree";

        // Сериализуем дерево
        json treeJson = serializer.Serialize(*ltPtr);
        _STD string jsonString = treeJson.dump();

        // Сохраняем в БД
        json treeRecord = {
            {"ModelID", modelId},
            {"TreeIndex", static_cast<int>(i)},
            {"TreeJSON", jsonString}
        };

        bool inserted = repo->insert("DecisionTrees", treeRecord);
        ASSERT_TRUE(inserted) << "Failed to insert tree " << i;
    }

    // Assert - проверяем, что все деревья сохранены
    json treesFilter = { {"ModelID", modelId} };
    json savedTrees = repo->select("DecisionTrees", treesFilter);

    ASSERT_EQ(savedTrees.size(), numTrees);

    // Проверяем, что каждое дерево можно восстановить (без создания DecisionTree)

    _STD vector<_STD unique_ptr<LinkedTree<_DTNodeData>>> storage;
    _STD vector<CStructure*> loadedTrees;

    for (const auto& treeJson : savedTrees)
    {
        _STD string savedJsonStr = treeJson["TreeJSON"].get<_STD string>();
        json parsedJson = json::parse(savedJsonStr);

        storage.push_back(_STD make_unique<LinkedTree<_DTNodeData>>(serializer.Deserialize(parsedJson)));
        loadedTrees.push_back(storage.back().get());
    }

    // Используем преобразованный вектор
    auto model = _STD make_unique<RandomForest>(loadedTrees);
    model->predict(train);

    _STD cout << "Successfully saved " << numTrees << " trees" << _STD endl;
}

