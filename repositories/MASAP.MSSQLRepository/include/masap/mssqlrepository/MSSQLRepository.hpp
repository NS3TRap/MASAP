#pragma once

#include <masap/interfaces/repositories/IDBRepository.hpp>
#include <masap/core/ConfigManager.hpp>
#include <masap/logging/Logger.hpp>
#include <nlohmann/json.hpp>

#include <sql.h>
#include <sqlext.h>

using namespace masap::interfaces::repositories;
using namespace masap::logging::logger;
using namespace masap::config;

namespace masap::repositories::mssql
{
	class MSSQLRepository : public IDBRepository
	{
	private:
		using json = nlohmann::json;
		_STD string lastError;
		bool connected;
		Config& config;
		Logger& log;
		const _STD string connectionString;
		SQLHENV hEnv;
		SQLHDBC hDbc;
	private:
		void extractError(SQLHANDLE handle, SQLSMALLINT type);
		static _STD string buildWhereClause(const json& filter);
		static _STD string escapeSQL(const std::string& s);
		static _STD string jsonToSQLValue(const json& value);
	public:
		MSSQLRepository(Config& cfg);
		virtual ~MSSQLRepository() override;
		// Connection
		virtual bool connect(const _STD string& connectionString) override;
		virtual bool disconnect() override;
		virtual bool isConnected() const override;
		// Transactions
		virtual bool beginTransaction() override;
		virtual bool commitTransaction() override;
		virtual bool rollbackTransaction() override;
		// CRUD operations
		virtual bool insert(const _STD string& collectionOrTable, const json& document) override;
		virtual bool insertMany(const _STD string& collectionOrTable, const _STD vector<json>& documents) override;
		virtual json select(const _STD string& table, const json& filter) override;
		virtual bool update(const _STD string& table, const json& filter, const json& data) override;
		virtual bool remove(const _STD string& table, const json& filter) override;
		// Utility
		virtual bool execute(const _STD string& query) override;
		json executeQuery(const std::string& query) override;
		virtual bool ping() override;
		virtual _STD string getLastError() const override;
	};
}