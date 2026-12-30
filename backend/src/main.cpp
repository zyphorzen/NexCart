#include <cstdlib>
#include <iostream>

#include <drogon/drogon.h>

#include "nexcart/config/config_loader.h"
#include "nexcart/http/error_handler.h"

int main() {
    const auto config = nexcart::config::load_config();
    if (!config.has_value()) {
        std::cerr << "Invalid configuration for " << config.error().key << ": " << config.error().message << '\n';
        return EXIT_FAILURE;
    }

    const auto& server = config->server;
    auto& app = drogon::app();
    nexcart::http::register_error_handlers(app);

    LOG_INFO << "Starting NexCart backend on " << server.host << ':' << server.port;
    app.addListener(server.host, server.port).setThreadNum(server.threads).run();
    return EXIT_SUCCESS;
}
