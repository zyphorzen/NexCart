#include <gtest/gtest.h>

#include <string>

#include "nexcart/config/app_config.h"
#include "nexcart/infrastructure/database/mysql_connection.h"

TEST(MysqlConnectionTest, MapsDatabaseConfigurationToMysqlConfig) {
    nexcart::config::DatabaseConfig database;
    database.host = "database.internal";
    database.port = 3307;
    database.name = "nexcart_shop";
    database.username = "nexcart_app";
    database.password = "local-secret";
    database.connections = 12;
    database.timeout_seconds = 7;

    const auto mysql_config = nexcart::infrastructure::database::make_mysql_config(database);

    EXPECT_EQ(mysql_config.host, "database.internal");
    EXPECT_EQ(mysql_config.port, 3307);
    EXPECT_EQ(mysql_config.databaseName, "nexcart_shop");
    EXPECT_EQ(mysql_config.username, "nexcart_app");
    EXPECT_EQ(mysql_config.password, "local-secret");
    EXPECT_EQ(mysql_config.connectionNumber, 12U);
    EXPECT_EQ(mysql_config.name, "default");
    EXPECT_FALSE(mysql_config.isFast);
    EXPECT_EQ(mysql_config.characterSet, "utf8mb4");
    EXPECT_DOUBLE_EQ(mysql_config.timeout, 7.0);
    EXPECT_DOUBLE_EQ(mysql_config.reconnectInterval, 1.0);
}

TEST(MysqlConnectionTest, BuildsConnectionInfoWithEscapedValues) {
    nexcart::config::DatabaseConfig database;
    database.host = "127.0.0.1";
    database.port = 3307;
    database.name = "nexcart";
    database.username = "nexcart";
    database.password = "p'ass\\word";

    const auto connection_info = nexcart::infrastructure::database::make_connection_info(database);

    EXPECT_EQ(connection_info, "host=127.0.0.1 port=3307 dbname=nexcart user=nexcart password=p\\'ass\\\\word "
                               "client_encoding=utf8mb4");
}
