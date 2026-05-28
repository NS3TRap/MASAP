#pragma once

#include <string>
#include <vector>
#include <memory>
#include <masap/core/ConfigManager.hpp>
#include <nlohmann/json.hpp>

namespace masap::interfaces::repositories
{
	class IDBRepository
	{
	private:
		using json = nlohmann::json;
	public:
		virtual ~IDBRepository() = default;

		// Connection
		virtual bool connect(const _STD string& connectionString) = 0;
		virtual bool disconnect() = 0;
		virtual bool isConnected() const = 0;

		// Transactions
		virtual bool beginTransaction() = 0;
		virtual bool commitTransaction() = 0;
		virtual bool rollbackTransaction() = 0;

		// CRUD operations
		virtual bool insert(const _STD string& collectionOrTable,const json& document) = 0;
		virtual bool insertMany(const _STD string& collectionOrTable,const _STD vector<json>& documents) = 0;
		virtual json select(const _STD string& table, const json& filter) = 0;
		virtual bool update(const _STD string& table, const json& filter, const json& data) = 0;
		virtual bool remove(const _STD string& table, const json& filter) = 0;

		// Utility
		virtual json executeQuery(const std::string& query) = 0;
		virtual bool execute(const _STD string& query) = 0;
		virtual bool ping() = 0;
		virtual _STD string getLastError() const = 0;
	};
}