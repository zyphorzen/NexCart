#include <gtest/gtest.h>

#include <string>

#include "nexcart/infrastructure/database/migration_runner.h"

namespace {

using nexcart::infrastructure::database::load_migrations;
using nexcart::infrastructure::database::split_sql_statements;

TEST(SchemaMigrationsTest, LoadsSchemaMigrationsInOrder) {
    const auto migrations = load_migrations(NEXCART_MIGRATIONS_DIR);

    ASSERT_TRUE(migrations.has_value()) << migrations.error().message;
    ASSERT_EQ(migrations->size(), 16U);
    EXPECT_EQ((*migrations)[0].version, "0001_create_roles_table");
    EXPECT_EQ((*migrations)[1].version, "0002_create_users_table");
    EXPECT_EQ((*migrations)[2].version, "0003_create_addresses_table");
    EXPECT_EQ((*migrations)[3].version, "0004_seed_roles");
    EXPECT_EQ((*migrations)[4].version, "0005_create_refresh_tokens_table");
    EXPECT_EQ((*migrations)[5].version, "0006_create_categories_table");
    EXPECT_EQ((*migrations)[6].version, "0007_create_products_table");
    EXPECT_EQ((*migrations)[7].version, "0008_create_product_images_table");
    EXPECT_EQ((*migrations)[8].version, "0009_create_inventory_items_table");
    EXPECT_EQ((*migrations)[9].version, "0010_create_inventory_adjustments_table");
    EXPECT_EQ((*migrations)[10].version, "0011_seed_inventory_items");
    EXPECT_EQ((*migrations)[11].version, "0012_create_carts_table");
    EXPECT_EQ((*migrations)[12].version, "0013_create_cart_items_table");
    EXPECT_EQ((*migrations)[13].version, "0014_create_orders_table");
    EXPECT_EQ((*migrations)[14].version, "0015_create_order_items_table");
    EXPECT_EQ((*migrations)[15].version, "0016_create_payments_table");
}

TEST(SchemaMigrationsTest, DefinesIdentityCatalogAndCategoryConstraints) {
    const auto migrations = load_migrations(NEXCART_MIGRATIONS_DIR);

    ASSERT_TRUE(migrations.has_value()) << migrations.error().message;
    ASSERT_EQ(migrations->size(), 16U);

    const auto role_statements = split_sql_statements((*migrations)[0].sql);
    ASSERT_EQ(role_statements.size(), 1U);
    EXPECT_NE(role_statements[0].find("CREATE TABLE roles"), std::string::npos);
    EXPECT_NE(role_statements[0].find("CONSTRAINT uq_roles_name UNIQUE (name)"), std::string::npos);

    const auto user_statements = split_sql_statements((*migrations)[1].sql);
    ASSERT_EQ(user_statements.size(), 1U);
    EXPECT_NE(user_statements[0].find("CREATE TABLE users"), std::string::npos);
    EXPECT_NE(user_statements[0].find("CONSTRAINT uq_users_email UNIQUE (email)"), std::string::npos);
    EXPECT_NE(user_statements[0].find("CONSTRAINT fk_users_role_id FOREIGN KEY (role_id) REFERENCES roles (id)"),
              std::string::npos);
    EXPECT_NE(user_statements[0].find("INDEX idx_users_role_id (role_id)"), std::string::npos);

    const auto address_statements = split_sql_statements((*migrations)[2].sql);
    ASSERT_EQ(address_statements.size(), 1U);
    EXPECT_NE(address_statements[0].find("CREATE TABLE addresses"), std::string::npos);
    EXPECT_NE(address_statements[0].find("CONSTRAINT fk_addresses_user_id FOREIGN KEY (user_id) REFERENCES users (id) "
                                         "ON DELETE CASCADE ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(address_statements[0].find("INDEX idx_addresses_user_id (user_id)"), std::string::npos);

    const auto seed_statements = split_sql_statements((*migrations)[3].sql);
    ASSERT_EQ(seed_statements.size(), 1U);
    EXPECT_NE(seed_statements[0].find("INSERT INTO roles (name, description)"), std::string::npos);
    EXPECT_NE(seed_statements[0].find("'customer'"), std::string::npos);
    EXPECT_NE(seed_statements[0].find("'admin'"), std::string::npos);

    const auto refresh_token_statements = split_sql_statements((*migrations)[4].sql);
    ASSERT_EQ(refresh_token_statements.size(), 1U);
    EXPECT_NE(refresh_token_statements[0].find("CREATE TABLE refresh_tokens"), std::string::npos);
    EXPECT_NE(refresh_token_statements[0].find("CONSTRAINT uq_refresh_tokens_token_hash UNIQUE (token_hash)"),
              std::string::npos);
    EXPECT_NE(refresh_token_statements[0].find("CONSTRAINT fk_refresh_tokens_user_id FOREIGN KEY (user_id) "
                                               "REFERENCES users (id) ON DELETE CASCADE ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(refresh_token_statements[0].find("INDEX idx_refresh_tokens_user_id (user_id)"), std::string::npos);

    const auto category_statements = split_sql_statements((*migrations)[5].sql);
    ASSERT_EQ(category_statements.size(), 1U);
    EXPECT_NE(category_statements[0].find("CREATE TABLE categories"), std::string::npos);
    EXPECT_NE(category_statements[0].find("CONSTRAINT uq_categories_name UNIQUE (name)"), std::string::npos);
    EXPECT_NE(category_statements[0].find("CONSTRAINT uq_categories_slug UNIQUE (slug)"), std::string::npos);
    EXPECT_NE(category_statements[0].find("CONSTRAINT fk_categories_parent_id FOREIGN KEY (parent_id) REFERENCES "
                                          "categories (id) ON DELETE RESTRICT ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(category_statements[0].find("CONSTRAINT chk_categories_not_self_parent CHECK (parent_id IS NULL OR "
                                          "parent_id <> id)"),
              std::string::npos);
    EXPECT_NE(category_statements[0].find("INDEX idx_categories_parent_id (parent_id)"), std::string::npos);
    EXPECT_NE(category_statements[0].find("INDEX idx_categories_is_active (is_active)"), std::string::npos);

    const auto product_statements = split_sql_statements((*migrations)[6].sql);
    ASSERT_EQ(product_statements.size(), 1U);
    EXPECT_NE(product_statements[0].find("CREATE TABLE products"), std::string::npos);
    EXPECT_NE(product_statements[0].find("CONSTRAINT uq_products_slug UNIQUE (slug)"), std::string::npos);
    EXPECT_NE(product_statements[0].find("CONSTRAINT uq_products_sku UNIQUE (sku)"), std::string::npos);
    EXPECT_NE(product_statements[0].find("CONSTRAINT fk_products_category_id FOREIGN KEY (category_id) REFERENCES "
                                         "categories (id) ON DELETE RESTRICT ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(product_statements[0].find("price DECIMAL(12, 2) NOT NULL"), std::string::npos);
    EXPECT_NE(product_statements[0].find("CONSTRAINT chk_products_price_non_negative CHECK (price >= 0)"),
              std::string::npos);
    EXPECT_NE(product_statements[0].find("INDEX idx_products_category_id (category_id)"), std::string::npos);

    const auto product_image_statements = split_sql_statements((*migrations)[7].sql);
    ASSERT_EQ(product_image_statements.size(), 1U);
    EXPECT_NE(product_image_statements[0].find("CREATE TABLE product_images"), std::string::npos);
    EXPECT_NE(product_image_statements[0].find("CONSTRAINT fk_product_images_product_id FOREIGN KEY (product_id) "
                                               "REFERENCES products (id) ON DELETE CASCADE ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(product_image_statements[0].find("INDEX idx_product_images_product_id (product_id)"), std::string::npos);

    const auto inventory_item_statements = split_sql_statements((*migrations)[8].sql);
    ASSERT_EQ(inventory_item_statements.size(), 1U);
    EXPECT_NE(inventory_item_statements[0].find("CREATE TABLE inventory_items"), std::string::npos);
    EXPECT_NE(inventory_item_statements[0].find("CONSTRAINT uq_inventory_items_product_id UNIQUE (product_id)"),
              std::string::npos);
    EXPECT_NE(inventory_item_statements[0].find("CONSTRAINT fk_inventory_items_product_id FOREIGN KEY (product_id) "
                                                "REFERENCES products (id) ON DELETE CASCADE ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(inventory_item_statements[0].find("quantity_on_hand INT UNSIGNED NOT NULL DEFAULT 0"), std::string::npos);
    EXPECT_NE(inventory_item_statements[0].find("quantity_reserved INT UNSIGNED NOT NULL DEFAULT 0"),
              std::string::npos);
    EXPECT_NE(inventory_item_statements[0].find("CONSTRAINT chk_inventory_items_reserved_not_exceed_on_hand "
                                                "CHECK (quantity_reserved <= quantity_on_hand)"),
              std::string::npos);

    const auto inventory_adjustment_statements = split_sql_statements((*migrations)[9].sql);
    ASSERT_EQ(inventory_adjustment_statements.size(), 1U);
    EXPECT_NE(inventory_adjustment_statements[0].find("CREATE TABLE inventory_adjustments"), std::string::npos);
    EXPECT_NE(inventory_adjustment_statements[0].find("CONSTRAINT fk_inventory_adjustments_product_id FOREIGN KEY "
                                                      "(product_id) REFERENCES products (id) ON DELETE CASCADE "
                                                      "ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(inventory_adjustment_statements[0].find("CONSTRAINT chk_inventory_adjustments_delta_non_zero "
                                                      "CHECK (delta <> 0)"),
              std::string::npos);
    EXPECT_NE(inventory_adjustment_statements[0].find("INDEX idx_inventory_adjustments_product_id (product_id)"),
              std::string::npos);

    const auto inventory_seed_statements = split_sql_statements((*migrations)[10].sql);
    ASSERT_EQ(inventory_seed_statements.size(), 1U);
    EXPECT_NE(inventory_seed_statements[0].find("INSERT INTO inventory_items (product_id) SELECT id FROM products"),
              std::string::npos);

    const auto cart_statements = split_sql_statements((*migrations)[11].sql);
    ASSERT_EQ(cart_statements.size(), 1U);
    EXPECT_NE(cart_statements[0].find("CREATE TABLE carts"), std::string::npos);
    EXPECT_NE(cart_statements[0].find("CONSTRAINT uq_carts_user_id UNIQUE (user_id)"), std::string::npos);
    EXPECT_NE(cart_statements[0].find("CONSTRAINT fk_carts_user_id FOREIGN KEY (user_id) REFERENCES users (id) "
                                      "ON DELETE CASCADE ON UPDATE CASCADE"),
              std::string::npos);

    const auto cart_item_statements = split_sql_statements((*migrations)[12].sql);
    ASSERT_EQ(cart_item_statements.size(), 1U);
    EXPECT_NE(cart_item_statements[0].find("CREATE TABLE cart_items"), std::string::npos);
    EXPECT_NE(cart_item_statements[0].find("CONSTRAINT uq_cart_items_cart_product UNIQUE (cart_id, product_id)"),
              std::string::npos);
    EXPECT_NE(cart_item_statements[0].find("CONSTRAINT fk_cart_items_cart_id FOREIGN KEY (cart_id) REFERENCES "
                                           "carts (id) ON DELETE CASCADE ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(cart_item_statements[0].find("CONSTRAINT fk_cart_items_product_id FOREIGN KEY (product_id) REFERENCES "
                                           "products (id) ON DELETE RESTRICT ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(cart_item_statements[0].find("CONSTRAINT chk_cart_items_quantity_positive CHECK (quantity > 0)"),
              std::string::npos);
    EXPECT_NE(cart_item_statements[0].find("CONSTRAINT chk_cart_items_quantity_maximum CHECK (quantity <= 1000000)"),
              std::string::npos);
    EXPECT_NE(cart_item_statements[0].find("INDEX idx_cart_items_cart_id (cart_id)"), std::string::npos);
    EXPECT_NE(cart_item_statements[0].find("INDEX idx_cart_items_product_id (product_id)"), std::string::npos);

    const auto order_statements = split_sql_statements((*migrations)[13].sql);
    ASSERT_EQ(order_statements.size(), 1U);
    EXPECT_NE(order_statements[0].find("CREATE TABLE orders"), std::string::npos);
    EXPECT_NE(order_statements[0].find("CONSTRAINT fk_orders_user_id FOREIGN KEY (user_id) REFERENCES users (id) "
                                       "ON DELETE RESTRICT ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(order_statements[0].find("CONSTRAINT chk_orders_status_valid CHECK (status IN ('pending', "
                                       "'confirmed', 'processing', 'shipped', 'delivered', 'cancelled'))"),
              std::string::npos);
    EXPECT_NE(order_statements[0].find("INDEX idx_orders_user_id (user_id)"), std::string::npos);
    EXPECT_NE(order_statements[0].find("INDEX idx_orders_status (status)"), std::string::npos);
    EXPECT_NE(order_statements[0].find("INDEX idx_orders_created_at (created_at)"), std::string::npos);

    const auto order_item_statements = split_sql_statements((*migrations)[14].sql);
    ASSERT_EQ(order_item_statements.size(), 1U);
    EXPECT_NE(order_item_statements[0].find("CREATE TABLE order_items"), std::string::npos);
    EXPECT_NE(order_item_statements[0].find("CONSTRAINT uq_order_items_order_product UNIQUE (order_id, product_id)"),
              std::string::npos);
    EXPECT_NE(order_item_statements[0].find("CONSTRAINT fk_order_items_order_id FOREIGN KEY (order_id) REFERENCES "
                                            "orders (id) ON DELETE CASCADE ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(order_item_statements[0].find("CONSTRAINT fk_order_items_product_id FOREIGN KEY (product_id) "
                                            "REFERENCES products (id) ON DELETE RESTRICT ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(order_item_statements[0].find("CONSTRAINT chk_order_items_line_total_matches "
                                            "CHECK (line_total = unit_price * quantity)"),
              std::string::npos);
    EXPECT_NE(order_item_statements[0].find("INDEX idx_order_items_order_id (order_id)"), std::string::npos);
    EXPECT_NE(order_item_statements[0].find("INDEX idx_order_items_product_id (product_id)"), std::string::npos);

    const auto payment_statements = split_sql_statements((*migrations)[15].sql);
    ASSERT_EQ(payment_statements.size(), 1U);
    EXPECT_NE(payment_statements[0].find("CREATE TABLE payments"), std::string::npos);
    EXPECT_NE(payment_statements[0].find("CONSTRAINT uq_payments_user_idempotency_key UNIQUE (user_id, "
                                         "idempotency_key)"),
              std::string::npos);
    EXPECT_NE(payment_statements[0].find("CONSTRAINT fk_payments_order_id FOREIGN KEY (order_id) REFERENCES "
                                         "orders (id) ON DELETE RESTRICT ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(payment_statements[0].find("CONSTRAINT fk_payments_user_id FOREIGN KEY (user_id) REFERENCES "
                                         "users (id) ON DELETE RESTRICT ON UPDATE CASCADE"),
              std::string::npos);
    EXPECT_NE(payment_statements[0].find("CONSTRAINT chk_payments_status_valid CHECK (status IN ('pending', "
                                         "'paid', 'failed', 'cancelled', 'refunded'))"),
              std::string::npos);
    EXPECT_NE(payment_statements[0].find("CONSTRAINT chk_payments_amount_non_negative CHECK (amount >= 0)"),
              std::string::npos);
    EXPECT_NE(payment_statements[0].find("CONSTRAINT chk_payments_currency_length CHECK (CHAR_LENGTH(currency) = 3)"),
              std::string::npos);
    EXPECT_NE(payment_statements[0].find("INDEX idx_payments_order_id (order_id)"), std::string::npos);
    EXPECT_NE(payment_statements[0].find("INDEX idx_payments_user_id (user_id)"), std::string::npos);
    EXPECT_NE(payment_statements[0].find("INDEX idx_payments_status (status)"), std::string::npos);
}

TEST(SchemaMigrationsTest, MigrationFilesContainNoComments) {
    const auto migrations = load_migrations(NEXCART_MIGRATIONS_DIR);

    ASSERT_TRUE(migrations.has_value()) << migrations.error().message;

    for (const auto& migration : *migrations) {
        EXPECT_EQ(migration.sql.find("--"), std::string::npos) << migration.version;
        EXPECT_EQ(migration.sql.find("/*"), std::string::npos) << migration.version;
        EXPECT_EQ(migration.sql.find("#"), std::string::npos) << migration.version;
    }
}

}
