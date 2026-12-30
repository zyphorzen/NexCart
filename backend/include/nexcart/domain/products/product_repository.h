#pragma once

#include <cstdint>
#include <optional>

#include "nexcart/domain/products/product.h"
#include "nexcart/domain/products/product_query.h"

namespace nexcart::domain::products {

class ProductRepository {
public:
    virtual ~ProductRepository() = default;

    [[nodiscard]] virtual std::optional<Product> find_by_id(std::uint64_t product_id) = 0;
    [[nodiscard]] virtual ProductListResult list(const ProductListQuery& query) = 0;
    [[nodiscard]] virtual Product create(const Product& product) = 0;
    [[nodiscard]] virtual Product update(const Product& product, bool replace_images) = 0;
    virtual bool remove(std::uint64_t product_id) = 0;
};

}
