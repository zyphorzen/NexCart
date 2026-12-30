#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "nexcart/domain/categories/category.h"

namespace nexcart::domain::categories {

enum class CategorySortField {
    name,
    created_at,
    updated_at,
};

enum class CategorySortOrder {
    ascending,
    descending,
};

struct CategoryListQuery {
    std::size_t page{1};
    std::size_t per_page{20};
    std::optional<std::string> search;
    std::optional<std::uint64_t> parent_id;
    std::optional<bool> is_active;
    CategorySortField sort_by{CategorySortField::name};
    CategorySortOrder sort_order{CategorySortOrder::ascending};
};

struct CategoryListResult {
    std::vector<Category> categories;
    std::uint64_t total_items{0};
};

[[nodiscard]] std::optional<CategorySortField> parse_category_sort_field(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(CategorySortField field) noexcept;
[[nodiscard]] std::optional<CategorySortOrder> parse_category_sort_order(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(CategorySortOrder order) noexcept;

}
