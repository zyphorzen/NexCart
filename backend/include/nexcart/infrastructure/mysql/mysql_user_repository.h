#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

#include "nexcart/domain/users/user_repository.h"
#include "nexcart/infrastructure/database/db_client_provider.h"

namespace nexcart::infrastructure::mysql {

class MysqlUserRepository final : public domain::users::UserRepository {
public:
    explicit MysqlUserRepository(database::DbClientProvider client_provider);

    [[nodiscard]] std::optional<domain::users::User> find_by_email(std::string_view email) override;
    [[nodiscard]] std::optional<domain::users::User> find_by_id(std::uint64_t user_id) override;
    [[nodiscard]] domain::users::User create(const domain::users::NewUser& new_user) override;
    [[nodiscard]] domain::users::UserListResult list(const domain::users::UserListQuery& query) override;
    [[nodiscard]] domain::users::User update(const domain::users::User& user) override;

private:
    database::DbClientProvider client_provider_;
};

}
