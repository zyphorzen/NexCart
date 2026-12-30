#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "nexcart/domain/users/user.h"

namespace nexcart::domain::users {

enum class UserSortField {
    created_at,
    updated_at,
    email,
    full_name,
};

enum class SortOrder {
    ascending,
    descending,
};

struct UserListQuery {
    std::size_t page{1};
    std::size_t per_page{20};
    std::optional<std::string> search;
    std::optional<std::string> role_name;
    std::optional<bool> is_active;
    UserSortField sort_by{UserSortField::created_at};
    SortOrder sort_order{SortOrder::descending};
};

struct UserListResult {
    std::vector<User> users;
    std::uint64_t total_items{0};
};

[[nodiscard]] std::optional<UserSortField> parse_user_sort_field(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(UserSortField field) noexcept;
[[nodiscard]] std::optional<SortOrder> parse_sort_order(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(SortOrder order) noexcept;

}
