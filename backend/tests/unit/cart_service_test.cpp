#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/application/cart/cart_service.h"
#include "nexcart/application/inventory/inventory_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/cart/cart.h"
#include "nexcart/domain/cart/cart_repository.h"
#include "nexcart/domain/inventory/inventory_adjustment.h"
#include "nexcart/domain/inventory/inventory_item.h"
#include "nexcart/domain/inventory/inventory_query.h"
#include "nexcart/domain/inventory/inventory_repository.h"
#include "nexcart/domain/products/product.h"
#include "nexcart/domain/products/product_query.h"
#include "nexcart/domain/products/product_repository.h"

namespace {

using nexcart::application::authorization::AuthorizationService;
using nexcart::application::cart::AddCartItemInput;
using nexcart::application::cart::CartService;
using nexcart::application::cart::UpdateCartItemInput;
using nexcart::application::inventory::InventoryService;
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
using nexcart::domain::products::Product;
using nexcart::domain::products::ProductListQuery;
using nexcart::domain::products::ProductListResult;
using nexcart::domain::products::ProductRepository;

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
        const auto iterator = std::find_if(items.begin(), items.end(), [product_id](const InventoryItem& item) {
            return item.product_id == product_id;
        });
        if (iterator == items.end()) {
            return std::nullopt;
        }
        return *iterator;
    }

    InventoryItem find_or_create_by_product_id(std::uint64_t product_id) override {
        return ensure_item(product_id);
    }

    InventoryListResult list(const InventoryListQuery&) override {
        return {};
    }

    InventoryItem update_low_stock_threshold(std::uint64_t product_id, std::uint32_t threshold) override {
        auto item = ensure_item(product_id);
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
        auto item = ensure_item(product_id);
        item.quantity_reserved += quantity;
        return item;
    }

    InventoryItem release(std::uint64_t product_id, std::uint32_t quantity) override {
        auto item = ensure_item(product_id);
        item.quantity_reserved -= quantity;
        return item;
    }

    InventoryItem commit_reserved(std::uint64_t product_id, std::uint32_t quantity) override {
        auto item = ensure_item(product_id);
        item.quantity_on_hand -= quantity;
        item.quantity_reserved -= quantity;
        return item;
    }

    InventoryItem seed_item(std::uint64_t product_id, std::uint32_t on_hand) {
        InventoryItem item;
        item.id = product_id;
        item.product_id = product_id;
        item.quantity_on_hand = on_hand;
        item.created_at = "2026-01-01 00:00:00";
        item.updated_at = "2026-01-01 00:00:00";
        items.push_back(item);
        return item;
    }

    std::vector<InventoryItem> items;

private:
    InventoryItem ensure_item(std::uint64_t product_id) {
        const auto existing = find_by_product_id(product_id);
        if (existing.has_value()) {
            return *existing;
        }
        return seed_item(product_id, 0);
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
        return with_items(*iterator);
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
            iterator->updated_at = "2026-01-02 00:00:00";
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
        iterator->updated_at = "2026-01-02 00:00:00";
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

    std::vector<Cart> carts;
    std::vector<CartItem> items;
    std::uint64_t next_cart_id{1};
    std::uint64_t next_item_id{1};

private:
    std::vector<Cart>::iterator find_cart_for_user(std::uint64_t user_id) {
        return std::find_if(carts.begin(), carts.end(),
                            [user_id](const Cart& cart) { return cart.user_id == user_id; });
    }

    Cart with_items(const Cart& cart) const {
        Cart result = cart;
        for (const auto& item : items) {
            if (item.cart_id == cart.id) {
                result.items.push_back(item);
            }
        }
        return result;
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

struct CartServiceFixture {
    CartServiceFixture() {
        products.products.push_back(make_product(1, "19.99"));
        products.products.push_back(make_product(2, "0.01"));
        products.products.push_back(make_product(3, "5.00", false));
        inventory.seed_item(1, 10);
        inventory.seed_item(2, 3);
        inventory.seed_item(3, 5);
    }

    FakeProductRepository products;
    FakeInventoryRepository inventory;
    FakeCartRepository carts;
    AuthorizationService authorization;
    InventoryService inventory_service{inventory, products, authorization};
    CartService service{carts, products, inventory_service, authorization};
};

}

TEST(CartServiceTest, GetCartRequiresCustomerPermissionAndCreatesEmptyCart) {
    CartServiceFixture fixture;

    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_cart("admin", 1);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    const auto cart = fixture.service.get_cart("customer", 7);
    EXPECT_EQ(cart.id, 1U);
    EXPECT_EQ(cart.user_id, 7U);
    EXPECT_TRUE(cart.items.empty());
    EXPECT_EQ(cart.total_quantity, 0U);
    EXPECT_EQ(cart.subtotal, "0.00");
    EXPECT_EQ(cart.created_at, "2026-01-01 00:00:00");
    ASSERT_EQ(fixture.carts.carts.size(), 1U);

    const auto repeated = fixture.service.get_cart("customer", 7);
    EXPECT_EQ(repeated.id, cart.id);
    EXPECT_EQ(fixture.carts.carts.size(), 1U);
}

TEST(CartServiceTest, AddItemValidatesInputProductAndStock) {
    CartServiceFixture fixture;

    try {
        [[maybe_unused]] const auto ignored = fixture.service.add_item("admin", 7, AddCartItemInput{1, 1});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.add_item("customer", 7, AddCartItemInput{0, 0});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 2U);
        EXPECT_EQ(error.details()[0].field, "product_id");
        EXPECT_EQ(error.details()[1].field, "quantity");
    }

    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.add_item("customer", 7, AddCartItemInput{1, maximum_cart_item_quantity + 1U});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "quantity");
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.add_item("customer", 7, AddCartItemInput{404, 1});
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.add_item("customer", 7, AddCartItemInput{3, 1});
        FAIL() << "expected not found for inactive product";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.add_item("customer", 7, AddCartItemInput{1, 11});
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    const auto first = fixture.service.add_item("customer", 7, AddCartItemInput{1, 2});
    EXPECT_TRUE(first.item_created);
    ASSERT_EQ(first.cart.items.size(), 1U);
    EXPECT_EQ(first.cart.total_quantity, 2U);
    EXPECT_EQ(first.cart.subtotal, "39.98");
    const auto& first_item = first.cart.items[0];
    EXPECT_EQ(first_item.product_id, 1U);
    EXPECT_EQ(first_item.name, "Product 1");
    EXPECT_EQ(first_item.slug, "product-1");
    EXPECT_EQ(first_item.sku, "SKU-1");
    EXPECT_EQ(first_item.price, "19.99");
    EXPECT_EQ(first_item.quantity, 2U);
    EXPECT_EQ(first_item.line_total, "39.98");
    EXPECT_EQ(first_item.available_quantity, 10U);
    EXPECT_TRUE(first_item.is_available);

    const auto second = fixture.service.add_item("customer", 7, AddCartItemInput{1, 1});
    EXPECT_FALSE(second.item_created);
    ASSERT_EQ(second.cart.items.size(), 1U);
    EXPECT_EQ(second.cart.items[0].quantity, 3U);
    EXPECT_EQ(second.cart.subtotal, "59.97");

    const auto combined = fixture.service.add_item("customer", 7, AddCartItemInput{2, 2});
    EXPECT_TRUE(combined.item_created);
    ASSERT_EQ(combined.cart.items.size(), 2U);
    EXPECT_EQ(combined.cart.total_quantity, 5U);
    EXPECT_EQ(combined.cart.subtotal, "59.99");

    try {
        [[maybe_unused]] const auto ignored = fixture.service.add_item("customer", 7, AddCartItemInput{1, 8});
        FAIL() << "expected conflict for combined quantity";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    const auto cart = fixture.service.get_cart("customer", 7);
    ASSERT_EQ(cart.items.size(), 2U);
    EXPECT_EQ(cart.items[0].quantity, 3U);
    EXPECT_EQ(cart.subtotal, "59.99");
}

TEST(CartServiceTest, UpdateItemValidatesQuantityOwnershipAndAvailability) {
    CartServiceFixture fixture;
    const auto added = fixture.service.add_item("customer", 7, AddCartItemInput{1, 2});
    const auto item_id = added.cart.items[0].id;
    const auto other = fixture.service.add_item("customer", 8, AddCartItemInput{2, 1});
    const auto other_item_id = other.cart.items[0].id;

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_item("admin", 7, item_id, UpdateCartItemInput{3});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.update_item("customer", 7, item_id, UpdateCartItemInput{0});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "quantity");
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_item("customer", 7, 999, UpdateCartItemInput{1});
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.update_item("customer", 7, other_item_id, UpdateCartItemInput{1});
        FAIL() << "expected not found for another user's item";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.update_item("customer", 7, item_id, UpdateCartItemInput{11});
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    const auto updated = fixture.service.update_item("customer", 7, item_id, UpdateCartItemInput{4});
    ASSERT_EQ(updated.items.size(), 1U);
    EXPECT_EQ(updated.items[0].quantity, 4U);
    EXPECT_EQ(updated.items[0].line_total, "79.96");
    EXPECT_EQ(updated.total_quantity, 4U);
    EXPECT_EQ(updated.subtotal, "79.96");

    fixture.products.products[0].is_active = false;
    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.update_item("customer", 7, item_id, UpdateCartItemInput{3});
        FAIL() << "expected not found for inactive product";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(CartServiceTest, RemoveItemDeletesOwnedItemOnly) {
    CartServiceFixture fixture;
    const auto added = fixture.service.add_item("customer", 7, AddCartItemInput{1, 2});
    const auto item_id = added.cart.items[0].id;
    const auto other = fixture.service.add_item("customer", 8, AddCartItemInput{2, 1});
    const auto other_item_id = other.cart.items[0].id;

    try {
        fixture.service.remove_item("admin", 7, item_id);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        fixture.service.remove_item("customer", 7, other_item_id);
        FAIL() << "expected not found for another user's item";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    fixture.service.remove_item("customer", 7, item_id);
    const auto cart = fixture.service.get_cart("customer", 7);
    EXPECT_TRUE(cart.items.empty());
    EXPECT_EQ(cart.total_quantity, 0U);
    EXPECT_EQ(cart.subtotal, "0.00");

    try {
        fixture.service.remove_item("customer", 7, item_id);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    const auto other_cart = fixture.service.get_cart("customer", 8);
    ASSERT_EQ(other_cart.items.size(), 1U);
    EXPECT_EQ(other_cart.items[0].id, other_item_id);
}

TEST(CartServiceTest, CartViewFlagsUnavailableItemsAndSkipsMissingProducts) {
    CartServiceFixture fixture;
    [[maybe_unused]] const auto added = fixture.service.add_item("customer", 7, AddCartItemInput{1, 2});
    fixture.inventory.items[0].quantity_on_hand = 1;

    const auto reduced = fixture.service.get_cart("customer", 7);
    ASSERT_EQ(reduced.items.size(), 1U);
    EXPECT_EQ(reduced.items[0].available_quantity, 1U);
    EXPECT_FALSE(reduced.items[0].is_available);
    EXPECT_EQ(reduced.items[0].quantity, 2U);
    EXPECT_EQ(reduced.subtotal, "39.98");

    fixture.products.products.erase(fixture.products.products.begin());
    const auto missing = fixture.service.get_cart("customer", 7);
    EXPECT_TRUE(missing.items.empty());
    EXPECT_EQ(missing.total_quantity, 0U);
    EXPECT_EQ(missing.subtotal, "0.00");
}
