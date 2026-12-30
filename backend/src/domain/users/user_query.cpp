#include "nexcart/domain/users/user_query.h"

#include <optional>
#include <string_view>

namespace nexcart::domain::users {

std::optional<UserSortField> parse_user_sort_field(std::string_view value) noexcept {
    if (value == "created_at") {
        return UserSortField::created_at;
    }
    if (value == "updated_at") {
        return UserSortField::updated_at;
    }
    if (value == "email") {
        return UserSortField::email;
    }
    if (value == "full_name") {
        return UserSortField::full_name;
    }
    return std::nullopt;
}

std::string_view to_string(UserSortField field) noexcept {
    switch (field) {
    case UserSortField::created_at:
        return "created_at";
    case UserSortField::updated_at:
        return "updated_at";
    case UserSortField::email:
        return "email";
    case UserSortField::full_name:
        return "full_name";
    }
    return "";
}

std::optional<SortOrder> parse_sort_order(std::string_view value) noexcept {
    if (value == "asc") {
        return SortOrder::ascending;
    }
    if (value == "desc") {
        return SortOrder::descending;
    }
    return std::nullopt;
}

std::string_view to_string(SortOrder order) noexcept {
    switch (order) {
    case SortOrder::ascending:
        return "asc";
    case SortOrder::descending:
        return "desc";
    }
    return "";
}

}
