#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>

#include <drogon/drogon.h>
#include <drogon/orm/DbClient.h>

#include "nexcart/application/analytics/analytics_service.h"
#include "nexcart/application/auth/auth_service.h"
#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/application/cart/cart_service.h"
#include "nexcart/application/categories/category_service.h"
#include "nexcart/application/inventory/inventory_service.h"
#include "nexcart/application/orders/order_service.h"
#include "nexcart/application/payments/payment_service.h"
#include "nexcart/application/products/product_service.h"
#include "nexcart/application/users/user_service.h"
#include "nexcart/config/config_loader.h"
#include "nexcart/http/admin_analytics_controller.h"
#include "nexcart/http/admin_category_controller.h"
#include "nexcart/http/admin_inventory_controller.h"
#include "nexcart/http/admin_order_controller.h"
#include "nexcart/http/admin_payment_controller.h"
#include "nexcart/http/admin_product_controller.h"
#include "nexcart/http/admin_user_controller.h"
#include "nexcart/http/auth_controller.h"
#include "nexcart/http/auth_middleware.h"
#include "nexcart/http/authorization_controller.h"
#include "nexcart/http/authorization_middleware.h"
#include "nexcart/http/cart_controller.h"
#include "nexcart/http/category_controller.h"
#include "nexcart/http/error_handler.h"
#include "nexcart/http/health_controller.h"
#include "nexcart/http/order_controller.h"
#include "nexcart/http/payment_controller.h"
#include "nexcart/http/product_controller.h"
#include "nexcart/http/user_controller.h"
#include "nexcart/infrastructure/database/mysql_connection.h"
#include "nexcart/infrastructure/mysql/mysql_address_repository.h"
#include "nexcart/infrastructure/mysql/mysql_analytics_repository.h"
#include "nexcart/infrastructure/mysql/mysql_cart_repository.h"
#include "nexcart/infrastructure/mysql/mysql_category_repository.h"
#include "nexcart/infrastructure/mysql/mysql_inventory_repository.h"
#include "nexcart/infrastructure/mysql/mysql_order_repository.h"
#include "nexcart/infrastructure/mysql/mysql_payment_repository.h"
#include "nexcart/infrastructure/mysql/mysql_product_repository.h"
#include "nexcart/infrastructure/mysql/mysql_refresh_token_repository.h"
#include "nexcart/infrastructure/mysql/mysql_user_repository.h"
#include "nexcart/infrastructure/payments/mock_payment_provider.h"
#include "nexcart/infrastructure/security/argon2_password_hasher.h"
#include "nexcart/infrastructure/security/jwt_token_service.h"

int main() {
    const auto config = nexcart::config::load_config();
    if (!config.has_value()) {
        std::cerr << "Invalid configuration for " << config.error().key << ": " << config.error().message << '\n';
        return EXIT_FAILURE;
    }

    const auto& server = config->server;
    const auto& database = config->database;
    const auto& auth = config->auth;
    auto& app = drogon::app();
    nexcart::http::register_error_handlers(app);
    nexcart::infrastructure::database::register_database(app, database);

    const nexcart::infrastructure::database::DbClientProvider client_provider = []() {
        return drogon::app().getDbClient();
    };
    auto user_repository = std::make_shared<nexcart::infrastructure::mysql::MysqlUserRepository>(client_provider);
    auto address_repository = std::make_shared<nexcart::infrastructure::mysql::MysqlAddressRepository>(client_provider);
    auto analytics_repository =
        std::make_shared<nexcart::infrastructure::mysql::MysqlAnalyticsRepository>(client_provider);
    auto cart_repository = std::make_shared<nexcart::infrastructure::mysql::MysqlCartRepository>(client_provider);
    auto category_repository =
        std::make_shared<nexcart::infrastructure::mysql::MysqlCategoryRepository>(client_provider);
    auto product_repository = std::make_shared<nexcart::infrastructure::mysql::MysqlProductRepository>(client_provider);
    auto inventory_repository =
        std::make_shared<nexcart::infrastructure::mysql::MysqlInventoryRepository>(client_provider);
    auto order_repository = std::make_shared<nexcart::infrastructure::mysql::MysqlOrderRepository>(client_provider);
    auto payment_repository = std::make_shared<nexcart::infrastructure::mysql::MysqlPaymentRepository>(client_provider);
    auto payment_provider = std::make_shared<nexcart::infrastructure::payments::MockPaymentProvider>();
    auto refresh_token_repository =
        std::make_shared<nexcart::infrastructure::mysql::MysqlRefreshTokenRepository>(client_provider);
    auto password_hasher = std::make_shared<nexcart::infrastructure::security::Argon2PasswordHasher>();
    auto token_service = std::make_shared<nexcart::infrastructure::security::JwtTokenService>(
        auth.jwt_secret, std::chrono::seconds{auth.access_token_ttl_seconds},
        std::chrono::seconds{auth.refresh_token_ttl_seconds});
    auto auth_service = std::make_shared<nexcart::application::auth::AuthService>(
        *user_repository, *refresh_token_repository, *password_hasher, *token_service);
    auto authorization_service = std::make_shared<nexcart::application::authorization::AuthorizationService>();
    auto user_service = std::make_shared<nexcart::application::users::UserService>(
        *user_repository, *address_repository, *authorization_service);
    auto category_service = std::make_shared<nexcart::application::categories::CategoryService>(*category_repository,
                                                                                                *authorization_service);
    auto inventory_service = std::make_shared<nexcart::application::inventory::InventoryService>(
        *inventory_repository, *product_repository, *authorization_service);
    auto product_service = std::make_shared<nexcart::application::products::ProductService>(
        *product_repository, *category_service, *authorization_service, inventory_service.get());
    auto cart_service = std::make_shared<nexcart::application::cart::CartService>(
        *cart_repository, *product_repository, *inventory_service, *authorization_service);
    auto order_service = std::make_shared<nexcart::application::orders::OrderService>(
        *order_repository, *cart_repository, *address_repository, *product_repository, *inventory_service,
        *authorization_service);
    auto payment_service = std::make_shared<nexcart::application::payments::PaymentService>(
        *payment_repository, *order_repository, *payment_provider, *authorization_service);
    auto analytics_service = std::make_shared<nexcart::application::analytics::AnalyticsService>(
        *analytics_repository, *authorization_service);

    app.registerMiddleware(std::make_shared<nexcart::http::AuthMiddleware>(token_service));
    app.registerMiddleware(std::make_shared<nexcart::http::AdminAuthorizationMiddleware>(authorization_service));
    app.registerMiddleware(std::make_shared<nexcart::http::CustomerAuthorizationMiddleware>(authorization_service));
    app.registerController(std::make_shared<nexcart::http::HealthController>());
    app.registerController(std::make_shared<nexcart::http::AuthController>(auth_service));
    app.registerController(std::make_shared<nexcart::http::AuthorizationController>(authorization_service));
    app.registerController(std::make_shared<nexcart::http::CartController>(cart_service));
    app.registerController(std::make_shared<nexcart::http::OrderController>(order_service));
    app.registerController(std::make_shared<nexcart::http::PaymentController>(payment_service));
    app.registerController(std::make_shared<nexcart::http::CategoryController>(category_service));
    app.registerController(std::make_shared<nexcart::http::ProductController>(product_service));
    app.registerController(std::make_shared<nexcart::http::UserController>(user_service));
    app.registerController(std::make_shared<nexcart::http::AdminAnalyticsController>(analytics_service));
    app.registerController(std::make_shared<nexcart::http::AdminCategoryController>(category_service));
    app.registerController(std::make_shared<nexcart::http::AdminInventoryController>(inventory_service));
    app.registerController(std::make_shared<nexcart::http::AdminOrderController>(order_service));
    app.registerController(std::make_shared<nexcart::http::AdminPaymentController>(payment_service));
    app.registerController(std::make_shared<nexcart::http::AdminProductController>(product_service));
    app.registerController(std::make_shared<nexcart::http::AdminUserController>(user_service));

    LOG_INFO << "Configured MySQL database " << database.name << " at " << database.host << ':' << database.port;
    LOG_INFO << "Starting NexCart backend on " << server.host << ':' << server.port;
    app.addListener(server.host, server.port).setThreadNum(server.threads).run();
    return EXIT_SUCCESS;
}
