#include "nexcart/infrastructure/database/mysql_connection.h"

#include <string>
#include <string_view>

namespace nexcart::infrastructure::database {
namespace {

constexpr const char* default_client_name = "default";
constexpr const char* connection_character_set = "utf8mb4";
constexpr double reconnect_interval_seconds = 1.0;

std::string escape_connection_value(std::string_view value) {
    const bool needs_quotes = value.empty() || value.find(' ') != std::string_view::npos;
    std::string escaped;
    escaped.reserve(value.size() + 2);
    for (char character : value) {
        if (character == '\\' || character == '\'') {
            escaped.push_back('\\');
        }
        escaped.push_back(character);
    }
    if (!needs_quotes) {
        return escaped;
    }
    return "'" + escaped + "'";
}

}

drogon::orm::MysqlConfig make_mysql_config(const config::DatabaseConfig& database_config) {
    drogon::orm::MysqlConfig mysql_config;
    mysql_config.host = database_config.host;
    mysql_config.port = database_config.port;
    mysql_config.databaseName = database_config.name;
    mysql_config.username = database_config.username;
    mysql_config.password = database_config.password;
    mysql_config.connectionNumber = database_config.connections;
    mysql_config.name = default_client_name;
    mysql_config.isFast = false;
    mysql_config.characterSet = connection_character_set;
    mysql_config.timeout = static_cast<double>(database_config.timeout_seconds);
    mysql_config.reconnectInterval = reconnect_interval_seconds;
    return mysql_config;
}

std::string make_connection_info(const config::DatabaseConfig& database_config) {
    std::string connection_info;
    connection_info += "host=" + escape_connection_value(database_config.host);
    connection_info += " port=" + std::to_string(database_config.port);
    connection_info += " dbname=" + escape_connection_value(database_config.name);
    connection_info += " user=" + escape_connection_value(database_config.username);
    connection_info += " password=" + escape_connection_value(database_config.password);
    connection_info += " client_encoding=utf8mb4";
    return connection_info;
}

void register_database(drogon::HttpAppFramework& app, const config::DatabaseConfig& database_config) {
    app.addDbClient(make_mysql_config(database_config));
}

}
