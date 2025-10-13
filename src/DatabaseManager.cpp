#include "../include/DatabaseManager.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <iomanip>

DatabaseManager::DatabaseManager(const std::string& host, 
                                 const std::string& user, 
                                 const std::string& password, 
                                 const std::string& dbName)
    : session(nullptr), dbName(dbName)
{
    try {
        // Parse host which may be like tcp://host:port or host:port or just host
        std::string host_only = host;
        int port = 33060; // default X Plugin port

        // strip tcp:// prefix if present
        const std::string prefix = "tcp://";
        if (host_only.rfind(prefix, 0) == 0) {
            host_only = host_only.substr(prefix.size());
        }

        // split host:port
        auto colon_pos = host_only.find_last_of(':');
        if (colon_pos != std::string::npos) {
            try {
                port = std::stoi(host_only.substr(colon_pos + 1));
                host_only = host_only.substr(0, colon_pos);
            } catch (...) {
                // if parse fails, keep default port
            }
        }

        // Construct session with host and port
        session = std::make_unique<mysqlx::Session>(host_only, port, user, password);

        // Select the desired schema/database so that SHOW TABLES and DESCRIBE work
        try {
            session->sql(std::string("USE `") + dbName + std::string("`")).execute();
        } catch (const mysqlx::Error &err) {
            throw std::runtime_error(std::string("Failed to select database '") + dbName + "': " + err.what());
        }

        std::cout << "[DB] Connected to MySQL (X DevAPI) and using database: " << dbName << std::endl;
    } catch (const mysqlx::Error &err) {
        throw std::runtime_error(std::string("MySQL X DevAPI Error: ") + err.what());
    } catch (const std::exception &ex) {
        throw std::runtime_error(std::string("MySQL Connection Error: ") + ex.what());
    }
}

std::string DatabaseManager::getSchema() {
    return buildSchemaString();
}

void DatabaseManager::executeAndPrint(const std::string& sqlQuery) {
    if (!session) {
        throw std::runtime_error("Database session is not valid.");
    }

    try {
        mysqlx::SqlStatement stmt = session->sql(sqlQuery);
        mysqlx::SqlResult res = stmt.execute();

        if (res.hasData()) {
            // fetchAll returns a RowList
            // SqlResult is non-const and can be used to fetch rows
            printResultSet(res);
        } else {
            std::cout << "[DB] Query successful. Affected rows: " << res.getAffectedItemsCount() << std::endl;
        }
    } catch (const mysqlx::Error &err) {
        throw std::runtime_error(std::string("SQL Execution Error: ") + err.what());
    }
}

void DatabaseManager::printResultSet(mysqlx::SqlResult& res) {
    // Get column names from result metadata
    std::vector<std::string> colNames;
    const mysqlx::Columns &cols = res.getColumns();
    for (auto it = cols.begin(); it != cols.end(); ++it) {
        colNames.push_back(it->getColumnLabel());
    }

    std::vector<size_t> colWidths(colNames.size());
    for (size_t i = 0; i < colNames.size(); ++i) colWidths[i] = colNames[i].length();

    // Collect all rows to measure widths
    std::vector<mysqlx::Row> rows = res.fetchAll();
    for (auto &row : rows) {
        for (size_t i = 0; i < row.colCount(); ++i) {
            std::string value;
            if (row[i].isNull()) {
                value = "NULL";
            } else {
                try {
                    // Try as string first
                    value = row[i].get<std::string>();
                } catch (const std::exception&) {
                    try {
                        // Try as integer
                        long long n = row[i].get<long long>();
                        std::stringstream ss; ss << n; value = ss.str();
                    } catch (const std::exception&) {
                        try {
                            // Try as double
                            double d = row[i].get<double>();
                            std::stringstream ss; ss << d; value = ss.str();
                        } catch (const std::exception&) {
                            value = "<unprintable>";
                        }
                    }
                }
            }
            if (value.length() > colWidths[i]) colWidths[i] = value.length();
        }
    }

    // Print header
    std::string separator = "+";
    for (size_t w : colWidths) separator += std::string(w + 2, '-') + "+";

    std::cout << separator << std::endl;
    std::cout << "|";
    for (size_t i = 0; i < colNames.size(); ++i) {
        std::cout << " " << std::left << std::setw(colWidths[i]) << colNames[i] << " |";
    }
    std::cout << std::endl;
    std::cout << separator << std::endl;

    // Print rows
    for (auto &row : rows) {
        std::cout << "|";
        for (size_t i = 0; i < row.colCount(); ++i) {
            std::string value;
            if (row[i].isNull()) {
                value = "NULL";
            } else {
                try {
                    value = row[i].get<std::string>();
                } catch (const std::exception&) {
                    try {
                        long long n = row[i].get<long long>();
                        std::stringstream ss; ss << n; value = ss.str();
                    } catch (const std::exception&) {
                        try {
                            double d = row[i].get<double>();
                            std::stringstream ss; ss << d; value = ss.str();
                        } catch (const std::exception&) {
                            value = "<unprintable>";
                        }
                    }
                }
            }
            std::cout << " " << std::left << std::setw(colWidths[i]) << value << " |";
        }
        std::cout << std::endl;
    }

    std::cout << separator << std::endl;
    std::cout << rows.size() << " row(s) in set." << std::endl;
}


std::string DatabaseManager::buildSchemaString() {
    std::stringstream schema_ss;
    try {
        // Using SQL to get tables and columns
        mysqlx::SqlResult tables = session->sql("SHOW TABLES").execute();
        schema_ss << "Database Schema for '" << dbName << "':\n";

        for (mysqlx::Row trow : tables) {
            std::string tableName = trow[0].get<std::string>();
            schema_ss << "TABLE: " << tableName << "\n";

            mysqlx::SqlResult cols = session->sql("DESCRIBE `" + tableName + "`").execute();
            for (mysqlx::Row crow : cols) {
                std::string field = crow[0].get<std::string>();
                std::string type = crow[1].get<std::string>();
                std::string key = crow[3].isNull() ? "" : crow[3].get<std::string>();
                schema_ss << "  - " << field << " (" << type;
                if (!key.empty()) schema_ss << ", Key: " << key;
                schema_ss << ")\n";
            }
            schema_ss << "\n";
        }
    } catch (const mysqlx::Error &err) {
        throw std::runtime_error(std::string("Failed to build schema string: ") + err.what());
    }

    return schema_ss.str();
}

std::vector<std::string> DatabaseManager::listDatabases() {
    std::vector<std::string> dbs;
    try {
        mysqlx::SqlResult res = session->sql("SHOW DATABASES").execute();
        for (mysqlx::Row r : res) {
            dbs.push_back(r[0].get<std::string>());
        }
    } catch (const mysqlx::Error &err) {
        throw std::runtime_error(std::string("Failed to list databases: ") + err.what());
    }
    return dbs;
}

void DatabaseManager::useSchema(const std::string& schema) {
    if (!session) throw std::runtime_error("No DB session available");
    try {
        session->sql(std::string("USE `") + schema + "`").execute();
        dbName = schema;
    } catch (const mysqlx::Error &err) {
        throw std::runtime_error(std::string("Failed to switch schema to '") + schema + "': " + err.what());
    }
}

std::string DatabaseManager::getCurrentSchema() {
    return dbName;
}
