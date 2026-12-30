#include "nexcart/infrastructure/mysql/mysql_address_repository.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <drogon/orm/DbClient.h>
#include <drogon/orm/Result.h>
#include <drogon/orm/Row.h>

#include "nexcart/core/error.h"

namespace nexcart::infrastructure::mysql {
namespace {

constexpr const char* address_select_columns =
    "SELECT id, user_id, label, recipient_name, phone, address_line_1, address_line_2, city, state, "
    "postal_code, country_code, is_default, created_at, updated_at FROM addresses ";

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

domain::users::Address map_address(const drogon::orm::Row& row) {
    domain::users::Address address;
    address.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    address.user_id = static_cast<std::uint64_t>(row["user_id"].as<unsigned long long>());
    address.label = row["label"].as<std::string>();
    address.recipient_name = row["recipient_name"].as<std::string>();
    address.phone = row["phone"].as<std::string>();
    address.address_line_1 = row["address_line_1"].as<std::string>();
    if (!row["address_line_2"].isNull()) {
        address.address_line_2 = row["address_line_2"].as<std::string>();
    }
    address.city = row["city"].as<std::string>();
    if (!row["state"].isNull()) {
        address.state = row["state"].as<std::string>();
    }
    address.postal_code = row["postal_code"].as<std::string>();
    address.country_code = row["country_code"].as<std::string>();
    address.is_default = row["is_default"].as<bool>();
    address.created_at = row["created_at"].as<std::string>();
    address.updated_at = row["updated_at"].as<std::string>();
    return address;
}

std::optional<domain::users::Address> load_address(drogon::orm::DbClient& client, std::uint64_t address_id,
                                                   std::uint64_t user_id) {
    const auto rows =
        client.execSqlSync(std::string{address_select_columns} + "WHERE id = ? AND user_id = ? LIMIT 1",
                           static_cast<unsigned long long>(address_id), static_cast<unsigned long long>(user_id));
    if (rows.empty()) {
        return std::nullopt;
    }
    return map_address(rows[0]);
}

void lock_user(drogon::orm::DbClient& transaction, std::uint64_t user_id) {
    const auto rows = transaction.execSqlSync("SELECT id FROM users WHERE id = ? FOR UPDATE",
                                              static_cast<unsigned long long>(user_id));
    if (rows.empty()) {
        throw core::AppError(core::ErrorCode::not_found, "User not found.");
    }
}

}

MysqlAddressRepository::MysqlAddressRepository(database::DbClientProvider client_provider)
    : client_provider_(std::move(client_provider)) {}

std::vector<domain::users::Address> MysqlAddressRepository::list_by_user(std::uint64_t user_id) {
    const auto client = require_client(client_provider_);
    const auto rows =
        client->execSqlSync(std::string{address_select_columns} + "WHERE user_id = ? ORDER BY is_default DESC, id ASC",
                            static_cast<unsigned long long>(user_id));
    std::vector<domain::users::Address> addresses;
    addresses.reserve(rows.size());
    for (const auto& row : rows) {
        addresses.push_back(map_address(row));
    }
    return addresses;
}

std::optional<domain::users::Address> MysqlAddressRepository::find_by_id_for_user(std::uint64_t address_id,
                                                                                  std::uint64_t user_id) {
    const auto client = require_client(client_provider_);
    return load_address(*client, address_id, user_id);
}

domain::users::Address MysqlAddressRepository::create(const domain::users::Address& address) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        lock_user(*transaction, address.user_id);
        const auto count_rows =
            transaction->execSqlSync("SELECT COUNT(*) AS address_count FROM addresses WHERE user_id = ?",
                                     static_cast<unsigned long long>(address.user_id));
        const bool has_existing = count_rows[0]["address_count"].as<unsigned long long>() > 0U;
        const bool make_default = address.is_default || !has_existing;
        if (make_default && has_existing) {
            transaction->execSqlSync("UPDATE addresses SET is_default = 0 WHERE user_id = ?",
                                     static_cast<unsigned long long>(address.user_id));
        }

        const auto insert_result = transaction->execSqlSync(
            "INSERT INTO addresses (user_id, label, recipient_name, phone, address_line_1, address_line_2, city, "
            "state, postal_code, country_code, is_default) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
            static_cast<unsigned long long>(address.user_id), address.label, address.recipient_name, address.phone,
            address.address_line_1, address.address_line_2, address.city, address.state, address.postal_code,
            address.country_code, make_default ? 1 : 0);
        const auto created =
            load_address(*transaction, static_cast<std::uint64_t>(insert_result.insertId()), address.user_id);
        if (!created.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the created address");
        }
        return *created;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

domain::users::Address MysqlAddressRepository::update(const domain::users::Address& address) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        lock_user(*transaction, address.user_id);
        const auto existing_rows = transaction->execSqlSync(
            "SELECT is_default FROM addresses WHERE id = ? AND user_id = ? FOR UPDATE",
            static_cast<unsigned long long>(address.id), static_cast<unsigned long long>(address.user_id));
        if (existing_rows.empty()) {
            throw core::AppError(core::ErrorCode::not_found, "Address not found.");
        }

        const bool was_default = existing_rows[0]["is_default"].as<bool>();
        bool final_default = address.is_default;
        if (final_default) {
            transaction->execSqlSync("UPDATE addresses SET is_default = 0 WHERE user_id = ?",
                                     static_cast<unsigned long long>(address.user_id));
        } else if (was_default) {
            const auto other_rows = transaction->execSqlSync(
                "SELECT id FROM addresses WHERE user_id = ? AND id <> ? ORDER BY id ASC LIMIT 1 FOR UPDATE",
                static_cast<unsigned long long>(address.user_id), static_cast<unsigned long long>(address.id));
            if (other_rows.empty()) {
                final_default = true;
            } else {
                const auto replacement_id =
                    static_cast<unsigned long long>(other_rows[0]["id"].as<unsigned long long>());
                transaction->execSqlSync("UPDATE addresses SET is_default = 1 WHERE id = ?", replacement_id);
            }
        }

        transaction->execSqlSync(
            "UPDATE addresses SET label = ?, recipient_name = ?, phone = ?, address_line_1 = ?, address_line_2 = ?, "
            "city = ?, state = ?, postal_code = ?, country_code = ?, is_default = ? WHERE id = ? AND user_id = ?",
            address.label, address.recipient_name, address.phone, address.address_line_1, address.address_line_2,
            address.city, address.state, address.postal_code, address.country_code, final_default ? 1 : 0,
            static_cast<unsigned long long>(address.id), static_cast<unsigned long long>(address.user_id));

        const auto updated = load_address(*transaction, address.id, address.user_id);
        if (!updated.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the updated address");
        }
        return *updated;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

bool MysqlAddressRepository::remove(std::uint64_t address_id, std::uint64_t user_id) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        lock_user(*transaction, user_id);
        const auto existing_rows = transaction->execSqlSync(
            "SELECT is_default FROM addresses WHERE id = ? AND user_id = ? FOR UPDATE",
            static_cast<unsigned long long>(address_id), static_cast<unsigned long long>(user_id));
        if (existing_rows.empty()) {
            return false;
        }

        const bool was_default = existing_rows[0]["is_default"].as<bool>();
        transaction->execSqlSync("DELETE FROM addresses WHERE id = ? AND user_id = ?",
                                 static_cast<unsigned long long>(address_id), static_cast<unsigned long long>(user_id));
        if (was_default) {
            const auto remaining = transaction->execSqlSync(
                "SELECT id FROM addresses WHERE user_id = ? ORDER BY id ASC LIMIT 1 FOR UPDATE",
                static_cast<unsigned long long>(user_id));
            if (!remaining.empty()) {
                const auto replacement_id =
                    static_cast<unsigned long long>(remaining[0]["id"].as<unsigned long long>());
                transaction->execSqlSync("UPDATE addresses SET is_default = 1 WHERE id = ?", replacement_id);
            }
        }
        return true;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

}
