#include "nexcart/domain/products/product_query.h"

#include <optional>
#include <string_view>

namespace nexcart::domain::products {

std::optional<ProductSortField> parse_product_sort_field(std::string_view value) noexcept {
    if (value == "name") {
        return ProductSortField::name;
    }
    if (value == "price") {
        return ProductSortField::price;
    }
    if (value == "created_at") {
        return ProductSortField::created_at;
    }
    if (value == "updated_at") {
        return ProductSortField::updated_at;
    }
    return std::nullopt;
}

std::string_view to_string(ProductSortField field) noexcept {
    switch (field) {
    case ProductSortField::name:
        return "name";
    case ProductSortField::price:
        return "price";
    case ProductSortField::created_at:
        return "created_at";
    case ProductSortField::updated_at:
        return "updated_at";
    }
    return "";
}

std::optional<ProductSortOrder> parse_product_sort_order(std::string_view value) noexcept {
    if (value == "asc") {
        return ProductSortOrder::ascending;
    }
    if (value == "desc") {
        return ProductSortOrder::descending;
    }
    return std::nullopt;
}

std::string_view to_string(ProductSortOrder order) noexcept {
    switch (order) {
    case ProductSortOrder::ascending:
        return "asc";
    case ProductSortOrder::descending:
        return "desc";
    }
    return "";
}

}
