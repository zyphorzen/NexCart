#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/application/inventory/inventory_service.h"
#include "nexcart/application/orders/order_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/cart/cart.h"
#include "nexcart/domain/cart/cart_repository.h"
#include "nexcart/domain/inventory/inventory_adjustment.h"
#include "nexcart/domain/inventory/inventory_item.h"
#include "nexcart/domain/inventory/inventory_query.h"
#include "nexcart/domain/inventory/inventory_repository.h"
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/orders/order_query.h"
#include "nexcart/domain/orders/order_repository.h"
#include "nexcart/domain/products/product.h"
#include "nexcart/domain/products/product_query.h"
#include "nexcart/domain/products/product_repository.h"
#include "nexcart/domain/users/address.h"
#include "nexcart/domain/users/address_repository.h"

namespace {

using nexcart::application::authorization::AuthorizationService;
using nexcart::application::inventory::InventoryService;
using nexcart::application::orders::CheckoutInput;
using nexcart::application::orders::OrderService;
using nexcart::application::orders::UpdateOrderStatusInput;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::cart::Cart;
using nexcart::domain::cart::CartItem;
using nexcart::domain::cart::CartItemMutationResult;
using nexcart::domain::cart::CartRepository;
using nexcart::domain::cart::maximum_cart_item_quantity;
using nexcart::domain::inventory::InventoryAdjustment;
using nexcart::domain::inventory::InventoryAdjustmentListQuery;
using nexcart::domain::inventory::InventoryAdjustmentListResult;
using nexcart::domain::inventory::InventoryItem;
using nexcart::domain::inventory::InventoryListQuery;
using nexcart::domain::inventory::InventoryListResult;
using nexcart::domain::inventory::InventoryRepository;
using nexcart::domain::inventory::quantity_available;
using nexcart::domain::orders::Order;
using nexcart::domain::orders::OrderDraft;
using nexcart::domain::orders::OrderItem;
using nexcart::domain::orders::OrderListQuery;
using nexcart::domain::orders::OrderListResult;
using nexcart::domain::orders::OrderRepository;
using nexcart::domain::orders::OrderStatus;
using nexcart::domain::products::Product;
using nexcart::domain::products::ProductListQuery;
using nexcart::domain::products::ProductListResult;
using nexcart::domain::products::ProductRepository;
using nexcart::domain::users::Address;
using nexcart::domain::users::AddressRepository;

class FakeProductRepository final : public ProductRepository {
public:
    std::optional<Product> find_by_id(std::uint64_t product_id) override {
        const auto iterator = std::find_if(products.begin(), products.end(),
                                           [product_id](const Product& product) { return product.id == product_id; });
        if (iterator == products.end()) {
            return std::nullopt;
        }
        return *iterator;
    }

    ProductListResult list(const ProductListQuery&) override {
        return {};
    }

    Product create(const Product& product) override {
        return product;
    }

    Product update(const Product& product, bool) override {
        return product;
    }

    bool remove(std::uint64_t) override {
        return false;
    }

    std::vector<Product> products;
};

class FakeInventoryRepository final : public InventoryRepository {
public:
    std::optional<InventoryItem> find_by_product_id(std::uint64_t product_id) override {
        const auto iterator = find_item(product_id);
        if (iterator == items.end()) {
            return std::nullopt;
        }
        return *iterator;
    }

    InventoryItem find_or_create_by_product_id(std::uint64_t product_id) override {
        auto& item = ensure_item_ref(product_id);
        return item;
    }

    InventoryListResult list(const InventoryListQuery&) override {
        return {};
    }

    InventoryItem update_low_stock_threshold(std::uint64_t product_id, std::uint32_t threshold) override {
        auto& item = ensure_item_ref(product_id);
        item.low_stock_threshold = threshold;
        return item;
    }

    InventoryAdjustment adjust(std::uint64_t, std::int64_t, const std::optional<std::string>&) override {
        return {};
    }

    InventoryAdjustmentListResult list_adjustments(std::uint64_t, const InventoryAdjustmentListQuery&) override {
        return {};
    }

    InventoryItem reserve(std::uint64_t product_id, std::uint32_t quantity) override {
        auto& item = ensure_item_ref(product_id);
        if (quantity_available(item) < quantity) {
            throw AppError(ErrorCode::conflict, "Insufficient stock.");
        }
        item.quantity_reserved += quantity;
        item.updated_at = "2026-01-02 00:00:00";
        return item;
    }

    InventoryItem release(std::uint64_t product_id, std::uint32_t quantity) override {
        auto& item = ensure_item_ref(product_id);
        if (item.quantity_reserved < quantity) {
            throw AppError(ErrorCode::conflict, "Insufficient reserved stock.");
        }
        item.quantity_reserved -= quantity;
        item.updated_at = "2026-01-02 00:00:00";
        return item;
    }

    InventoryItem commit_reserved(std::uint64_t product_id, std::uint32_t quantity) override {
        auto& item = ensure_item_ref(product_id);
        if (item.quantity_reserved < quantity) {
            throw AppError(ErrorCode::conflict, "Insufficient reserved stock.");
        }
        item.quantity_on_hand -= quantity;
        item.quantity_reserved -= quantity;
        item.updated_at = "2026-01-02 00:00:00";
        return item;
    }

    InventoryItem seed_item(std::uint64_t product_id, std::uint32_t on_hand) {
        auto& item = ensure_item_ref(product_id);
        item.quantity_on_hand = on_hand;
        item.quantity_reserved = 0;
        return item;
    }

    std::vector<InventoryItem> items;

private:
    std::vector<InventoryItem>::iterator find_item(std::uint64_t product_id) {
        return std::find_if(items.begin(), items.end(),
                            [product_id](const InventoryItem& item) { return item.product_id == product_id; });
    }

    InventoryItem& ensure_item_ref(std::uint64_t product_id) {
        const auto iterator = find_item(product_id);
        if (iterator != items.end()) {
            return *iterator;
        }
        InventoryItem item;
        item.id = product_id;
        item.product_id = product_id;
        item.created_at = "2026-01-01 00:00:00";
        item.updated_at = "2026-01-01 00:00:00";
        items.push_back(item);
        return items.back();
    }
};

class FakeCartRepository final : public CartRepository {
public:
    Cart get_or_create_by_user_id(std::uint64_t user_id) override {
        auto iterator = find_cart_for_user(user_id);
        if (iterator == carts.end()) {
            Cart cart;
            cart.id = next_cart_id++;
            cart.user_id = user_id;
            cart.created_at = "2026-01-01 00:00:00";
            cart.updated_at = "2026-01-01 00:00:00";
            carts.push_back(std::move(cart));
            iterator = std::prev(carts.end());
        }
        Cart result = *iterator;
        for (const auto& item : items) {
            if (item.cart_id == result.id) {
                result.items.push_back(item);
            }
        }
        return result;
    }

    std::optional<CartItem> find_item_for_user(std::uint64_t user_id, std::uint64_t item_id) override {
        const auto cart = find_cart_for_user(user_id);
        if (cart == carts.end()) {
            return std::nullopt;
        }
        const auto iterator = std::find_if(items.begin(), items.end(), [&](const CartItem& item) {
            return item.id == item_id && item.cart_id == cart->id;
        });
        if (iterator == items.end()) {
            return std::nullopt;
        }
        return *iterator;
    }

    CartItemMutationResult add_item(std::uint64_t cart_id, std::uint64_t product_id, std::uint32_t quantity,
                                    std::uint32_t available_quantity) override {
        const auto iterator = std::find_if(items.begin(), items.end(), [&](const CartItem& item) {
            return item.cart_id == cart_id && item.product_id == product_id;
        });
        if (iterator != items.end()) {
            const auto combined = static_cast<std::uint64_t>(iterator->quantity) + quantity;
            if (combined > maximum_cart_item_quantity) {
                throw AppError(ErrorCode::validation_failed,
                               std::vector<nexcart::core::ErrorDetail>{{"quantity", "must not exceed 1000000"}});
            }
            if (combined > static_cast<std::uint64_t>(available_quantity)) {
                throw AppError(ErrorCode::conflict, "Insufficient stock.");
            }
            iterator->quantity = static_cast<std::uint32_t>(combined);
            return CartItemMutationResult{*iterator, false};
        }
        if (quantity > available_quantity) {
            throw AppError(ErrorCode::conflict, "Insufficient stock.");
        }
        CartItem item;
        item.id = next_item_id++;
        item.cart_id = cart_id;
        item.product_id = product_id;
        item.quantity = quantity;
        item.created_at = "2026-01-01 00:00:00";
        item.updated_at = "2026-01-01 00:00:00";
        items.push_back(item);
        return CartItemMutationResult{item, true};
    }

    bool update_item_quantity(std::uint64_t user_id, std::uint64_t item_id, std::uint32_t quantity) override {
        const auto cart = find_cart_for_user(user_id);
        if (cart == carts.end()) {
            return false;
        }
        const auto iterator = std::find_if(items.begin(), items.end(), [&](const CartItem& item) {
            return item.id == item_id && item.cart_id == cart->id;
        });
        if (iterator == items.end()) {
            return false;
        }
        iterator->quantity = quantity;
        return true;
    }

    bool remove_item(std::uint64_t user_id, std::uint64_t item_id) override {
        const auto cart = find_cart_for_user(user_id);
        if (cart == carts.end()) {
            return false;
        }
        const auto iterator = std::find_if(items.begin(), items.end(), [&](const CartItem& item) {
            return item.id == item_id && item.cart_id == cart->id;
        });
        if (iterator == items.end()) {
            return false;
        }
        items.erase(iterator);
        return true;
    }

    void add_item_direct(std::uint64_t user_id, std::uint64_t product_id, std::uint32_t quantity) {
        const auto cart = get_or_create_by_user_id(user_id);
        CartItem item;
        item.id = next_item_id++;
        item.cart_id = cart.id;
        item.product_id = product_id;
        item.quantity = quantity;
        item.created_at = "2026-01-01 00:00:00";
        item.updated_at = "2026-01-01 00:00:00";
        items.push_back(item);
    }

    void clear_items(std::uint64_t cart_id) {
        items.erase(std::remove_if(items.begin(), items.end(),
                                   [cart_id](const CartItem& item) { return item.cart_id == cart_id; }),
                    items.end());
    }

    std::vector<Cart> carts;
    std::vector<CartItem> items;
    std::uint64_t next_cart_id{1};
    std::uint64_t next_item_id{1};

private:
    std::vector<Cart>::iterator find_cart_for_user(std::uint64_t user_id) {
        return std::find_if(carts.begin(), carts.end(),
                            [user_id](const Cart& cart) { return cart.user_id == user_id; });
    }
};

class FakeAddressRepository final : public AddressRepository {
public:
    std::vector<Address> list_by_user(std::uint64_t user_id) override {
        std::vector<Address> result;
        for (const auto& address : addresses) {
            if (address.user_id == user_id) {
                result.push_back(address);
            }
        }
        return result;
    }

    std::optional<Address> find_by_id_for_user(std::uint64_t address_id, std::uint64_t user_id) override {
        const auto iterator = std::find_if(addresses.begin(), addresses.end(), [&](const Address& address) {
            return address.id == address_id && address.user_id == user_id;
        });
        if (iterator == addresses.end()) {
            return std::nullopt;
        }
        return *iterator;
    }

    Address create(const Address& address) override {
        Address created = address;
        created.id = next_id++;
        addresses.push_back(created);
        return created;
    }

    Address update(const Address& address) override {
        return address;
    }

    bool remove(std::uint64_t, std::uint64_t) override {
        return false;
    }

    std::vector<Address> addresses;
    std::uint64_t next_id{100};
};

class FakeOrderRepository final : public OrderRepository {
public:
    Order create_from_cart(const OrderDraft& draft) override {
        last_draft = draft;
        if (inventory != nullptr) {
            for (const auto& item : draft.items) {
                [[maybe_unused]] const auto reserved = inventory->reserve(item.product_id, item.quantity);
            }
        }
        if (carts != nullptr) {
            carts->clear_items(draft.cart_id);
        }
        Order order;
        order.id = next_order_id++;
        order.user_id = draft.user_id;
        order.status = OrderStatus::pending;
        order.subtotal = draft.subtotal;
        order.total_amount = draft.total_amount;
        order.shipping_address = draft.shipping_address;
        order.created_at = "2026-01-01 00:00:00";
        order.updated_at = "2026-01-01 00:00:00";
        for (const auto& item : draft.items) {
            OrderItem order_item;
            order_item.id = next_item_id++;
            order_item.order_id = order.id;
            order_item.product_id = item.product_id;
            order_item.product_name = item.product_name;
            order_item.product_slug = item.product_slug;
            order_item.product_sku = item.product_sku;
            order_item.unit_price = item.unit_price;
            order_item.quantity = item.quantity;
            order_item.line_total = item.line_total;
            order_item.created_at = "2026-01-01 00:00:00";
            order_item.updated_at = "2026-01-01 00:00:00";
            order.items.push_back(order_item);
        }
        orders.push_back(order);
        return order;
    }

    std::optional<Order> find_by_id(std::uint64_t order_id) override {
        const auto iterator = find_order(order_id);
        if (iterator == orders.end()) {
            return std::nullopt;
        }
        return *iterator;
    }

    std::optional<Order> find_by_id_for_user(std::uint64_t order_id, std::uint64_t user_id) override {
        const auto iterator = find_order(order_id);
        if (iterator == orders.end() || iterator->user_id != user_id) {
            return std::nullopt;
        }
        return *iterator;
    }

    OrderListResult list(const OrderListQuery& query) override {
        last_list_query = query;
        std::vector<Order> filtered;
        for (const auto& order : orders) {
            if (query.status.has_value() && order.status != *query.status) {
                continue;
            }
            if (query.user_id.has_value() && order.user_id != *query.user_id) {
                continue;
            }
            filtered.push_back(order);
        }
        OrderListResult result;
        result.total_items = static_cast<std::uint64_t>(filtered.size());
        const std::size_t start = (query.page - 1U) * query.per_page;
        if (start < filtered.size()) {
            const std::size_t end = std::min(filtered.size(), start + query.per_page);
            result.orders.assign(filtered.begin() + static_cast<std::ptrdiff_t>(start),
                                 filtered.begin() + static_cast<std::ptrdiff_t>(end));
        }
        return result;
    }

    Order update_status(std::uint64_t order_id, OrderStatus expected_status, OrderStatus new_status) override {
        const auto iterator = find_order(order_id);
        if (iterator == orders.end()) {
            throw AppError(ErrorCode::not_found, "Order not found.");
        }
        if (iterator->status != expected_status) {
            throw AppError(ErrorCode::conflict, "Order status has changed.");
        }
        iterator->status = new_status;
        iterator->updated_at = "2026-01-02 00:00:00";
        return *iterator;
    }

    Order cancel(std::uint64_t order_id, std::optional<std::uint64_t> user_id, OrderStatus expected_status) override {
        const auto iterator = find_order(order_id);
        if (iterator == orders.end() || (user_id.has_value() && iterator->user_id != *user_id)) {
            throw AppError(ErrorCode::not_found, "Order not found.");
        }
        if (iterator->status != expected_status) {
            throw AppError(ErrorCode::conflict, "Order status has changed.");
        }
        if (inventory != nullptr) {
            for (const auto& item : iterator->items) {
                [[maybe_unused]] const auto released = inventory->release(item.product_id, item.quantity);
            }
        }
        iterator->status = OrderStatus::cancelled;
        iterator->cancelled_at = "2026-01-02 00:00:00";
        iterator->updated_at = "2026-01-02 00:00:00";
        return *iterator;
    }

    FakeCartRepository* carts{nullptr};
    FakeInventoryRepository* inventory{nullptr};
    std::vector<Order> orders;
    std::optional<OrderDraft> last_draft;
    std::optional<OrderListQuery> last_list_query;
    std::uint64_t next_order_id{1};
    std::uint64_t next_item_id{1};

private:
    std::vector<Order>::iterator find_order(std::uint64_t order_id) {
        return std::find_if(orders.begin(), orders.end(),
                            [order_id](const Order& order) { return order.id == order_id; });
    }
};

Product make_product(std::uint64_t id, std::string price, bool is_active = true) {
    Product product;
    product.id = id;
    product.category_id = 1;
    product.name = "Product " + std::to_string(id);
    product.slug = "product-" + std::to_string(id);
    product.sku = "SKU-" + std::to_string(id);
    product.price = std::move(price);
    product.is_active = is_active;
    product.created_at = "2026-01-01 00:00:00";
    product.updated_at = "2026-01-01 00:00:00";
    return product;
}

Address make_address(std::uint64_t id, std::uint64_t user_id) {
    Address address;
    address.id = id;
    address.user_id = user_id;
    address.label = "Home";
    address.recipient_name = "Customer " + std::to_string(user_id);
    address.phone = "+1-555-0100";
    address.address_line_1 = "123 Main St";
    address.address_line_2 = "Apt 4";
    address.city = "Springfield";
    address.state = "IL";
    address.postal_code = "62701";
    address.country_code = "US";
    address.is_default = true;
    address.created_at = "2026-01-01 00:00:00";
    address.updated_at = "2026-01-01 00:00:00";
    return address;
}

struct OrderServiceFixture {
    OrderServiceFixture()
        : inventory_service{inventory, products, authorization},
          service{orders, carts, addresses, products, inventory_service, authorization} {
        products.products.push_back(make_product(1, "19.99"));
        products.products.push_back(make_product(2, "0.01"));
        products.products.push_back(make_product(3, "5.00", false));
        inventory.seed_item(1, 10);
        inventory.seed_item(2, 3);
        inventory.seed_item(3, 5);
        addresses.addresses.push_back(make_address(1, 7));
        addresses.addresses.push_back(make_address(2, 8));
        addresses.addresses.push_back(make_address(3, 9));
        orders.carts = &carts;
        orders.inventory = &inventory;
    }

    FakeProductRepository products;
    FakeInventoryRepository inventory;
    FakeCartRepository carts;
    FakeAddressRepository addresses;
    FakeOrderRepository orders;
    AuthorizationService authorization;
    InventoryService inventory_service;
    OrderService service;
};

}

TEST(OrderServiceTest, CreateOrderRequiresPermissionValidatesCartAndSnapshotsPricing) {
    OrderServiceFixture fixture;

    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_order("admin", 7, CheckoutInput{1});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_order("customer", 7, CheckoutInput{0});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "address_id");
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_order("customer", 7, CheckoutInput{404});
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_order("customer", 7, CheckoutInput{2});
        FAIL() << "expected not found for another user's address";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_order("customer", 9, CheckoutInput{3});
        FAIL() << "expected validation failure for empty cart";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "cart");
    }

    OrderServiceFixture inactive_fixture;
    inactive_fixture.carts.add_item_direct(7, 3, 1);
    try {
        [[maybe_unused]] const auto ignored = inactive_fixture.service.create_order("customer", 7, CheckoutInput{1});
        FAIL() << "expected conflict for inactive product";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    OrderServiceFixture stock_fixture;
    stock_fixture.carts.add_item_direct(7, 1, 11);
    try {
        [[maybe_unused]] const auto ignored = stock_fixture.service.create_order("customer", 7, CheckoutInput{1});
        FAIL() << "expected conflict for insufficient stock";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    fixture.carts.add_item_direct(7, 1, 2);
    fixture.carts.add_item_direct(7, 2, 2);
    const auto initial_cart = fixture.carts.get_or_create_by_user_id(7);
    const auto order = fixture.service.create_order("customer", 7, CheckoutInput{1});
    EXPECT_EQ(order.id, 1U);
    EXPECT_EQ(order.user_id, 7U);
    EXPECT_EQ(order.status, OrderStatus::pending);
    EXPECT_EQ(order.subtotal, "40.00");
    EXPECT_EQ(order.total_amount, "40.00");
    EXPECT_FALSE(order.cancelled_at.has_value());
    EXPECT_EQ(order.shipping_address.recipient_name, "Customer 7");
    EXPECT_EQ(order.shipping_address.address_line_1, "123 Main St");
    ASSERT_TRUE(order.shipping_address.address_line_2.has_value());
    EXPECT_EQ(*order.shipping_address.address_line_2, "Apt 4");
    EXPECT_EQ(order.shipping_address.country_code, "US");
    ASSERT_EQ(order.items.size(), 2U);
    EXPECT_EQ(order.items[0].product_id, 1U);
    EXPECT_EQ(order.items[0].product_name, "Product 1");
    EXPECT_EQ(order.items[0].product_slug, "product-1");
    EXPECT_EQ(order.items[0].product_sku, "SKU-1");
    EXPECT_EQ(order.items[0].unit_price, "19.99");
    EXPECT_EQ(order.items[0].quantity, 2U);
    EXPECT_EQ(order.items[0].line_total, "39.98");
    EXPECT_EQ(order.items[1].product_id, 2U);
    EXPECT_EQ(order.items[1].unit_price, "0.01");
    EXPECT_EQ(order.items[1].line_total, "0.02");

    ASSERT_TRUE(fixture.orders.last_draft.has_value());
    EXPECT_EQ(fixture.orders.last_draft->cart_id, initial_cart.id);
    EXPECT_EQ(fixture.orders.last_draft->subtotal, "40.00");

    const auto cart = fixture.carts.get_or_create_by_user_id(7);
    EXPECT_TRUE(cart.items.empty());
    const auto reserved_one = fixture.inventory.find_by_product_id(1);
    ASSERT_TRUE(reserved_one.has_value());
    EXPECT_EQ(reserved_one->quantity_reserved, 2U);
    EXPECT_EQ(quantity_available(*reserved_one), 8U);
    const auto reserved_two = fixture.inventory.find_by_product_id(2);
    ASSERT_TRUE(reserved_two.has_value());
    EXPECT_EQ(reserved_two->quantity_reserved, 2U);
    EXPECT_EQ(quantity_available(*reserved_two), 1U);

    fixture.products.products[0].name = "Renamed Product";
    fixture.products.products[0].price = "99.99";
    const auto snapshot = fixture.service.get_order("customer", 7, order.id);
    EXPECT_EQ(snapshot.items[0].product_name, "Product 1");
    EXPECT_EQ(snapshot.items[0].unit_price, "19.99");
}

TEST(OrderServiceTest, ListAndGetOrdersRequirePermissionsOwnershipAndValidation) {
    OrderServiceFixture fixture;
    fixture.carts.add_item_direct(7, 1, 1);
    const auto order_seven = fixture.service.create_order("customer", 7, CheckoutInput{1});
    fixture.carts.add_item_direct(8, 2, 1);
    const auto order_eight = fixture.service.create_order("customer", 8, CheckoutInput{2});

    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_orders("admin", 7, OrderListQuery{});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }
    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_all_orders("customer", OrderListQuery{});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    OrderListQuery invalid;
    invalid.page = 0;
    invalid.per_page = 101;
    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_orders("customer", 7, invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 2U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
    }

    OrderListQuery own_query;
    own_query.user_id = 8;
    const auto own_result = fixture.service.list_orders("customer", 7, own_query);
    ASSERT_EQ(own_result.orders.size(), 1U);
    EXPECT_EQ(own_result.orders[0].id, order_seven.id);
    ASSERT_TRUE(fixture.orders.last_list_query.has_value());
    ASSERT_TRUE(fixture.orders.last_list_query->user_id.has_value());
    EXPECT_EQ(*fixture.orders.last_list_query->user_id, 7U);

    const auto own_order = fixture.service.get_order("customer", 7, order_seven.id);
    EXPECT_EQ(own_order.id, order_seven.id);
    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_order("customer", 7, order_eight.id);
        FAIL() << "expected not found for another user's order";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_order("customer", 7, 0);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "id");
    }

    OrderListQuery invalid_filter;
    invalid_filter.user_id = 0;
    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_all_orders("admin", invalid_filter);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "user_id");
    }

    OrderListQuery filtered;
    filtered.user_id = 8;
    filtered.status = OrderStatus::pending;
    const auto admin_result = fixture.service.list_all_orders("admin", filtered);
    ASSERT_EQ(admin_result.orders.size(), 1U);
    EXPECT_EQ(admin_result.orders[0].id, order_eight.id);

    const auto any_order = fixture.service.get_any_order("admin", order_eight.id);
    EXPECT_EQ(any_order.user_id, 8U);
    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_any_order("admin", 404);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_any_order("admin", 0);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "id");
    }
}

TEST(OrderServiceTest, CancelAndStatusTransitionsEnforceRulesAndReleaseReservedStock) {
    OrderServiceFixture fixture;
    fixture.carts.add_item_direct(7, 1, 2);
    const auto first = fixture.service.create_order("customer", 7, CheckoutInput{1});
    auto inventory_one = fixture.inventory.find_by_product_id(1);
    ASSERT_TRUE(inventory_one.has_value());
    EXPECT_EQ(inventory_one->quantity_reserved, 2U);

    try {
        [[maybe_unused]] const auto ignored = fixture.service.cancel_order("admin", 7, first.id);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }
    try {
        [[maybe_unused]] const auto ignored = fixture.service.cancel_order("customer", 8, first.id);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    const auto cancelled = fixture.service.cancel_order("customer", 7, first.id);
    EXPECT_EQ(cancelled.status, OrderStatus::cancelled);
    ASSERT_TRUE(cancelled.cancelled_at.has_value());
    inventory_one = fixture.inventory.find_by_product_id(1);
    ASSERT_TRUE(inventory_one.has_value());
    EXPECT_EQ(inventory_one->quantity_reserved, 0U);
    EXPECT_EQ(quantity_available(*inventory_one), 10U);
    try {
        [[maybe_unused]] const auto ignored = fixture.service.cancel_order("customer", 7, first.id);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }
    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.update_order_status("admin", first.id, UpdateOrderStatusInput{OrderStatus::confirmed});
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    fixture.carts.add_item_direct(7, 2, 1);
    const auto second = fixture.service.create_order("customer", 7, CheckoutInput{1});
    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.update_order_status("admin", 0, UpdateOrderStatusInput{OrderStatus::confirmed});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "id");
    }
    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.update_order_status("admin", 404, UpdateOrderStatusInput{OrderStatus::confirmed});
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.update_order_status("admin", second.id, UpdateOrderStatusInput{OrderStatus::shipped});
        FAIL() << "expected conflict for invalid transition";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }
    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.update_order_status("admin", second.id, UpdateOrderStatusInput{OrderStatus::pending});
        FAIL() << "expected conflict for same status";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    const auto confirmed =
        fixture.service.update_order_status("admin", second.id, UpdateOrderStatusInput{OrderStatus::confirmed});
    EXPECT_EQ(confirmed.status, OrderStatus::confirmed);
    try {
        [[maybe_unused]] const auto ignored = fixture.service.cancel_order("customer", 7, second.id);
        FAIL() << "expected conflict for non-pending customer cancellation";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }
    const auto processing =
        fixture.service.update_order_status("admin", second.id, UpdateOrderStatusInput{OrderStatus::processing});
    EXPECT_EQ(processing.status, OrderStatus::processing);
    const auto shipped =
        fixture.service.update_order_status("admin", second.id, UpdateOrderStatusInput{OrderStatus::shipped});
    EXPECT_EQ(shipped.status, OrderStatus::shipped);
    const auto delivered =
        fixture.service.update_order_status("admin", second.id, UpdateOrderStatusInput{OrderStatus::delivered});
    EXPECT_EQ(delivered.status, OrderStatus::delivered);
    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.update_order_status("admin", second.id, UpdateOrderStatusInput{OrderStatus::cancelled});
        FAIL() << "expected conflict for cancelling a delivered order";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    fixture.carts.add_item_direct(7, 1, 1);
    const auto third = fixture.service.create_order("customer", 7, CheckoutInput{1});
    inventory_one = fixture.inventory.find_by_product_id(1);
    ASSERT_TRUE(inventory_one.has_value());
    EXPECT_EQ(inventory_one->quantity_reserved, 1U);
    const auto admin_cancelled =
        fixture.service.update_order_status("admin", third.id, UpdateOrderStatusInput{OrderStatus::cancelled});
    EXPECT_EQ(admin_cancelled.status, OrderStatus::cancelled);
    ASSERT_TRUE(admin_cancelled.cancelled_at.has_value());
    inventory_one = fixture.inventory.find_by_product_id(1);
    ASSERT_TRUE(inventory_one.has_value());
    EXPECT_EQ(inventory_one->quantity_reserved, 0U);

    fixture.carts.add_item_direct(7, 2, 1);
    const auto fourth = fixture.service.create_order("customer", 7, CheckoutInput{1});
    [[maybe_unused]] const auto fourth_confirmed =
        fixture.service.update_order_status("admin", fourth.id, UpdateOrderStatusInput{OrderStatus::confirmed});
    [[maybe_unused]] const auto fourth_processing =
        fixture.service.update_order_status("admin", fourth.id, UpdateOrderStatusInput{OrderStatus::processing});
    auto inventory_two = fixture.inventory.find_by_product_id(2);
    ASSERT_TRUE(inventory_two.has_value());
    EXPECT_EQ(inventory_two->quantity_reserved, 2U);
    const auto fourth_cancelled =
        fixture.service.update_order_status("admin", fourth.id, UpdateOrderStatusInput{OrderStatus::cancelled});
    EXPECT_EQ(fourth_cancelled.status, OrderStatus::cancelled);
    inventory_two = fixture.inventory.find_by_product_id(2);
    ASSERT_TRUE(inventory_two.has_value());
    EXPECT_EQ(inventory_two->quantity_reserved, 1U);
}
