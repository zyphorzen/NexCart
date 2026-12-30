#include <cstdlib>
#include <iostream>
#include <memory>

#include <drogon/drogon.h>

#include "nexcart/config/config_loader.h"
#include "nexcart/http/error_handler.h"
#include "nexcart/http/health_controller.h"
#include "nexcart/infrastructure/database/mysql_connection.h"

int main() {
    const auto config = nexcart::config::load_config();
    if (!config.has_value()) {
        std::cerr << "Invalid configuration for " << config.error().key << ": " << config.error().message << '\n';
        return EXIT_FAILURE;
    }

    const auto& server = config->server;
    const auto& database = config->database;
    auto& app = drogon::app();
    nexcart::http::register_error_handlers(app);
    nexcart::infrastructure::database::register_database(app, database);
    app.registerController(std::make_shared<nexcart::http::HealthController>());

    LOG_INFO << "Configured MySQL database " << database.name << " at " << database.host << ':' << database.port;
    LOG_INFO << "Starting NexCart backend on " << server.host << ':' << server.port;
    app.addListener(server.host, server.port).setThreadNum(server.threads).run();
    return EXIT_SUCCESS;
}
