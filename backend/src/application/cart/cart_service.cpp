#include "nexcart/application/cart/cart_service.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/core/error.h"
#include "nexcart/domain/cart/cart.h"
#include "nexcart/domain/products/product.h"

namespace nexcart::application::cart {
namespace {

std::uint64_t parse_price_cents(std::string_view price) {
    const std::size_t dot = price.find('.');
    const std::string_view integer_part = dot == std::string_view::npos ? price : price.substr(0, dot);
    const std::string_view fractional_part =
        dot == std::string_view::npos ? std::string_view{} : price.substr(dot + 1U);
    if (integer_part.empty() || fractional_part.size() > 2U) {
        throw core::AppError(core::ErrorCode::internal_error);
    }
    std::uint64_t cents = 0;
    for (const char character : integer_part) {
        if (character < '0' || character > '9') {
            throw core::AppError(core::ErrorCode::internal_error);
        }
        cents = cents * 10U + static_cast<std::uint64_t>(character - '0');
    }
    cents *= 100U;
    std::uint32_t fraction = 0;
    for (std::size_t index = 0; index < fractional_part.size(); ++index) {
        const char character = fractional_part[index];
        if (character < '0' || character > '9') {
            throw core::AppError(core::ErrorCode::internal_error);
        }
        const std::uint32_t digit = static_cast<std::uint32_t>(character - '0');
        fraction += digit * (index == 0U ? 10U : 1U);
    }
    return cents + fraction;
}

std::string format_cents_digits(std::string digits) {
    if (digits.size() < 3U) {
        digits.insert(0U, 3U - digits.size(), '0');
    }
    const std::size_t point = digits.size() - 2U;
    return digits.substr(0U, point) + "." + digits.substr(point);
}

std::string format_cents(std::uint64_t cents) {
    return format_cents_digits(std::to_string(cents));
}

std::string add_cents_digits(std::string_view left, std::string_view right) {
    std::string result;
    result.reserve(std::max(left.size(), right.size()) + 1U);
    std::size_t left_index = left.size();
    std::size_t right_index = right.size();
    std::uint32_t carry = 0;
    while (left_index > 0U || right_index > 0U || carry > 0U) {
        std::uint32_t sum = carry;
        if (left_index > 0U) {
            sum += static_cast<std::uint32_t>(left[--left_index] - '0');
        }
        if (right_index > 0U) {
            sum += static_cast<std::uint32_t>(right[--right_index] - '0');
        }
        result.push_back(static_cast<char>('0' + (sum % 10U)));
        carry = sum / 10U;
    }
    std::reverse(result.begin(), result.end());
    return result;
}

void append_quantity_error(std::uint32_t quantity, std::vector<core::ErrorDetail>& details) {
    if (quantity == 0U || quantity > domain::cart::maximum_cart_item_quantity) {
        details.push_back({"quantity", "must be between 1 and 1000000"});
    }
}

}

CartService::CartService(domain::cart::CartRepository& carts, domain::products::ProductRepository& products,
                         inventory::InventoryService& inventory,
                         const authorization::AuthorizationService& authorization)
    : carts_(carts), products_(products), inventory_(inventory), authorization_(authorization) {}

CartView CartService::get_cart(std::string_view actor_role, std::uint64_t user_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_own_cart);
    return load_cart_view(user_id);
}

CartMutationResult CartService::add_item(std::string_view actor_role, std::uint64_t user_id,
                                         const AddCartItemInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_own_cart);
    std::vector<core::ErrorDetail> details;
    if (input.product_id == 0U) {
        details.push_back({"product_id", "must be a positive integer"});
    }
    append_quantity_error(input.quantity, details);
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }

    [[maybe_unused]] const auto product = require_active_product(input.product_id);
    const auto available = inventory_.available_quantity(input.product_id);
    if (available < input.quantity) {
        throw core::AppError(core::ErrorCode::conflict, "Insufficient stock.");
    }

    const auto cart = carts_.get_or_create_by_user_id(user_id);
    const auto mutation = carts_.add_item(cart.id, input.product_id, input.quantity, available);
    return CartMutationResult{load_cart_view(user_id), mutation.created};
}

CartView CartService::update_item(std::string_view actor_role, std::uint64_t user_id, std::uint64_t item_id,
                                  const UpdateCartItemInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_own_cart);
    std::vector<core::ErrorDetail> details;
    append_quantity_error(input.quantity, details);
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }

    const auto item = carts_.find_item_for_user(user_id, item_id);
    if (!item.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Cart item not found.");
    }
    [[maybe_unused]] const auto product = require_active_product(item->product_id);
    const auto available = inventory_.available_quantity(item->product_id);
    if (available < input.quantity) {
        throw core::AppError(core::ErrorCode::conflict, "Insufficient stock.");
    }
    if (!carts_.update_item_quantity(user_id, item_id, input.quantity)) {
        throw core::AppError(core::ErrorCode::not_found, "Cart item not found.");
    }
    return load_cart_view(user_id);
}

void CartService::remove_item(std::string_view actor_role, std::uint64_t user_id, std::uint64_t item_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_own_cart);
    if (!carts_.remove_item(user_id, item_id)) {
        throw core::AppError(core::ErrorCode::not_found, "Cart item not found.");
    }
}

CartView CartService::load_cart_view(std::uint64_t user_id) {
    const auto cart = carts_.get_or_create_by_user_id(user_id);
    CartView view;
    view.id = cart.id;
    view.user_id = cart.user_id;
    view.created_at = cart.created_at;
    view.updated_at = cart.updated_at;
    std::string subtotal_digits{"0"};
    view.items.reserve(cart.items.size());
    for (const auto& item : cart.items) {
        const auto product = products_.find_by_id(item.product_id);
        if (!product.has_value()) {
            continue;
        }
        const auto available = inventory_.available_quantity(item.product_id);
        const std::uint64_t price_cents = parse_price_cents(product->price);
        const std::uint64_t line_cents = price_cents * static_cast<std::uint64_t>(item.quantity);
        const std::string line_digits = std::to_string(line_cents);
        subtotal_digits = add_cents_digits(subtotal_digits, line_digits);

        CartItemView item_view;
        item_view.id = item.id;
        item_view.product_id = item.product_id;
        item_view.name = product->name;
        item_view.slug = product->slug;
        item_view.sku = product->sku;
        item_view.price = product->price;
        item_view.quantity = item.quantity;
        item_view.line_total = format_cents(line_cents);
        item_view.available_quantity = available;
        item_view.is_available = product->is_active && available >= item.quantity;
        item_view.created_at = item.created_at;
        item_view.updated_at = item.updated_at;
        view.items.push_back(std::move(item_view));
        view.total_quantity += static_cast<std::uint64_t>(item.quantity);
    }
    view.subtotal = format_cents_digits(std::move(subtotal_digits));
    return view;
}

domain::products::Product CartService::require_active_product(std::uint64_t product_id) {
    const auto product = products_.find_by_id(product_id);
    if (!product.has_value() || !product->is_active) {
        throw core::AppError(core::ErrorCode::not_found, "Product not found.");
    }
    return *product;
}

}
