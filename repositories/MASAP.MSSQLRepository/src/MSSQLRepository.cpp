#include <masap/mssqlrepository/MSSQLRepository.hpp>

namespace masap::repositories::mssql {
	MSSQLRepository::MSSQLRepository(config::Config& cfg)
		: config(cfg),
		connected(false),
		hEnv(SQL_NULL_HENV),
		hDbc(SQL_NULL_HDBC),
		log(Logger::getInstance(cfg))
	{}

	MSSQLRepository::~MSSQLRepository() {
		disconnect();
	}

	bool MSSQLRepository::connect(const _STD string& connectionString) {
		if (connected)
			return true;

		SQLRETURN ret;

		ret = SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv);

		if (!SQL_SUCCEEDED(ret))
			return false;

		ret = SQLSetEnvAttr(
			hEnv,
			SQL_ATTR_ODBC_VERSION,
			(SQLPOINTER)SQL_OV_ODBC3,
			0
		);

		if (!SQL_SUCCEEDED(ret))
		{
			SQLFreeHandle(SQL_HANDLE_ENV, hEnv);
			return false;
		}

		ret = SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc);

		if (!SQL_SUCCEEDED(ret))
		{
			SQLFreeHandle(SQL_HANDLE_ENV, hEnv);
			return false;
		}

		SQLCHAR outstr[1024];
		SQLSMALLINT outstrlen;

		ret = SQLDriverConnectA(
			hDbc,
			NULL,
			(SQLCHAR*)connectionString.c_str(),
			SQL_NTS,
			outstr,
			sizeof(outstr),
			&outstrlen,
			SQL_DRIVER_COMPLETE
		);

		if (SQL_SUCCEEDED(ret))
		{
			log.Info("Successfully connected to MSSQL database.");
			connected = true;
			return true;
		}

		extractError(hDbc, SQL_HANDLE_DBC);
		log.Error("Failed to connect to MSSQL database: " + lastError);
		return false;
	}

	bool MSSQLRepository::disconnect() {
		if (!connected)
			return true;

		SQLDisconnect(hDbc);

		SQLFreeHandle(SQL_HANDLE_DBC, hDbc);
		SQLFreeHandle(SQL_HANDLE_ENV, hEnv);

		hDbc = SQL_NULL_HDBC;
		hEnv = SQL_NULL_HENV;

		connected = false;
		log.Info("Disconnected from MSSQL database.");
		return true;
	}

	nlohmann::json MSSQLRepository::executeQuery(const std::string& query) {
		if (!connected)
			return json::array();

		SQLHSTMT stmt;
		SQLRETURN ret = SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &stmt);

		if (!SQL_SUCCEEDED(ret))
			return json::array();

		ret = SQLExecDirectA(stmt, (SQLCHAR*)query.c_str(), SQL_NTS);

		if (!SQL_SUCCEEDED(ret)) {
			extractError(stmt, SQL_HANDLE_STMT);
			SQLFreeHandle(SQL_HANDLE_STMT, stmt);
			return json::array();
		}

		// Получаем количество колонок
		SQLSMALLINT columns = 0;
		if (!SQL_SUCCEEDED(SQLNumResultCols(stmt, &columns))) {
			SQLFreeHandle(SQL_HANDLE_STMT, stmt);
			return json::array();
		}

		if (columns <= 0) {
			SQLFreeHandle(SQL_HANDLE_STMT, stmt);
			return json::array();  // Нет данных
		}

		// Получаем имена колонок (как в методе select)
		std::vector<std::string> colNames(columns);
		for (SQLSMALLINT i = 1; i <= columns; i++) {
			char name[256] = { 0 };
			SQLSMALLINT nameLen = 0;
			SQLDescribeColA(stmt, i, (SQLCHAR*)name, sizeof(name), &nameLen, nullptr, nullptr, nullptr, nullptr);
			colNames[i - 1] = name;
		}

		json result = json::array();

		while (SQLFetch(stmt) != SQL_NO_DATA) {
			json row = json::object();

			for (SQLSMALLINT i = 1; i <= columns; i++) {
				char buffer[8192] = { 0 };
				if (SQL_SUCCEEDED(SQLGetData(stmt, i, SQL_C_CHAR, buffer, sizeof(buffer), nullptr))) {
					if (buffer[0] != '\0') {
						std::string value(buffer);

						// Пытаемся преобразовать в число
						char* end = nullptr;
						double d = std::strtod(value.c_str(), &end);
						if (end != value.c_str() && *end == '\0') {
							row[colNames[i - 1]] = d;  // Число
						}
						else {
							row[colNames[i - 1]] = value;  // Строка
						}
					}
					else {
						row[colNames[i - 1]] = nullptr;
					}
				}
				else {
					row[colNames[i - 1]] = nullptr;
				}
			}

			result.push_back(row);
		}

		SQLFreeHandle(SQL_HANDLE_STMT, stmt);
		return result;
	}

	bool MSSQLRepository::execute(const _STD string& query) {
		if (!connected)
			return false;

		SQLHSTMT hStmt;

		SQLRETURN ret = SQLAllocHandle(
			SQL_HANDLE_STMT,
			hDbc,
			&hStmt
		);

		if (ret == SQL_ERROR)
		{
			extractError(hStmt, SQL_HANDLE_STMT);
			log.Error("Failed to execute query: " + lastError);
			SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
			return false;
		}

		ret = SQLExecDirectA(
			hStmt,
			(SQLCHAR*)query.c_str(),
			SQL_NTS
		);

		if (ret == SQL_ERROR)
		{
			extractError(hStmt, SQL_HANDLE_STMT);
			log.Error("Failed to execute query: " + lastError);
			SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
			return false;
		}

		SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
		log.Debug("Successfully executed query.");
		return true;
	}

	bool MSSQLRepository::ping() {
		return execute("SELECT 1");
	}

	bool MSSQLRepository::beginTransaction() {
		return execute("BEGIN TRANSACTION");
	}

	bool MSSQLRepository::commitTransaction() {
		return execute("COMMIT");
	}

	bool MSSQLRepository::rollbackTransaction() {
		return execute("ROLLBACK");
	}

	_STD string MSSQLRepository::getLastError() const {
		return lastError;
	}

	bool MSSQLRepository::isConnected() const {
		return connected;
	}

	_STD string MSSQLRepository::buildWhereClause(const json& filter)
	{
		_STD string where;

		for (auto it = filter.begin(); it != filter.end(); ++it)
		{
			if (!where.empty())
				where += " AND ";

			where +=it.key() +" = " +jsonToSQLValue(it.value());
		}

		return where;
	}

	std::string MSSQLRepository::escapeSQL(const std::string& s)
	{
		std::string result;

		for (char c : s)
		{
			if (c == '\'')
				result += "''";
			else
				result += c;
		}

		return result;
	}

	_STD string MSSQLRepository::jsonToSQLValue(const json& value)
	{
		if (value.is_string())
		{
			return "'" +
				escapeSQL(
					value.get<std::string>()
				) +
				"'";
		}

		if (value.is_object() || value.is_array())
		{
			return "'" +
				escapeSQL(value.dump()) +
				"'";
		}

		if (value.is_boolean())
		{
			return value.get<bool>()
				? "1"
				: "0";
		}

		if (value.is_number_float())
		{
			return std::to_string(
				value.get<double>()
			);
		}

		if (value.is_number_integer())
		{
			return std::to_string(
				value.get<long long>()
			);
		}

		if (value.is_null())
		{
			return "NULL";
		}

		return "NULL";
	}

	void MSSQLRepository::extractError(SQLHANDLE handle, SQLSMALLINT type) {
		SQLCHAR sqlState[6];
		SQLINTEGER nativeError;
		SQLCHAR message[SQL_MAX_MESSAGE_LENGTH];
		SQLSMALLINT textLength;

		lastError.clear();

		if (SQLGetDiagRecA(
			type,
			handle,
			1,
			sqlState,
			&nativeError,
			message,
			sizeof(message),
			&textLength
		) == SQL_SUCCESS)
		{
			lastError =
				"[SQL State: " +
				_STD string((char*)sqlState) +
				"] " +
				_STD string((char*)message);
		}
	}

	bool MSSQLRepository::insert(
		const _STD string& table,
		const json& document
	)
	{
		_STD string columns;
		_STD string values;

		for (auto it = document.begin(); it != document.end(); ++it)
		{
			if (!columns.empty())
			{
				columns += ", ";
				values += ", ";
			}

			columns += it.key();

			values += jsonToSQLValue(it.value());
		}

		_STD string query =
			"INSERT INTO " + table +
			" (" + columns + ") VALUES (" + values + ")";

		return execute(query);
	}

	nlohmann::json MSSQLRepository::select(const _STD string& table, const json& filter) {
		if (!connected)
			return json::array();

		_STD string query = "SELECT * FROM " + table;

		if (!filter.empty())
		{
			query += " WHERE " + buildWhereClause(filter);
		}

		SQLHSTMT stmt;
		SQLRETURN ret = SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &stmt);

		if (!SQL_SUCCEEDED(ret))
			return json::array();

		ret = SQLExecDirectA(stmt, (SQLCHAR*)query.c_str(), SQL_NTS);

		if (!SQL_SUCCEEDED(ret))
		{
			extractError(stmt, SQL_HANDLE_STMT);
			SQLFreeHandle(SQL_HANDLE_STMT, stmt);
			return json::array();
		}

		SQLSMALLINT columns = 0;

		if (!SQL_SUCCEEDED(SQLNumResultCols(stmt, &columns)))
		{
			SQLFreeHandle(SQL_HANDLE_STMT, stmt);
			return json::array();
		}

		if (columns <= 0 || columns > 256)
		{
			SQLFreeHandle(SQL_HANDLE_STMT, stmt);
			return json::array();
		}

		_STD vector<_STD string> colNames(columns);

		for (SQLSMALLINT i = 1; i <= columns; i++)
		{
			char name[256] = { 0 };
			SQLSMALLINT nameLen = 0;
			SQLSMALLINT dataType = 0;
			SQLULEN colSize = 0;
			SQLSMALLINT decimalDigits = 0;
			SQLSMALLINT nullable = 0;

			SQLDescribeColA(
				stmt,
				i,
				(SQLCHAR*)name,
				sizeof(name),
				&nameLen,
				&dataType,
				&colSize,
				&decimalDigits,
				&nullable
			);

			colNames[i - 1] = name;
		}

		json result = json::array();

		SQLRETURN fetchRet;

		while ((fetchRet = SQLFetch(stmt)) != SQL_NO_DATA)
		{
			if (!SQL_SUCCEEDED(fetchRet))
			{
				extractError(stmt, SQL_HANDLE_STMT);
				break;
			}

			json row = json::object();

			for (SQLSMALLINT i = 1; i <= columns; i++)
			{
				char buffer[8192] = { 0 };

				SQLRETURN dataRet =
					SQLGetData(stmt, i, SQL_C_CHAR, buffer, sizeof(buffer), nullptr);

				if (SQL_SUCCEEDED(dataRet) && buffer[0] != '\0') {
					std::string value(buffer);

					char* end = nullptr;
					double d = std::strtod(value.c_str(), &end);

					if (end != value.c_str() && *end == '\0')
					{
						row[colNames[i - 1]] = d;   // numeric
					}
					else
					{
						row[colNames[i - 1]] = value; // string
					}
				}
				else
					row[colNames[i - 1]] = nullptr;
			}

			result.push_back(row);
		}

		SQLFreeHandle(SQL_HANDLE_STMT, stmt);
		return result;
	}

	bool MSSQLRepository::update(const _STD string& table, const json& filter, const json& data) {
		if (!connected || data.empty())
			return false;

		_STD string setClause;

		for (auto it = data.begin(); it != data.end(); ++it)
		{
			if (!setClause.empty())
				setClause += ", ";

			setClause +=it.key() +" = " +jsonToSQLValue(it.value());
		}

		_STD string sql =
			"UPDATE " + table +
			" SET " + setClause;
		log.Info("UPDATE SQL: " + sql);
		if (!filter.empty())
		{
			sql += " WHERE " + buildWhereClause(filter);
		}

		return execute(sql);
	}

	bool MSSQLRepository::remove(const _STD string& table, const json& filter) {
		if (!connected)
			return false;

		_STD string sql =
			"DELETE FROM " + table;

		if (!filter.empty())
		{
			sql += " WHERE ";
			sql += buildWhereClause(filter);
		}

		return execute(sql);
	}

	bool MSSQLRepository::insertMany(const _STD string& table,const _STD vector<json>& documents) {
		if (!connected)
			return false;

		if (documents.empty())
			return true;

		if (!beginTransaction())
			return false;

		for (const auto& doc : documents)
		{
			if (!insert(table, doc))
			{
				rollbackTransaction();
				return false;
			}
		}

		return commitTransaction();
	}
}