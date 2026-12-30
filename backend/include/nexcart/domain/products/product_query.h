#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "nexcart/domain/products/product.h"

namespace nexcart::domain::products {

enum class ProductSortField {
    name,
    price,
    created_at,
    updated_at,
};

enum class ProductSortOrder {
    ascending,
    descending,
};

struct ProductListQuery {
    std::size_t page{1};
    std::size_t per_page{20};
    std::optional<std::string> search;
    std::optional<std::uint64_t> category_id;
    std::optional<bool> is_active;
    std::optional<std::string> min_price;
    std::optional<std::string> max_price;
    ProductSortField sort_by{ProductSortField::created_at};
    ProductSortOrder sort_order{ProductSortOrder::descending};
};

struct ProductListResult {
    std::vector<Product> products;
    std::uint64_t total_items{0};
};

[[nodiscard]] std::optional<ProductSortField> parse_product_sort_field(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(ProductSortField field) noexcept;
[[nodiscard]] std::optional<ProductSortOrder> parse_product_sort_order(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(ProductSortOrder order) noexcept;

}
