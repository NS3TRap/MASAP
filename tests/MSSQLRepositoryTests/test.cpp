#include <gtest/gtest.h>

#include <masap/mssqlrepository/MSSQLRepository.hpp>
#include <masap/core/ConfigManager.hpp>

using namespace masap::config;
using json = nlohmann::json;
using namespace masap::repositories::mssql;

class MSSQLRepositoryTest : public ::testing::Test {
protected:
    Config config;

    std::unique_ptr<MSSQLRepository> repo;

    void SetUp() override {
        ConfigManager::load("../config.conf");
        config = ConfigManager::get();

        repo = std::make_unique<MSSQLRepository>(config);

        std::string conn =
            "DRIVER={ODBC Driver 17 for SQL Server};"
            "SERVER=localhost;"
            "DATABASE=test;"
            "Trusted_Connection=Yes;";

        ASSERT_TRUE(repo->connect(conn));
    }

    void TearDown() override {
        repo->execute("DELETE FROM test1");
        repo->disconnect();
    }
};

TEST_F(MSSQLRepositoryTest, InsertAndSelect) {

    ASSERT_TRUE(repo->insert("test1", {
        {"name", "Alex"},
        {"number", 25}
        }));

    json result = repo->select("test1", {});

    ASSERT_FALSE(result.empty());
    ASSERT_TRUE(result.size() >= 1);

    ASSERT_TRUE(result[0].contains("id"));
    ASSERT_TRUE(result[0].contains("name"));
}

TEST_F(MSSQLRepositoryTest, InsertManyAndSelect) {

    std::vector<json> docs = {
        {{"name","A"}, {"number",10}},
        {{"name","B"}, {"number",20}},
        {{"name","C"}, {"number",30}}
    };

    ASSERT_TRUE(repo->insertMany("test1", docs));

    json result = repo->select("test1", {});

    ASSERT_EQ(result.size(), 3);
}

TEST_F(MSSQLRepositoryTest, UpdateRow) {

    repo->insert("test1", { {"name","Bob"}, {"number",20} });

    repo->update(
        "test1",
        { {"name","Bob"} },
        { {"number", 99.0} }
    );

    json result = repo->select("test1", { {"name","Bob"} });

    ASSERT_FALSE(result.empty());
    ASSERT_EQ(result[0]["number"], 99);
}

TEST_F(MSSQLRepositoryTest, RemoveRow) {

    repo->insert("test1", { {"name","Temp"}, {"number",1} });

    repo->remove("test1", { {"name","Temp"} });

    json result = repo->select("test1", { {"name","Temp"} });

    ASSERT_TRUE(result.empty());
}

TEST_F(MSSQLRepositoryTest, EmptySelectReturnsArray) {

    json result = repo->select("test1", {});

    ASSERT_TRUE(result.is_array());
}