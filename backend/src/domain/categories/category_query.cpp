#include "nexcart/domain/categories/category_query.h"

#include <optional>
#include <string_view>

namespace nexcart::domain::categories {

std::optional<CategorySortField> parse_category_sort_field(std::string_view value) noexcept {
    if (value == "name") {
        return CategorySortField::name;
    }
    if (value == "created_at") {
        return CategorySortField::created_at;
    }
    if (value == "updated_at") {
        return CategorySortField::updated_at;
    }
    return std::nullopt;
}

std::string_view to_string(CategorySortField field) noexcept {
    switch (field) {
    case CategorySortField::name:
        return "name";
    case CategorySortField::created_at:
        return "created_at";
    case CategorySortField::updated_at:
        return "updated_at";
    }
    return "";
}

std::optional<CategorySortOrder> parse_category_sort_order(std::string_view value) noexcept {
    if (value == "asc") {
        return CategorySortOrder::ascending;
    }
    if (value == "desc") {
        return CategorySortOrder::descending;
    }
    return std::nullopt;
}

std::string_view to_string(CategorySortOrder order) noexcept {
    switch (order) {
    case CategorySortOrder::ascending:
        return "asc";
    case CategorySortOrder::descending:
        return "desc";
    }
    return "";
}

}
