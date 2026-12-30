#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace nexcart::domain::products {

struct ProductImage {
    std::uint64_t id{0};
    std::uint64_t product_id{0};
    std::string url;
    std::optional<std::string> alt_text;
    std::uint32_t sort_order{0};
    std::string created_at;
    std::string updated_at;
};

struct Product {
    std::uint64_t id{0};
    std::uint64_t category_id{0};
    std::string name;
    std::string slug;
    std::string sku;
    std::optional<std::string> description;
    std::string price;
    bool is_active{true};
    std::vector<ProductImage> images;
    std::string created_at;
    std::string updated_at;
};

}
