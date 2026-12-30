#pragma once

#include <string>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/DbConfig.h>

#include "nexcart/config/app_config.h"

namespace nexcart::infrastructure::database {

[[nodiscard]] drogon::orm::MysqlConfig make_mysql_config(const config::DatabaseConfig& database_config);
[[nodiscard]] std::string make_connection_info(const config::DatabaseConfig& database_config);
void register_database(drogon::HttpAppFramework& app, const config::DatabaseConfig& database_config);

}
