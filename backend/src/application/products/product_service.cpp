#include "nexcart/application/products/product_service.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/core/error.h"
#include "nexcart/core/validation.h"
#include "nexcart/domain/authorization/permission.h"

namespace nexcart::application::products {
namespace {

constexpr std::size_t maximum_name_length = 150;
constexpr std::size_t maximum_slug_length = 180;
constexpr std::size_t maximum_sku_length = 64;
constexpr std::size_t maximum_description_length = 5000;
constexpr std::size_t maximum_url_length = 500;
constexpr std::size_t maximum_alt_text_length = 255;
constexpr std::size_t maximum_images = 20;
constexpr std::uint32_t maximum_sort_order = 10000;
constexpr std::size_t maximum_search_length = 100;
constexpr std::size_t maximum_page = 1000000;
constexpr std::size_t maximum_per_page = 100;
constexpr std::string_view maximum_price_integer_part = "9999999999";
constexpr const char* price_validation_message =
    "must be a non-negative decimal amount up to 9999999999.99 with at most 2 decimal places";

bool is_ascii_alphanumeric(char character) {
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
           (character >= '0' && character <= '9');
}

bool is_ascii_digit(char character) {
    return character >= '0' && character <= '9';
}

bool has_whitespace(std::string_view value) {
    for (const char character : value) {
        if (std::isspace(static_cast<unsigned char>(character)) != 0) {
            return true;
        }
    }
    return false;
}

std::string generate_slug(std::string_view name) {
    std::string slug;
    slug.reserve(name.size());
    bool pending_separator = false;
    for (const char character : name) {
        if (is_ascii_alphanumeric(character)) {
            if (pending_separator && !slug.empty()) {
                slug.push_back('-');
            }
            pending_separator = false;
            slug.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(character))));
        } else {
            pending_separator = true;
        }
    }
    if (slug.size() > maximum_slug_length) {
        slug.resize(maximum_slug_length);
        while (!slug.empty() && slug.back() == '-') {
            slug.pop_back();
        }
    }
    return slug;
}

void normalize_slug(const std::string& value, std::string& target, std::vector<core::ErrorDetail>& details) {
    std::string candidate = core::to_lower_ascii(core::trim(value));
    std::string normalized;
    normalized.reserve(candidate.size());
    bool last_hyphen = false;
    bool invalid_character = false;
    for (const char character : candidate) {
        if ((character >= 'a' && character <= 'z') || (character >= '0' && character <= '9')) {
            normalized.push_back(character);
            last_hyphen = false;
        } else if (character == '-' || character == '_' || character == ' ') {
            if (!normalized.empty() && !last_hyphen) {
                normalized.push_back('-');
                last_hyphen = true;
            }
        } else {
            invalid_character = true;
        }
    }
    while (!normalized.empty() && normalized.back() == '-') {
        normalized.pop_back();
    }

    if (invalid_character) {
        details.push_back({"slug", "must contain only letters, numbers, spaces, underscores, or hyphens"});
        return;
    }
    if (normalized.empty() || normalized.size() > maximum_slug_length) {
        details.push_back({"slug", "must be between 1 and 180 characters"});
        return;
    }
    target = normalized;
}

void normalize_name(const std::string& value, std::string& target, std::vector<core::ErrorDetail>& details) {
    const std::string normalized = core::trim(value);
    if (normalized.empty() || normalized.size() > maximum_name_length) {
        details.push_back({"name", "must be between 1 and 150 characters"});
        return;
    }
    target = normalized;
}

void normalize_sku(const std::string& value, std::string& target, std::vector<core::ErrorDetail>& details) {
    const std::string normalized = core::to_upper_ascii(core::trim(value));
    if (normalized.empty() || normalized.size() > maximum_sku_length) {
        details.push_back({"sku", "must be between 1 and 64 characters"});
        return;
    }
    for (const char character : normalized) {
        if (!is_ascii_alphanumeric(character) && character != '-' && character != '_' && character != '.') {
            details.push_back({"sku", "must contain only letters, numbers, hyphens, underscores, or periods"});
            return;
        }
    }
    target = normalized;
}

void normalize_description(const std::optional<std::string>& value, std::optional<std::string>& target,
                           std::vector<core::ErrorDetail>& details) {
    if (!value.has_value()) {
        target = std::nullopt;
        return;
    }
    const std::string normalized = core::trim(*value);
    if (normalized.empty()) {
        target = std::nullopt;
        return;
    }
    if (normalized.size() > maximum_description_length) {
        details.push_back({"description", "must be at most 5000 characters"});
        return;
    }
    target = normalized;
}

bool normalize_price(const std::string& value, const char* field, std::string& target,
                     std::vector<core::ErrorDetail>& details) {
    const std::string trimmed = core::trim(value);
    const std::size_t dot = trimmed.find('.');
    const std::string_view text{trimmed};
    const std::string_view integer_part = dot == std::string::npos ? text : text.substr(0, dot);
    const std::string_view fractional_part = dot == std::string::npos ? std::string_view{} : text.substr(dot + 1U);

    bool invalid = trimmed.empty() || integer_part.empty();
    for (const char character : integer_part) {
        if (!is_ascii_digit(character)) {
            invalid = true;
        }
    }
    if (dot != std::string::npos) {
        if (fractional_part.empty() || fractional_part.size() > 2U) {
            invalid = true;
        }
        for (const char character : fractional_part) {
            if (!is_ascii_digit(character)) {
                invalid = true;
            }
        }
    }
    if (invalid) {
        details.push_back({field, price_validation_message});
        return false;
    }

    const std::size_t first_nonzero = integer_part.find_first_not_of('0');
    const std::string_view canonical_integer =
        first_nonzero == std::string_view::npos ? std::string_view{"0"} : integer_part.substr(first_nonzero);
    if (canonical_integer.size() > maximum_price_integer_part.size() ||
        (canonical_integer.size() == maximum_price_integer_part.size() &&
         canonical_integer > maximum_price_integer_part)) {
        details.push_back({field, price_validation_message});
        return false;
    }

    std::string canonical_fraction{fractional_part};
    if (canonical_fraction.empty()) {
        canonical_fraction = "00";
    } else if (canonical_fraction.size() == 1U) {
        canonical_fraction.push_back('0');
    }
    target = std::string{canonical_integer} + "." + canonical_fraction;
    return true;
}

int compare_prices(std::string_view left, std::string_view right) {
    const auto split = [](std::string_view price) {
        const std::size_t dot = price.find('.');
        if (dot == std::string_view::npos) {
            return std::pair<std::string_view, std::string_view>{price, std::string_view{}};
        }
        return std::pair<std::string_view, std::string_view>{price.substr(0, dot), price.substr(dot + 1U)};
    };
    const auto [left_integer, left_fraction] = split(left);
    const auto [right_integer, right_fraction] = split(right);
    if (left_integer.size() != right_integer.size()) {
        return left_integer.size() < right_integer.size() ? -1 : 1;
    }
    if (left_integer != right_integer) {
        return left_integer < right_integer ? -1 : 1;
    }
    if (left_fraction != right_fraction) {
        return left_fraction < right_fraction ? -1 : 1;
    }
    return 0;
}

void normalize_images(const std::vector<ProductImageInput>& inputs, std::vector<domain::products::ProductImage>& target,
                      std::vector<core::ErrorDetail>& details) {
    if (inputs.size() > maximum_images) {
        details.push_back({"images", "must contain at most 20 images"});
        return;
    }
    target.reserve(inputs.size());
    for (std::size_t index = 0; index < inputs.size(); ++index) {
        const auto& input = inputs[index];
        const std::string prefix = "images[" + std::to_string(index) + "].";
        auto& image = target.emplace_back();
        image.url = core::trim(input.url);
        if (image.url.empty() || image.url.size() > maximum_url_length) {
            details.push_back({prefix + "url", "must be between 1 and 500 characters"});
        } else if (has_whitespace(image.url)) {
            details.push_back({prefix + "url", "must not contain whitespace"});
        }

        if (input.alt_text.has_value()) {
            std::string alt_text = core::trim(*input.alt_text);
            if (!alt_text.empty()) {
                if (alt_text.size() > maximum_alt_text_length) {
                    details.push_back({prefix + "alt_text", "must be at most 255 characters"});
                } else {
                    image.alt_text = std::move(alt_text);
                }
            }
        }

        if (input.sort_order.has_value()) {
            if (*input.sort_order > maximum_sort_order) {
                details.push_back({prefix + "sort_order", "must be between 0 and 10000"});
            } else {
                image.sort_order = *input.sort_order;
            }
        } else {
            image.sort_order = static_cast<std::uint32_t>(index);
        }
    }
}

bool has_product_change(const UpdateProductInput& input) {
    return input.category_id.has_value() || input.name.has_value() || input.slug.has_value() || input.sku.has_value() ||
           input.description.has_value() || input.price.has_value() || input.is_active.has_value() ||
           input.images.has_value();
}

}

ProductService::ProductService(domain::products::ProductRepository& products, categories::CategoryService& categories,
                               const authorization::AuthorizationService& authorization,
                               domain::inventory::InventoryProvisioner* inventory_provisioner)
    : products_(products), categories_(categories), authorization_(authorization),
      inventory_provisioner_(inventory_provisioner) {}

domain::products::ProductListResult
ProductService::list_public_products(const domain::products::ProductListQuery& query) {
    domain::products::ProductListQuery normalized = query;
    normalized.is_active = true;
    return list_products_for_query(normalized);
}

domain::products::Product ProductService::get_public_product(std::uint64_t product_id) {
    const auto product = products_.find_by_id(product_id);
    if (!product.has_value() || !product->is_active) {
        throw core::AppError(core::ErrorCode::not_found, "Product not found.");
    }
    return *product;
}

domain::products::ProductListResult ProductService::list_products(std::string_view actor_role,
                                                                  const domain::products::ProductListQuery& query) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_products);
    return list_products_for_query(query);
}

domain::products::Product ProductService::get_product(std::string_view actor_role, std::uint64_t product_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_products);
    return require_product(product_id);
}

domain::products::Product ProductService::create_product(std::string_view actor_role, const CreateProductInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_products);
    std::vector<core::ErrorDetail> details;

    domain::products::Product product;
    normalize_name(input.name, product.name, details);
    if (input.slug.has_value()) {
        normalize_slug(*input.slug, product.slug, details);
    } else if (!product.name.empty()) {
        const std::string generated = generate_slug(product.name);
        if (generated.empty()) {
            details.push_back({"slug", "must be provided when a slug cannot be generated from the name"});
        } else {
            product.slug = generated;
        }
    }
    normalize_sku(input.sku, product.sku, details);
    normalize_description(input.description, product.description, details);
    [[maybe_unused]] const bool price_valid = normalize_price(input.price, "price", product.price, details);
    product.is_active = input.is_active;

    if (input.category_id == 0U) {
        details.push_back({"category_id", "must be a positive integer"});
    } else if (!categories_.category_exists(input.category_id)) {
        details.push_back({"category_id", "must reference an existing category"});
    } else {
        product.category_id = input.category_id;
    }

    normalize_images(input.images, product.images, details);

    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    const auto created = products_.create(product);
    if (inventory_provisioner_ != nullptr) {
        inventory_provisioner_->provision_for_product(created.id);
    }
    return created;
}

domain::products::Product ProductService::update_product(std::string_view actor_role, std::uint64_t product_id,
                                                         const UpdateProductInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_products);
    domain::products::Product product = require_product(product_id);
    if (!has_product_change(input)) {
        throw core::AppError(core::ErrorCode::validation_failed, "At least one product field must be provided.");
    }

    std::vector<core::ErrorDetail> details;
    if (input.name.has_value()) {
        normalize_name(*input.name, product.name, details);
    }
    if (input.slug.has_value()) {
        normalize_slug(*input.slug, product.slug, details);
    }
    if (input.sku.has_value()) {
        normalize_sku(*input.sku, product.sku, details);
    }
    if (input.description.has_value()) {
        normalize_description(*input.description, product.description, details);
    }
    if (input.price.has_value()) {
        [[maybe_unused]] const bool price_valid = normalize_price(*input.price, "price", product.price, details);
    }
    if (input.is_active.has_value()) {
        product.is_active = *input.is_active;
    }
    if (input.category_id.has_value()) {
        if (*input.category_id == 0U) {
            details.push_back({"category_id", "must be a positive integer"});
        } else if (!categories_.category_exists(*input.category_id)) {
            details.push_back({"category_id", "must reference an existing category"});
        } else {
            product.category_id = *input.category_id;
        }
    }
    if (input.images.has_value()) {
        std::vector<domain::products::ProductImage> images;
        normalize_images(*input.images, images, details);
        product.images = std::move(images);
    }

    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return products_.update(product, input.images.has_value());
}

void ProductService::delete_product(std::string_view actor_role, std::uint64_t product_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_products);
    [[maybe_unused]] const auto product = require_product(product_id);
    if (!products_.remove(product_id)) {
        throw core::AppError(core::ErrorCode::not_found, "Product not found.");
    }
}

domain::products::ProductListResult
ProductService::list_products_for_query(const domain::products::ProductListQuery& query) {
    std::vector<core::ErrorDetail> details;
    if (query.page < 1U || query.page > maximum_page) {
        details.push_back({"page", "must be between 1 and 1000000"});
    }
    if (query.per_page < 1U || query.per_page > maximum_per_page) {
        details.push_back({"per_page", "must be between 1 and 100"});
    }
    if (query.category_id.has_value() && *query.category_id == 0U) {
        details.push_back({"category_id", "must be a positive integer"});
    }

    domain::products::ProductListQuery normalized = query;
    if (query.search.has_value()) {
        const std::string search = core::trim(*query.search);
        if (search.size() > maximum_search_length) {
            details.push_back({"search", "must be at most 100 characters"});
        } else if (search.empty()) {
            normalized.search = std::nullopt;
        } else {
            normalized.search = search;
        }
    }

    std::string normalized_min_price;
    std::string normalized_max_price;
    bool min_price_valid = !query.min_price.has_value();
    bool max_price_valid = !query.max_price.has_value();
    if (query.min_price.has_value()) {
        min_price_valid = normalize_price(*query.min_price, "min_price", normalized_min_price, details);
        if (min_price_valid) {
            normalized.min_price = normalized_min_price;
        }
    }
    if (query.max_price.has_value()) {
        max_price_valid = normalize_price(*query.max_price, "max_price", normalized_max_price, details);
        if (max_price_valid) {
            normalized.max_price = normalized_max_price;
        }
    }
    if (min_price_valid && max_price_valid && query.min_price.has_value() && query.max_price.has_value() &&
        compare_prices(normalized_min_price, normalized_max_price) > 0) {
        details.push_back({"max_price", "must be greater than or equal to min_price"});
    }

    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return products_.list(normalized);
}

domain::products::Product ProductService::require_product(std::uint64_t product_id) {
    const auto product = products_.find_by_id(product_id);
    if (!product.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Product not found.");
    }
    return *product;
}

}
