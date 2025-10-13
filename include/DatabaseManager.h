#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <string>
#include <memory>
#include <vector>
#include <mysqlx/xdevapi.h>

class DatabaseManager {
public:
    DatabaseManager(const std::string& host, 
                    const std::string& user, 
                    const std::string& password, 
                    const std::string& dbName);

    std::string getSchema();
    void executeAndPrint(const std::string& sqlQuery);
    std::vector<std::string> listDatabases();
    void useSchema(const std::string& schema);
    std::string getCurrentSchema();

private:
    std::unique_ptr<mysqlx::Session> session;
    std::string dbName;

    void printResultSet(mysqlx::SqlResult& res);
    std::string buildSchemaString();
};

#endif // DATABASEMANAGER_H
