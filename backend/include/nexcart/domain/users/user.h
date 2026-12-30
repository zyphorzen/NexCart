#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace nexcart::domain::users {

struct User {
    std::uint64_t id{0};
    std::uint64_t role_id{0};
    std::string role_name;
    std::string email;
    std::string password_hash;
    std::string full_name;
    std::optional<std::string> phone;
    bool is_active{true};
    std::optional<std::string> email_verified_at;
    std::string created_at;
    std::string updated_at;
};

}
