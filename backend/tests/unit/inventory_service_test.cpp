#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/application/inventory/inventory_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/inventory/inventory_adjustment.h"
#include "nexcart/domain/inventory/inventory_item.h"
#include "nexcart/domain/inventory/inventory_query.h"
#include "nexcart/domain/inventory/inventory_repository.h"
#include "nexcart/domain/products/product.h"
#include "nexcart/domain/products/product_query.h"
#include "nexcart/domain/products/product_repository.h"

namespace {

using nexcart::application::authorization::AuthorizationService;
using nexcart::application::inventory::AdjustInventoryInput;
using nexcart::application::inventory::InventoryService;
using nexcart::application::inventory::UpdateInventoryInput;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::inventory::InventoryAdjustment;
using nexcart::domain::inventory::InventoryAdjustmentListQuery;
using nexcart::domain::inventory::InventoryAdjustmentListResult;
using nexcart::domain::inventory::InventoryItem;
using nexcart::domain::inventory::InventoryListQuery;
using nexcart::domain::inventory::InventoryListResult;
using nexcart::domain::inventory::InventoryRepository;
using nexcart::domain::inventory::quantity_available;
using nexcart::domain::products::Product;
using nexcart::domain::products::ProductListQuery;
using nexcart::domain::products::ProductListResult;
using nexcart::domain::products::ProductRepository;

constexpr std::uint32_t maximum_quantity = 1000000000U;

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
        std::scoped_lock lock{mutex_};
        const auto iterator = find_item(product_id);
        if (iterator == items.end()) {
            return std::nullopt;
        }
        return *iterator;
    }

    InventoryItem find_or_create_by_product_id(std::uint64_t product_id) override {
        std::scoped_lock lock{mutex_};
        return ensure_item(product_id);
    }

    InventoryListResult list(const InventoryListQuery& query) override {
        std::scoped_lock lock{mutex_};
        last_list_query = query;
        return list_result;
    }

    InventoryItem update_low_stock_threshold(std::uint64_t product_id, std::uint32_t threshold) override {
        std::scoped_lock lock{mutex_};
        auto& item = ensure_item(product_id);
        item.low_stock_threshold = threshold;
        item.updated_at = "2026-01-02 00:00:00";
        return item;
    }

    InventoryAdjustment adjust(std::uint64_t product_id, std::int64_t delta,
                               const std::optional<std::string>& reason) override {
        std::scoped_lock lock{mutex_};
        auto& item = ensure_item(product_id);
        const std::int64_t after = static_cast<std::int64_t>(item.quantity_on_hand) + delta;
        if (after < static_cast<std::int64_t>(item.quantity_reserved)) {
            throw AppError(ErrorCode::conflict, "Insufficient available stock.");
        }
        if (after > static_cast<std::int64_t>(maximum_quantity)) {
            throw AppError(ErrorCode::validation_failed,
                           std::vector<nexcart::core::ErrorDetail>{
                               {"delta", "must not cause quantity_on_hand to exceed 1000000000"}});
        }
        InventoryAdjustment adjustment;
        adjustment.id = next_adjustment_id++;
        adjustment.product_id = product_id;
        adjustment.delta = delta;
        adjustment.quantity_before = item.quantity_on_hand;
        adjustment.quantity_after = static_cast<std::uint32_t>(after);
        adjustment.reason = reason;
        adjustment.created_at = "2026-01-02 00:00:00";
        item.quantity_on_hand = adjustment.quantity_after;
        item.updated_at = "2026-01-02 00:00:00";
        adjustments.push_back(adjustment);
        return adjustment;
    }

    InventoryAdjustmentListResult list_adjustments(std::uint64_t, const InventoryAdjustmentListQuery& query) override {
        std::scoped_lock lock{mutex_};
        last_adjustment_query = query;
        return adjustment_list_result;
    }

    InventoryItem reserve(std::uint64_t product_id, std::uint32_t quantity) override {
        std::scoped_lock lock{mutex_};
        auto& item = ensure_item(product_id);
        if (quantity_available(item) < quantity) {
            throw AppError(ErrorCode::conflict, "Insufficient stock.");
        }
        item.quantity_reserved += quantity;
        item.updated_at = "2026-01-02 00:00:00";
        return item;
    }

    InventoryItem release(std::uint64_t product_id, std::uint32_t quantity) override {
        std::scoped_lock lock{mutex_};
        auto& item = ensure_item(product_id);
        if (item.quantity_reserved < quantity) {
            throw AppError(ErrorCode::conflict, "Insufficient reserved stock.");
        }
        item.quantity_reserved -= quantity;
        item.updated_at = "2026-01-02 00:00:00";
        return item;
    }

    InventoryItem commit_reserved(std::uint64_t product_id, std::uint32_t quantity) override {
        std::scoped_lock lock{mutex_};
        auto& item = ensure_item(product_id);
        if (item.quantity_reserved < quantity) {
            throw AppError(ErrorCode::conflict, "Insufficient reserved stock.");
        }
        item.quantity_on_hand -= quantity;
        item.quantity_reserved -= quantity;
        item.updated_at = "2026-01-02 00:00:00";
        return item;
    }

    InventoryItem seed_item(std::uint64_t product_id, std::uint32_t on_hand, std::uint32_t reserved,
                            std::uint32_t threshold) {
        std::scoped_lock lock{mutex_};
        auto& item = ensure_item(product_id);
        item.quantity_on_hand = on_hand;
        item.quantity_reserved = reserved;
        item.low_stock_threshold = threshold;
        return item;
    }

    std::vector<InventoryItem> items;
    std::vector<InventoryAdjustment> adjustments;
    InventoryListResult list_result;
    InventoryAdjustmentListResult adjustment_list_result;
    std::optional<InventoryListQuery> last_list_query;
    std::optional<InventoryAdjustmentListQuery> last_adjustment_query;
    std::uint64_t next_item_id{1};
    std::uint64_t next_adjustment_id{1};

private:
    std::vector<InventoryItem>::iterator find_item(std::uint64_t product_id) {
        return std::find_if(items.begin(), items.end(),
                            [product_id](const InventoryItem& item) { return item.product_id == product_id; });
    }

    InventoryItem& ensure_item(std::uint64_t product_id) {
        const auto iterator = find_item(product_id);
        if (iterator != items.end()) {
            return *iterator;
        }
        InventoryItem item;
        item.id = next_item_id++;
        item.product_id = product_id;
        item.created_at = "2026-01-01 00:00:00";
        item.updated_at = "2026-01-01 00:00:00";
        items.push_back(item);
        return items.back();
    }

    std::mutex mutex_;
};

Product make_product(std::uint64_t id) {
    Product product;
    product.id = id;
    product.category_id = 1;
    product.name = "Product " + std::to_string(id);
    product.slug = "product-" + std::to_string(id);
    product.sku = "SKU-" + std::to_string(id);
    product.price = "10.00";
    product.created_at = "2026-01-01 00:00:00";
    product.updated_at = "2026-01-01 00:00:00";
    return product;
}

struct InventoryServiceFixture {
    InventoryServiceFixture() {
        products.products.push_back(make_product(1));
        products.products.push_back(make_product(2));
    }

    FakeProductRepository products;
    FakeInventoryRepository inventory;
    AuthorizationService authorization;
    InventoryService service{inventory, products, authorization};
};

}

TEST(InventoryServiceTest, ListAndGetInventoryRequirePermissionAndValidateQuery) {
    InventoryServiceFixture fixture;
    fixture.inventory.list_result.total_items = 1;
    fixture.inventory.list_result.items.push_back(fixture.inventory.seed_item(1, 10, 2, 3));

    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_inventory("customer", InventoryListQuery{});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_inventory("customer", 1);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    const auto item = fixture.service.get_inventory("admin", 2);
    EXPECT_EQ(item.product_id, 2U);
    EXPECT_EQ(item.quantity_on_hand, 0U);
    EXPECT_EQ(item.quantity_reserved, 0U);

    InventoryListQuery query;
    query.page = 1;
    query.product_id = 1;
    query.low_stock = true;
    const auto result = fixture.service.list_inventory("admin", query);
    ASSERT_EQ(result.items.size(), 1U);
    EXPECT_EQ(result.total_items, 1U);
    ASSERT_TRUE(fixture.inventory.last_list_query.has_value());
    EXPECT_EQ(fixture.inventory.last_list_query->product_id, 1U);

    InventoryListQuery invalid;
    invalid.page = 0;
    invalid.per_page = 101;
    invalid.product_id = 0;
    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_inventory("admin", invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 3U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
        EXPECT_EQ(error.details()[2].field, "product_id");
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_inventory("admin", 404);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(InventoryServiceTest, UpdateInventoryValidatesThresholdAndRequiresProduct) {
    InventoryServiceFixture fixture;

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_inventory("customer", 1, UpdateInventoryInput{});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_inventory("admin", 1, UpdateInventoryInput{});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
    }

    UpdateInventoryInput too_large;
    too_large.low_stock_threshold = maximum_quantity + 1U;
    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_inventory("admin", 1, too_large);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "low_stock_threshold");
    }

    UpdateInventoryInput valid;
    valid.low_stock_threshold = 5;
    const auto updated = fixture.service.update_inventory("admin", 1, valid);
    EXPECT_EQ(updated.product_id, 1U);
    EXPECT_EQ(updated.low_stock_threshold, 5U);
    EXPECT_EQ(updated.updated_at, "2026-01-02 00:00:00");

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_inventory("admin", 404, valid);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(InventoryServiceTest, AdjustStockValidatesInputAndAvailableStock) {
    InventoryServiceFixture fixture;

    AdjustInventoryInput zero_delta;
    zero_delta.delta = 0;
    zero_delta.reason = std::string(256, 'x');
    try {
        [[maybe_unused]] const auto ignored = fixture.service.adjust_stock("customer", 1, zero_delta);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.adjust_stock("admin", 1, zero_delta);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 2U);
        EXPECT_EQ(error.details()[0].field, "delta");
        EXPECT_EQ(error.details()[1].field, "reason");
    }

    AdjustInventoryInput restock;
    restock.delta = 10;
    restock.reason = " Restock ";
    const auto first = fixture.service.adjust_stock("admin", 1, restock);
    EXPECT_EQ(first.id, 1U);
    EXPECT_EQ(first.product_id, 1U);
    EXPECT_EQ(first.delta, 10);
    EXPECT_EQ(first.quantity_before, 0U);
    EXPECT_EQ(first.quantity_after, 10U);
    ASSERT_TRUE(first.reason.has_value());
    EXPECT_EQ(*first.reason, "Restock");

    AdjustInventoryInput sale;
    sale.delta = -3;
    sale.reason = "   ";
    const auto second = fixture.service.adjust_stock("admin", 1, sale);
    EXPECT_EQ(second.id, 2U);
    EXPECT_EQ(second.quantity_before, 10U);
    EXPECT_EQ(second.quantity_after, 7U);
    EXPECT_FALSE(second.reason.has_value());

    AdjustInventoryInput overdraw;
    overdraw.delta = -8;
    try {
        [[maybe_unused]] const auto ignored = fixture.service.adjust_stock("admin", 1, overdraw);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }
    const auto item = fixture.inventory.find_by_product_id(1);
    ASSERT_TRUE(item.has_value());
    EXPECT_EQ(item->quantity_on_hand, 7U);
    EXPECT_EQ(fixture.inventory.adjustments.size(), 2U);

    AdjustInventoryInput too_large;
    too_large.delta = 1000000001;
    try {
        [[maybe_unused]] const auto ignored = fixture.service.adjust_stock("admin", 1, too_large);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "delta");
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.adjust_stock("admin", 404, restock);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(InventoryServiceTest, ListAdjustmentsRequiresPermissionProductAndValidPagination) {
    InventoryServiceFixture fixture;
    InventoryAdjustment adjustment;
    adjustment.id = 1;
    adjustment.product_id = 1;
    adjustment.delta = 5;
    adjustment.quantity_before = 0;
    adjustment.quantity_after = 5;
    adjustment.created_at = "2026-01-01 00:00:00";
    fixture.inventory.adjustment_list_result.total_items = 1;
    fixture.inventory.adjustment_list_result.adjustments.push_back(adjustment);

    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.list_adjustments("customer", 1, InventoryAdjustmentListQuery{});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    InventoryAdjustmentListQuery query;
    query.page = 2;
    query.per_page = 10;
    const auto result = fixture.service.list_adjustments("admin", 1, query);
    ASSERT_EQ(result.adjustments.size(), 1U);
    EXPECT_EQ(result.total_items, 1U);
    ASSERT_TRUE(fixture.inventory.last_adjustment_query.has_value());
    EXPECT_EQ(fixture.inventory.last_adjustment_query->page, 2U);
    EXPECT_EQ(fixture.inventory.last_adjustment_query->per_page, 10U);

    InventoryAdjustmentListQuery invalid;
    invalid.page = 0;
    invalid.per_page = 101;
    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_adjustments("admin", 1, invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 2U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_adjustments("admin", 404, query);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(InventoryServiceTest, ReserveReleaseAndCommitReservedProtectStock) {
    InventoryServiceFixture fixture;
    fixture.inventory.seed_item(1, 5, 0, 2);

    try {
        [[maybe_unused]] const auto ignored = fixture.service.reserve_stock(1, 0);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "quantity");
    }

    const auto reserved = fixture.service.reserve_stock(1, 3);
    EXPECT_EQ(reserved.quantity_on_hand, 5U);
    EXPECT_EQ(reserved.quantity_reserved, 3U);
    EXPECT_EQ(quantity_available(reserved), 2U);

    try {
        [[maybe_unused]] const auto ignored = fixture.service.reserve_stock(1, 3);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    const auto released = fixture.service.release_stock(1, 2);
    EXPECT_EQ(released.quantity_reserved, 1U);
    EXPECT_EQ(quantity_available(released), 4U);

    try {
        [[maybe_unused]] const auto ignored = fixture.service.release_stock(1, 2);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.commit_reserved_stock(1, 2);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    const auto committed = fixture.service.commit_reserved_stock(1, 1);
    EXPECT_EQ(committed.quantity_on_hand, 4U);
    EXPECT_EQ(committed.quantity_reserved, 0U);
    EXPECT_EQ(quantity_available(committed), 4U);

    try {
        [[maybe_unused]] const auto ignored = fixture.service.reserve_stock(404, 1);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(InventoryServiceTest, ConcurrentReservationsPreventOverselling) {
    InventoryServiceFixture fixture;
    fixture.inventory.seed_item(1, 1, 0, 0);

    std::atomic<int> successes{0};
    std::atomic<int> conflicts{0};
    const auto attempt = [&fixture, &successes, &conflicts]() {
        try {
            [[maybe_unused]] const auto reserved = fixture.service.reserve_stock(1, 1);
            successes.fetch_add(1);
        } catch (const AppError& error) {
            if (error.code() == ErrorCode::conflict) {
                conflicts.fetch_add(1);
            }
        }
    };

    std::thread first{attempt};
    std::thread second{attempt};
    first.join();
    second.join();

    EXPECT_EQ(successes.load(), 1);
    EXPECT_EQ(conflicts.load(), 1);
    const auto item = fixture.inventory.find_by_product_id(1);
    ASSERT_TRUE(item.has_value());
    EXPECT_EQ(item->quantity_reserved, 1U);
}

TEST(InventoryServiceTest, ProvisioningCreatesStockRecordAndExposesAvailableQuantity) {
    InventoryServiceFixture fixture;
    fixture.service.provision_for_product(2);
    const auto provisioned = fixture.inventory.find_by_product_id(2);
    ASSERT_TRUE(provisioned.has_value());
    EXPECT_EQ(provisioned->product_id, 2U);
    EXPECT_EQ(provisioned->quantity_on_hand, 0U);
    EXPECT_EQ(fixture.service.available_quantity(2), 0U);

    AdjustInventoryInput restock;
    restock.delta = 4;
    [[maybe_unused]] const auto adjustment = fixture.service.adjust_stock("admin", 2, restock);
    EXPECT_EQ(fixture.service.available_quantity(2), 4U);

    try {
        [[maybe_unused]] const auto ignored = fixture.service.available_quantity(404);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}
