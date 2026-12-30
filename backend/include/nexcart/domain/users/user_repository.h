#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "nexcart/domain/users/user.h"
#include "nexcart/domain/users/user_query.h"

namespace nexcart::domain::users {

struct NewUser {
    std::string role_name;
    std::string email;
    std::string password_hash;
    std::string full_name;
    std::optional<std::string> phone;
};

class UserRepository {
public:
    virtual ~UserRepository() = default;

    [[nodiscard]] virtual std::optional<User> find_by_email(std::string_view email) = 0;
    [[nodiscard]] virtual std::optional<User> find_by_id(std::uint64_t user_id) = 0;
    [[nodiscard]] virtual User create(const NewUser& new_user) = 0;
    [[nodiscard]] virtual UserListResult list(const UserListQuery& query) = 0;
    [[nodiscard]] virtual User update(const User& user) = 0;
};

}
