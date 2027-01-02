find_package(Drogon REQUIRED)
find_package(OpenSSL REQUIRED)
find_path(ARGON2_INCLUDE_DIR argon2.h REQUIRED)
find_library(ARGON2_LIBRARY NAMES argon2 REQUIRED)

function(nexcart_configure_target target)
    target_compile_features(${target} PRIVATE cxx_std_23)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wshadow
            -Wnon-virtual-dtor
            -Wold-style-cast
        )
        if(NEXCART_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()

add_library(nexcart_core STATIC
    src/application/analytics/analytics_service.cpp
    src/application/auth/auth_service.cpp
    src/application/authorization/authorization_service.cpp
    src/application/cart/cart_service.cpp
    src/application/categories/category_service.cpp
    src/application/inventory/inventory_service.cpp
    src/application/orders/order_service.cpp
    src/application/payments/payment_service.cpp
    src/application/products/product_service.cpp
    src/application/users/user_service.cpp
    src/config/config_loader.cpp
    src/core/error.cpp
    src/core/money.cpp
    src/core/validation.cpp
    src/domain/authorization/permission.cpp
    src/domain/authorization/permission_policy.cpp
    src/domain/authorization/role.cpp
    src/domain/categories/category_query.cpp
    src/domain/inventory/inventory_query.cpp
    src/domain/orders/order.cpp
    src/domain/orders/order_query.cpp
    src/domain/payments/payment.cpp
    src/domain/payments/payment_query.cpp
    src/domain/products/product_query.cpp
    src/domain/users/user_query.cpp
    src/http/admin_analytics_controller.cpp
    src/http/admin_category_controller.cpp
    src/http/admin_inventory_controller.cpp
    src/http/admin_order_controller.cpp
    src/http/admin_payment_controller.cpp
    src/http/admin_product_controller.cpp
    src/http/admin_user_controller.cpp
    src/http/analytics_payload.cpp
    src/http/api_response.cpp
    src/http/auth_context.cpp
    src/http/auth_controller.cpp
    src/http/auth_middleware.cpp
    src/http/authorization_controller.cpp
    src/http/authorization_middleware.cpp
    src/http/cart_controller.cpp
    src/http/cart_payload.cpp
    src/http/category_controller.cpp
    src/http/category_payload.cpp
    src/http/error_handler.cpp
    src/http/health_controller.cpp
    src/http/inventory_payload.cpp
    src/http/order_controller.cpp
    src/http/order_payload.cpp
    src/http/payload_helpers.cpp
    src/http/payment_controller.cpp
    src/http/payment_payload.cpp
    src/http/product_controller.cpp
    src/http/product_payload.cpp
    src/http/user_controller.cpp
    src/infrastructure/database/migration_runner.cpp
    src/infrastructure/database/mysql_connection.cpp
    src/infrastructure/mysql/mysql_address_repository.cpp
    src/infrastructure/mysql/mysql_analytics_repository.cpp
    src/infrastructure/mysql/mysql_cart_repository.cpp
    src/infrastructure/mysql/mysql_category_repository.cpp
    src/infrastructure/mysql/mysql_inventory_repository.cpp
    src/infrastructure/mysql/mysql_order_repository.cpp
    src/infrastructure/mysql/mysql_payment_repository.cpp
    src/infrastructure/mysql/mysql_product_repository.cpp
    src/infrastructure/mysql/mysql_refresh_token_repository.cpp
    src/infrastructure/mysql/mysql_user_repository.cpp
    src/infrastructure/payments/mock_payment_provider.cpp
    src/infrastructure/security/argon2_password_hasher.cpp
    src/infrastructure/security/jwt_token_service.cpp
)
target_include_directories(nexcart_core PUBLIC include PRIVATE ${ARGON2_INCLUDE_DIR})
target_compile_features(nexcart_core PUBLIC cxx_std_23)
target_link_libraries(nexcart_core PUBLIC Drogon::Drogon PRIVATE OpenSSL::Crypto ${ARGON2_LIBRARY})
nexcart_configure_target(nexcart_core)

add_executable(nexcart_backend src/main.cpp)
target_link_libraries(nexcart_backend PRIVATE nexcart_core)
nexcart_configure_target(nexcart_backend)

add_executable(nexcart_migrate src/migrate_main.cpp)
target_link_libraries(nexcart_migrate PRIVATE nexcart_core)
nexcart_configure_target(nexcart_migrate)

if(BUILD_TESTING)
    find_package(GTest REQUIRED)

    add_executable(nexcart_unit_tests
        tests/unit/analytics_payload_test.cpp
        tests/unit/analytics_service_test.cpp
        tests/unit/api_response_test.cpp
        tests/unit/auth_service_test.cpp
        tests/unit/authorization_middleware_test.cpp
        tests/unit/authorization_policy_test.cpp
        tests/unit/authorization_service_test.cpp
        tests/unit/cart_payload_test.cpp
        tests/unit/cart_service_test.cpp
        tests/unit/category_payload_test.cpp
        tests/unit/category_query_test.cpp
        tests/unit/category_service_test.cpp
        tests/unit/config_loader_test.cpp
        tests/unit/inventory_payload_test.cpp
        tests/unit/inventory_query_test.cpp
        tests/unit/inventory_service_test.cpp
        tests/unit/jwt_token_service_test.cpp
        tests/unit/migration_runner_test.cpp
        tests/unit/mysql_connection_test.cpp
        tests/unit/order_payload_test.cpp
        tests/unit/order_query_test.cpp
        tests/unit/order_service_test.cpp
        tests/unit/password_hasher_test.cpp
        tests/unit/payment_payload_test.cpp
        tests/unit/payment_query_test.cpp
        tests/unit/payment_service_test.cpp
        tests/unit/product_payload_test.cpp
        tests/unit/product_query_test.cpp
        tests/unit/product_service_test.cpp
        tests/unit/schema_migrations_test.cpp
        tests/unit/user_query_test.cpp
        tests/unit/user_service_test.cpp
    )
    target_link_libraries(nexcart_unit_tests PRIVATE nexcart_core GTest::gtest_main)
    target_compile_definitions(nexcart_unit_tests PRIVATE
        NEXCART_MIGRATIONS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/migrations"
    )
    nexcart_configure_target(nexcart_unit_tests)

    add_test(NAME backend_unit_tests COMMAND nexcart_unit_tests)
    add_test(
        NAME backend_startup_smoke
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/startup_smoke_test.sh" "$<TARGET_FILE:nexcart_backend>"
    )
    add_test(
        NAME backend_error_envelope_smoke
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/api_error_smoke_test.sh" "$<TARGET_FILE:nexcart_backend>"
    )
    add_test(
        NAME backend_authorization_smoke
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/authorization_smoke_test.sh" "$<TARGET_FILE:nexcart_backend>"
    )

    set_tests_properties(backend_unit_tests PROPERTIES TIMEOUT 30)
    set_tests_properties(backend_startup_smoke PROPERTIES TIMEOUT 15)
    set_tests_properties(backend_error_envelope_smoke PROPERTIES TIMEOUT 15)
    set_tests_properties(backend_authorization_smoke PROPERTIES TIMEOUT 15)
endif()
