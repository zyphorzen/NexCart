#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/application/categories/category_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/inventory/inventory_provisioner.h"
#include "nexcart/domain/products/product.h"
#include "nexcart/domain/products/product_query.h"
#include "nexcart/domain/products/product_repository.h"

namespace nexcart::application::products {

struct ProductImageInput {
    std::string url;
    std::optional<std::string> alt_text;
    std::optional<std::uint32_t> sort_order;
};

struct CreateProductInput {
    std::uint64_t category_id{0};
    std::string name;
    std::optional<std::string> slug;
    std::string sku;
    std::optional<std::string> description;
    std::string price;
    bool is_active{true};
    std::vector<ProductImageInput> images;
};

struct UpdateProductInput {
    std::optional<std::uint64_t> category_id;
    std::optional<std::string> name;
    std::optional<std::string> slug;
    std::optional<std::string> sku;
    std::optional<std::optional<std::string>> description;
    std::optional<std::string> price;
    std::optional<bool> is_active;
    std::optional<std::vector<ProductImageInput>> images;
};

class ProductService {
public:
    ProductService(domain::products::ProductRepository& products, categories::CategoryService& categories,
                   const authorization::AuthorizationService& authorization,
                   domain::inventory::InventoryProvisioner* inventory_provisioner = nullptr);

    [[nodiscard]] domain::products::ProductListResult
    list_public_products(const domain::products::ProductListQuery& query);
    [[nodiscard]] domain::products::Product get_public_product(std::uint64_t product_id);

    [[nodiscard]] domain::products::ProductListResult list_products(std::string_view actor_role,
                                                                    const domain::products::ProductListQuery& query);
    [[nodiscard]] domain::products::Product get_product(std::string_view actor_role, std::uint64_t product_id);
    [[nodiscard]] domain::products::Product create_product(std::string_view actor_role,
                                                           const CreateProductInput& input);
    [[nodiscard]] domain::products::Product update_product(std::string_view actor_role, std::uint64_t product_id,
                                                           const UpdateProductInput& input);
    void delete_product(std::string_view actor_role, std::uint64_t product_id);

private:
    [[nodiscard]] domain::products::ProductListResult
    list_products_for_query(const domain::products::ProductListQuery& query);
    [[nodiscard]] domain::products::Product require_product(std::uint64_t product_id);

    domain::products::ProductRepository& products_;
    categories::CategoryService& categories_;
    const authorization::AuthorizationService& authorization_;
    domain::inventory::InventoryProvisioner* inventory_provisioner_;
};

}
