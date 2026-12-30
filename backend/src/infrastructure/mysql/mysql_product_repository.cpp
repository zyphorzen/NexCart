#include "nexcart/infrastructure/mysql/mysql_product_repository.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <drogon/orm/DbClient.h>
#include <drogon/orm/Exception.h>
#include <drogon/orm/Result.h>
#include <drogon/orm/Row.h>

#include "nexcart/core/error.h"

namespace nexcart::infrastructure::mysql {
namespace {

constexpr int duplicate_entry_error_code = 1062;
constexpr int foreign_key_constraint_error_code = 1451;
constexpr int foreign_key_missing_error_code = 1452;
constexpr const char* product_select_columns =
    "SELECT id, category_id, name, slug, sku, description, price, is_active, created_at, updated_at FROM products ";
constexpr const char* product_filter_clause =
    "WHERE (? = '' OR LOCATE(LOWER(?), LOWER(name)) > 0 OR LOCATE(LOWER(?), LOWER(slug)) > 0 "
    "OR LOCATE(LOWER(?), LOWER(sku)) > 0 "
    "OR (description IS NOT NULL AND LOCATE(LOWER(?), LOWER(description)) > 0)) "
    "AND (? = 0 OR category_id = ?) AND (? < 0 OR is_active = ?) "
    "AND price >= ? AND price <= ? ";
constexpr const char* image_select_columns =
    "SELECT id, product_id, url, alt_text, sort_order, created_at, updated_at FROM product_images ";

drogon::orm::DbClientPtr require_client(const database::DbClientProvider& provider) {
    auto client = provider();
    if (client == nullptr) {
        throw core::AppError(core::ErrorCode::service_unavailable);
    }
    return client;
}

std::shared_ptr<drogon::orm::Transaction> begin_transaction(const drogon::orm::DbClientPtr& client) {
    auto transaction = client->newTransaction();
    if (transaction == nullptr) {
        throw core::AppError(core::ErrorCode::service_unavailable);
    }
    return transaction;
}

domain::products::Product map_product(const drogon::orm::Row& row) {
    domain::products::Product product;
    product.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    product.category_id = static_cast<std::uint64_t>(row["category_id"].as<unsigned long long>());
    product.name = row["name"].as<std::string>();
    product.slug = row["slug"].as<std::string>();
    product.sku = row["sku"].as<std::string>();
    if (!row["description"].isNull()) {
        product.description = row["description"].as<std::string>();
    }
    product.price = row["price"].as<std::string>();
    product.is_active = row["is_active"].as<bool>();
    product.created_at = row["created_at"].as<std::string>();
    product.updated_at = row["updated_at"].as<std::string>();
    return product;
}

domain::products::ProductImage map_image(const drogon::orm::Row& row) {
    domain::products::ProductImage image;
    image.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    image.product_id = static_cast<std::uint64_t>(row["product_id"].as<unsigned long long>());
    image.url = row["url"].as<std::string>();
    if (!row["alt_text"].isNull()) {
        image.alt_text = row["alt_text"].as<std::string>();
    }
    image.sort_order = static_cast<std::uint32_t>(row["sort_order"].as<unsigned long long>());
    image.created_at = row["created_at"].as<std::string>();
    image.updated_at = row["updated_at"].as<std::string>();
    return image;
}

std::vector<domain::products::ProductImage> load_images(drogon::orm::DbClient& client, std::uint64_t product_id) {
    const auto rows =
        client.execSqlSync(std::string{image_select_columns} + "WHERE product_id = ? ORDER BY sort_order ASC, id ASC",
                           static_cast<unsigned long long>(product_id));
    std::vector<domain::products::ProductImage> images;
    images.reserve(rows.size());
    for (const auto& row : rows) {
        images.push_back(map_image(row));
    }
    return images;
}

std::optional<domain::products::Product> load_product(drogon::orm::DbClient& client, std::uint64_t product_id) {
    const auto rows = client.execSqlSync(std::string{product_select_columns} + "WHERE id = ? LIMIT 1",
                                         static_cast<unsigned long long>(product_id));
    if (rows.empty()) {
        return std::nullopt;
    }
    auto product = map_product(rows[0]);
    product.images = load_images(client, product_id);
    return product;
}

void insert_images(drogon::orm::DbClient& client, std::uint64_t product_id,
                   const std::vector<domain::products::ProductImage>& images) {
    for (const auto& image : images) {
        client.execSqlSync("INSERT INTO product_images (product_id, url, alt_text, sort_order) VALUES (?, ?, ?, ?)",
                           static_cast<unsigned long long>(product_id), image.url, image.alt_text,
                           static_cast<unsigned long long>(image.sort_order));
    }
}

const char* sort_column_for(domain::products::ProductSortField field) {
    switch (field) {
    case domain::products::ProductSortField::name:
        return "name";
    case domain::products::ProductSortField::price:
        return "price";
    case domain::products::ProductSortField::created_at:
        return "created_at";
    case domain::products::ProductSortField::updated_at:
        return "updated_at";
    }
    return "created_at";
}

bool translate_product_write_error(const drogon::orm::DrogonDbException& error) {
    const auto* sql_error = dynamic_cast<const drogon::orm::SqlError*>(&error.base());
    if (sql_error == nullptr) {
        return false;
    }
    if (sql_error->errcode() == duplicate_entry_error_code) {
        const std::string_view message = error.base().what();
        if (message.find("uq_products_slug") != std::string_view::npos) {
            throw core::AppError(core::ErrorCode::conflict, "A product with this slug already exists.");
        }
        if (message.find("uq_products_sku") != std::string_view::npos) {
            throw core::AppError(core::ErrorCode::conflict, "A product with this SKU already exists.");
        }
        throw core::AppError(core::ErrorCode::conflict, "A product with these values already exists.");
    }
    if (sql_error->errcode() == foreign_key_missing_error_code) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"category_id", "must reference an existing category"}});
    }
    return false;
}

}

MysqlProductRepository::MysqlProductRepository(database::DbClientProvider client_provider)
    : client_provider_(std::move(client_provider)) {}

std::optional<domain::products::Product> MysqlProductRepository::find_by_id(std::uint64_t product_id) {
    const auto client = require_client(client_provider_);
    return load_product(*client, product_id);
}

domain::products::ProductListResult MysqlProductRepository::list(const domain::products::ProductListQuery& query) {
    const auto client = require_client(client_provider_);
    const std::string search = query.search.value_or("");
    const std::uint64_t category_filter = query.category_id.value_or(0U);
    const int active_filter = query.is_active.has_value() ? (*query.is_active ? 1 : 0) : -1;
    const std::string min_price = query.min_price.value_or("0.00");
    const std::string max_price = query.max_price.value_or("9999999999.99");

    const auto count_rows = client->execSqlSync(
        std::string{"SELECT COUNT(*) AS total_items FROM products "} + product_filter_clause, search, search, search,
        search, search, category_filter, category_filter, active_filter, active_filter, min_price, max_price);
    domain::products::ProductListResult result;
    result.total_items = static_cast<std::uint64_t>(count_rows[0]["total_items"].as<unsigned long long>());
    if (result.total_items == 0U) {
        return result;
    }

    const char* sort_column = sort_column_for(query.sort_by);
    const char* direction = query.sort_order == domain::products::ProductSortOrder::ascending ? "ASC" : "DESC";
    const std::size_t offset = (query.page - 1U) * query.per_page;
    const auto rows = client->execSqlSync(
        std::string{product_select_columns} + product_filter_clause + "ORDER BY " + sort_column + " " + direction +
            ", id " + direction + " LIMIT ? OFFSET ?",
        search, search, search, search, search, category_filter, category_filter, active_filter, active_filter,
        min_price, max_price, static_cast<unsigned long long>(query.per_page), static_cast<unsigned long long>(offset));

    result.products.reserve(rows.size());
    for (const auto& row : rows) {
        result.products.push_back(map_product(row));
    }
    for (auto& product : result.products) {
        product.images = load_images(*client, product.id);
    }
    return result;
}

domain::products::Product MysqlProductRepository::create(const domain::products::Product& product) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        std::optional<drogon::orm::Result> insert_result;
        try {
            insert_result.emplace(transaction->execSqlSync(
                "INSERT INTO products (category_id, name, slug, sku, description, price, is_active) "
                "VALUES (?, ?, ?, ?, ?, ?, ?)",
                static_cast<unsigned long long>(product.category_id), product.name, product.slug, product.sku,
                product.description, product.price, product.is_active ? 1 : 0));
        } catch (const drogon::orm::DrogonDbException& error) {
            if (!translate_product_write_error(error)) {
                throw;
            }
        }
        if (!insert_result.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to create the product");
        }
        const auto product_id = static_cast<std::uint64_t>(insert_result->insertId());
        insert_images(*transaction, product_id, product.images);

        const auto created = load_product(*transaction, product_id);
        if (!created.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the created product");
        }
        return *created;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

domain::products::Product MysqlProductRepository::update(const domain::products::Product& product,
                                                         bool replace_images) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto existing_rows = transaction->execSqlSync("SELECT id FROM products WHERE id = ? FOR UPDATE",
                                                            static_cast<unsigned long long>(product.id));
        if (existing_rows.empty()) {
            throw core::AppError(core::ErrorCode::not_found, "Product not found.");
        }

        try {
            transaction->execSqlSync(
                "UPDATE products SET category_id = ?, name = ?, slug = ?, sku = ?, description = ?, price = ?, "
                "is_active = ? WHERE id = ?",
                static_cast<unsigned long long>(product.category_id), product.name, product.slug, product.sku,
                product.description, product.price, product.is_active ? 1 : 0,
                static_cast<unsigned long long>(product.id));
        } catch (const drogon::orm::DrogonDbException& error) {
            if (!translate_product_write_error(error)) {
                throw;
            }
        }

        if (replace_images) {
            transaction->execSqlSync("DELETE FROM product_images WHERE product_id = ?",
                                     static_cast<unsigned long long>(product.id));
            insert_images(*transaction, product.id, product.images);
        }

        const auto updated = load_product(*transaction, product.id);
        if (!updated.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the updated product");
        }
        return *updated;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

bool MysqlProductRepository::remove(std::uint64_t product_id) {
    const auto client = require_client(client_provider_);
    try {
        const auto result =
            client->execSqlSync("DELETE FROM products WHERE id = ?", static_cast<unsigned long long>(product_id));
        return result.affectedRows() > 0U;
    } catch (const drogon::orm::DrogonDbException& error) {
        const auto* sql_error = dynamic_cast<const drogon::orm::SqlError*>(&error.base());
        if (sql_error != nullptr && sql_error->errcode() == foreign_key_constraint_error_code) {
            throw core::AppError(core::ErrorCode::conflict, "Product cannot be deleted while it is in use.");
        }
        throw;
    }
}

}
