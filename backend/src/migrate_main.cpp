#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

#include <drogon/orm/DbClient.h>
#include <drogon/orm/Exception.h>

#include "nexcart/config/config_loader.h"
#include "nexcart/infrastructure/database/migration_runner.h"
#include "nexcart/infrastructure/database/mysql_connection.h"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: nexcart_migrate <migrations-directory>\n";
        return EXIT_FAILURE;
    }

    const auto database_config = nexcart::config::load_database_config();
    if (!database_config.has_value()) {
        std::cerr << "Invalid configuration for " << database_config.error().key << ": "
                  << database_config.error().message << '\n';
        return EXIT_FAILURE;
    }

    try {
        auto client = drogon::orm::DbClient::newMysqlClient(
            nexcart::infrastructure::database::make_connection_info(*database_config), 1);
        const auto report =
            nexcart::infrastructure::database::apply_migrations(*client, std::filesystem::path{argv[1]});
        if (!report.has_value()) {
            std::cerr << "Migration failed: " << report.error().message << '\n';
            return EXIT_FAILURE;
        }

        for (const auto& version : report->applied_versions) {
            std::cout << "Applied " << version << '\n';
        }
        std::cout << "Migrations complete: " << report->applied_versions.size() << " applied, "
                  << report->already_applied << " already applied\n";
    } catch (const drogon::orm::DrogonDbException& error) {
        std::cerr << "Database error: " << error.base().what() << '\n';
        return EXIT_FAILURE;
    } catch (const std::exception& error) {
        std::cerr << "Migration error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
