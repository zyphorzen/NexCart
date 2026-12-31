#include "nexcart/application/orders/order_service.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/core/error.h"
#include "nexcart/core/money.h"
#include "nexcart/domain/authorization/permission.h"
#include "nexcart/domain/cart/cart.h"
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/orders/order_query.h"
#include "nexcart/domain/orders/order_repository.h"
#include "nexcart/domain/products/product.h"
#include "nexcart/domain/users/address.h"

namespace nexcart::application::orders {
namespace {

constexpr std::uint64_t maximum_order_amount_cents = 999999999999999999ULL;
constexpr std::size_t maximum_page = 1000000;
constexpr std::size_t maximum_per_page = 100;

}

OrderService::OrderService(domain::orders::OrderRepository& orders, domain::cart::CartRepository& carts,
                           domain::users::AddressRepository& addresses, domain::products::ProductRepository& products,
                           inventory::InventoryService& inventory,
                           const authorization::AuthorizationService& authorization)
    : orders_(orders), carts_(carts), addresses_(addresses), products_(products), inventory_(inventory),
      authorization_(authorization) {}

domain::orders::Order OrderService::create_order(std::string_view actor_role, std::uint64_t user_id,
                                                 const CheckoutInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::place_orders);
    if (input.address_id == 0U) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"address_id", "must be a positive integer"}});
    }

    const auto address = addresses_.find_by_id_for_user(input.address_id, user_id);
    if (!address.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Address not found.");
    }
    const auto cart = carts_.get_or_create_by_user_id(user_id);
    if (cart.items.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"cart", "must contain at least one item"}});
    }
    return orders_.create_from_cart(build_order_draft(user_id, *address, cart));
}

domain::orders::OrderListResult OrderService::list_orders(std::string_view actor_role, std::uint64_t user_id,
                                                          const domain::orders::OrderListQuery& query) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::view_own_orders);
    validate_query(query, false);
    domain::orders::OrderListQuery scoped = query;
    scoped.user_id = user_id;
    return orders_.list(scoped);
}

domain::orders::Order OrderService::get_order(std::string_view actor_role, std::uint64_t user_id,
                                              std::uint64_t order_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::view_own_orders);
    if (order_id == 0U) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"id", "must be a positive integer"}});
    }
    const auto order = orders_.find_by_id_for_user(order_id, user_id);
    if (!order.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Order not found.");
    }
    return *order;
}

domain::orders::Order OrderService::cancel_order(std::string_view actor_role, std::uint64_t user_id,
                                                 std::uint64_t order_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::place_orders);
    if (order_id == 0U) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"id", "must be a positive integer"}});
    }
    const auto order = orders_.find_by_id_for_user(order_id, user_id);
    if (!order.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Order not found.");
    }
    if (!domain::orders::is_customer_cancellable(order->status)) {
        throw core::AppError(core::ErrorCode::conflict, "Order cannot be cancelled.");
    }
    return orders_.cancel(order->id, std::optional<std::uint64_t>{user_id}, order->status);
}

domain::orders::OrderListResult OrderService::list_all_orders(std::string_view actor_role,
                                                              const domain::orders::OrderListQuery& query) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_orders);
    validate_query(query, true);
    return orders_.list(query);
}

domain::orders::Order OrderService::get_any_order(std::string_view actor_role, std::uint64_t order_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_orders);
    if (order_id == 0U) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"id", "must be a positive integer"}});
    }
    return require_order(order_id);
}

domain::orders::Order OrderService::update_order_status(std::string_view actor_role, std::uint64_t order_id,
                                                        const UpdateOrderStatusInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_orders);
    if (order_id == 0U) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"id", "must be a positive integer"}});
    }
    const auto order = require_order(order_id);
    if (!domain::orders::can_transition(order.status, input.status)) {
        throw core::AppError(core::ErrorCode::conflict, "Invalid order status transition.");
    }
    if (input.status == domain::orders::OrderStatus::cancelled) {
        return orders_.cancel(order.id, std::nullopt, order.status);
    }
    return orders_.update_status(order.id, order.status, input.status);
}

domain::orders::OrderDraft OrderService::build_order_draft(std::uint64_t user_id, const domain::users::Address& address,
                                                           const domain::cart::Cart& cart) {
    domain::orders::OrderDraft draft;
    draft.user_id = user_id;
    draft.cart_id = cart.id;
    draft.shipping_address.recipient_name = address.recipient_name;
    draft.shipping_address.phone = address.phone;
    draft.shipping_address.address_line_1 = address.address_line_1;
    draft.shipping_address.address_line_2 = address.address_line_2;
    draft.shipping_address.city = address.city;
    draft.shipping_address.state = address.state;
    draft.shipping_address.postal_code = address.postal_code;
    draft.shipping_address.country_code = address.country_code;

    std::uint64_t subtotal_cents = 0;
    draft.items.reserve(cart.items.size());
    for (const auto& item : cart.items) {
        const auto product = products_.find_by_id(item.product_id);
        if (!product.has_value() || !product->is_active) {
            throw core::AppError(core::ErrorCode::conflict, "Product is not available.");
        }
        if (item.quantity == 0U || item.quantity > domain::orders::maximum_order_item_quantity) {
            throw core::AppError(core::ErrorCode::validation_failed,
                                 std::vector<core::ErrorDetail>{{"quantity", "must be between 1 and 1000000"}});
        }
        const auto available = inventory_.available_quantity(item.product_id);
        if (available < item.quantity) {
            throw core::AppError(core::ErrorCode::conflict, "Insufficient stock.");
        }
        const auto price_cents = core::parse_money_cents(product->price);
        if (!price_cents.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error);
        }
        if (*price_cents > 0U &&
            static_cast<std::uint64_t>(item.quantity) > maximum_order_amount_cents / *price_cents) {
            throw core::AppError(core::ErrorCode::validation_failed,
                                 std::vector<core::ErrorDetail>{{"cart", "total exceeds the supported order amount"}});
        }
        const std::uint64_t line_cents = *price_cents * static_cast<std::uint64_t>(item.quantity);
        if (subtotal_cents > maximum_order_amount_cents - line_cents) {
            throw core::AppError(core::ErrorCode::validation_failed,
                                 std::vector<core::ErrorDetail>{{"cart", "total exceeds the supported order amount"}});
        }
        subtotal_cents += line_cents;

        domain::orders::OrderItemDraft draft_item;
        draft_item.product_id = item.product_id;
        draft_item.product_name = product->name;
        draft_item.product_slug = product->slug;
        draft_item.product_sku = product->sku;
        draft_item.unit_price = core::format_money_cents(*price_cents);
        draft_item.quantity = item.quantity;
        draft_item.line_total = core::format_money_cents(line_cents);
        draft.items.push_back(std::move(draft_item));
    }
    draft.subtotal = core::format_money_cents(subtotal_cents);
    draft.total_amount = draft.subtotal;
    return draft;
}

void OrderService::validate_query(const domain::orders::OrderListQuery& query, bool allow_user_filter) {
    std::vector<core::ErrorDetail> details;
    if (query.page < 1U || query.page > maximum_page) {
        details.push_back({"page", "must be between 1 and 1000000"});
    }
    if (query.per_page < 1U || query.per_page > maximum_per_page) {
        details.push_back({"per_page", "must be between 1 and 100"});
    }
    if (allow_user_filter && query.user_id.has_value() && *query.user_id == 0U) {
        details.push_back({"user_id", "must be a positive integer"});
    }
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
}

domain::orders::Order OrderService::require_order(std::uint64_t order_id) {
    const auto order = orders_.find_by_id(order_id);
    if (!order.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Order not found.");
    }
    return *order;
}

}
