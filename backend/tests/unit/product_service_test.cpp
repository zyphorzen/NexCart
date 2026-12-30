#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/application/categories/category_service.h"
#include "nexcart/application/products/product_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/categories/category_repository.h"
#include "nexcart/domain/inventory/inventory_provisioner.h"

namespace {

using nexcart::application::authorization::AuthorizationService;
using nexcart::application::categories::CategoryService;
using nexcart::application::products::CreateProductInput;
using nexcart::application::products::ProductImageInput;
using nexcart::application::products::ProductService;
using nexcart::application::products::UpdateProductInput;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::categories::Category;
using nexcart::domain::categories::CategoryListQuery;
using nexcart::domain::categories::CategoryListResult;
using nexcart::domain::categories::CategoryRepository;
using nexcart::domain::inventory::InventoryProvisioner;
using nexcart::domain::products::Product;
using nexcart::domain::products::ProductImage;
using nexcart::domain::products::ProductListQuery;
using nexcart::domain::products::ProductListResult;
using nexcart::domain::products::ProductRepository;
using nexcart::domain::products::ProductSortField;
using nexcart::domain::products::ProductSortOrder;

std::string lower_ascii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](char character) {
        if (character >= 'A' && character <= 'Z') {
            return static_cast<char>(character - 'A' + 'a');
        }
        return character;
    });
    return value;
}

std::uint64_t price_cents(const std::string& price) {
    const auto dot = price.find('.');
    const std::string integer_part = price.substr(0, dot);
    std::string fractional_part = dot == std::string::npos ? "00" : price.substr(dot + 1U);
    if (fractional_part.size() == 1U) {
        fractional_part.push_back('0');
    }
    return std::stoull(integer_part) * 100U + std::stoull(fractional_part);
}

class FakeCategoryRepository final : public CategoryRepository {
public:
    std::optional<Category> find_by_id(std::uint64_t category_id) override {
        const auto iterator =
            std::find_if(categories.begin(), categories.end(),
                         [category_id](const Category& category) { return category.id == category_id; });
        if (iterator == categories.end()) {
            return std::nullopt;
        }
        return *iterator;
    }

    CategoryListResult list(const CategoryListQuery&) override {
        return {};
    }

    Category create(const Category& category) override {
        return category;
    }

    Category update(const Category& category) override {
        return category;
    }

    bool has_children(std::uint64_t) override {
        return false;
    }

    bool remove(std::uint64_t) override {
        return false;
    }

    std::vector<Category> categories;
};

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

    ProductListResult list(const ProductListQuery& query) override {
        last_list_query = query;
        std::vector<Product> filtered;
        for (const auto& product : products) {
            if (query.is_active.has_value() && product.is_active != *query.is_active) {
                continue;
            }
            if (query.category_id.has_value() && product.category_id != *query.category_id) {
                continue;
            }
            if (query.search.has_value()) {
                const std::string needle = lower_ascii(*query.search);
                const bool matches_name = lower_ascii(product.name).find(needle) != std::string::npos;
                const bool matches_slug = lower_ascii(product.slug).find(needle) != std::string::npos;
                const bool matches_sku = lower_ascii(product.sku).find(needle) != std::string::npos;
                const bool matches_description = product.description.has_value() &&
                                                 lower_ascii(*product.description).find(needle) != std::string::npos;
                if (!matches_name && !matches_slug && !matches_sku && !matches_description) {
                    continue;
                }
            }
            const std::uint64_t cents = price_cents(product.price);
            if (query.min_price.has_value() && cents < price_cents(*query.min_price)) {
                continue;
            }
            if (query.max_price.has_value() && cents > price_cents(*query.max_price)) {
                continue;
            }
            filtered.push_back(product);
        }
        std::sort(filtered.begin(), filtered.end(), [&query](const Product& left, const Product& right) {
            const auto key_for = [&query](const Product& product) -> const std::string& {
                switch (query.sort_by) {
                case ProductSortField::name:
                    return product.name;
                case ProductSortField::price:
                    return product.price;
                case ProductSortField::created_at:
                    return product.created_at;
                case ProductSortField::updated_at:
                    return product.updated_at;
                }
                return product.created_at;
            };
            const std::string& left_key = key_for(left);
            const std::string& right_key = key_for(right);
            if (left_key != right_key) {
                return query.sort_order == ProductSortOrder::ascending ? left_key < right_key : left_key > right_key;
            }
            return left.id < right.id;
        });
        ProductListResult result;
        result.total_items = static_cast<std::uint64_t>(filtered.size());
        const std::size_t start = (query.page - 1U) * query.per_page;
        if (start < filtered.size()) {
            const std::size_t end = std::min(filtered.size(), start + query.per_page);
            result.products.assign(filtered.begin() + static_cast<std::ptrdiff_t>(start),
                                   filtered.begin() + static_cast<std::ptrdiff_t>(end));
        }
        return result;
    }

    Product create(const Product& product) override {
        ensure_unique(product, std::nullopt);
        Product created = product;
        created.id = next_id_++;
        created.created_at = "2026-01-01 00:00:00";
        created.updated_at = "2026-01-01 00:00:00";
        assign_image_identifiers(created);
        sort_images(created.images);
        products.push_back(created);
        return created;
    }

    Product update(const Product& product, bool replace_images) override {
        ensure_unique(product, product.id);
        const auto iterator = std::find_if(products.begin(), products.end(),
                                           [&product](const Product& existing) { return existing.id == product.id; });
        if (iterator == products.end()) {
            throw AppError(ErrorCode::not_found, "Product not found.");
        }
        last_replace_images = replace_images;
        Product updated = product;
        updated.created_at = iterator->created_at;
        updated.updated_at = "2026-01-02 00:00:00";
        if (replace_images) {
            assign_image_identifiers(updated);
        } else {
            for (auto& image : updated.images) {
                image.product_id = updated.id;
            }
        }
        sort_images(updated.images);
        *iterator = updated;
        return updated;
    }

    bool remove(std::uint64_t product_id) override {
        const auto iterator = std::find_if(products.begin(), products.end(),
                                           [product_id](const Product& product) { return product.id == product_id; });
        if (iterator == products.end()) {
            return false;
        }
        products.erase(iterator);
        return true;
    }

    std::vector<Product> products;
    std::optional<ProductListQuery> last_list_query;
    std::optional<bool> last_replace_images;

private:
    void ensure_unique(const Product& product, std::optional<std::uint64_t> ignored_id) const {
        for (const auto& existing : products) {
            if (ignored_id.has_value() && existing.id == *ignored_id) {
                continue;
            }
            if (lower_ascii(existing.slug) == lower_ascii(product.slug)) {
                throw AppError(ErrorCode::conflict, "A product with this slug already exists.");
            }
            if (lower_ascii(existing.sku) == lower_ascii(product.sku)) {
                throw AppError(ErrorCode::conflict, "A product with this SKU already exists.");
            }
        }
    }

    void assign_image_identifiers(Product& product) {
        for (auto& image : product.images) {
            image.id = next_image_id_++;
            image.product_id = product.id;
            image.created_at = "2026-01-01 00:00:00";
            image.updated_at = "2026-01-01 00:00:00";
        }
    }

    static void sort_images(std::vector<ProductImage>& images) {
        std::stable_sort(images.begin(), images.end(), [](const ProductImage& left, const ProductImage& right) {
            return left.sort_order < right.sort_order;
        });
    }

    std::uint64_t next_id_{1};
    std::uint64_t next_image_id_{1};
};

Product make_product(std::uint64_t id, std::uint64_t category_id, std::string name, std::string slug, std::string sku,
                     std::string price, bool active = true, std::optional<std::string> description = std::nullopt,
                     std::vector<ProductImage> images = {}) {
    Product product;
    product.id = id;
    product.category_id = category_id;
    product.name = std::move(name);
    product.slug = std::move(slug);
    product.sku = std::move(sku);
    product.description = std::move(description);
    product.price = std::move(price);
    product.is_active = active;
    product.images = std::move(images);
    product.created_at = "2026-01-01 00:00:00";
    product.updated_at = "2026-01-01 00:00:00";
    return product;
}

Category make_category(std::uint64_t id, std::string name, std::string slug) {
    Category category;
    category.id = id;
    category.name = std::move(name);
    category.slug = std::move(slug);
    category.created_at = "2026-01-01 00:00:00";
    category.updated_at = "2026-01-01 00:00:00";
    return category;
}

ProductImage make_image(std::uint64_t id, std::uint64_t product_id, std::string url, std::uint32_t sort_order) {
    ProductImage image;
    image.id = id;
    image.product_id = product_id;
    image.url = std::move(url);
    image.sort_order = sort_order;
    image.created_at = "2026-01-01 00:00:00";
    image.updated_at = "2026-01-01 00:00:00";
    return image;
}

CreateProductInput valid_create_product_input() {
    CreateProductInput input;
    input.category_id = 1;
    input.name = "  Wireless Mouse  ";
    input.sku = " wm-001 ";
    input.description = "  Ergonomic mouse  ";
    input.price = " 19.5 ";
    ProductImageInput image;
    image.url = " https://cdn.example.com/mouse.jpg ";
    image.alt_text = " Front view ";
    input.images.push_back(image);
    return input;
}

struct ProductServiceFixture {
    ProductServiceFixture() {
        categories.categories.push_back(make_category(1, "Electronics", "electronics"));
        categories.categories.push_back(make_category(2, "Books", "books"));
    }

    FakeCategoryRepository categories;
    AuthorizationService authorization;
    CategoryService category_service{categories, authorization};
    FakeProductRepository products;
    ProductService service{products, category_service, authorization};
};

class FakeInventoryProvisioner final : public InventoryProvisioner {
public:
    void provision_for_product(std::uint64_t product_id) override {
        product_ids.push_back(product_id);
    }

    std::vector<std::uint64_t> product_ids;
};

}

TEST(ProductServiceTest, PublicListingAndLookupExposeOnlyActiveProducts) {
    ProductServiceFixture fixture;
    fixture.products.products.push_back(
        make_product(1, 1, "Wireless Mouse", "wireless-mouse", "WM-001", "19.99", true, std::string{"Mouse"}));
    fixture.products.products.push_back(
        make_product(2, 1, "Archived Mouse", "archived-mouse", "WM-002", "15.00", false));
    fixture.products.products.push_back(make_product(3, 2, "Novel", "novel", "BK-001", "9.50", true));

    ProductListQuery query;
    query.category_id = 1;
    query.is_active = false;
    const auto result = fixture.service.list_public_products(query);
    ASSERT_EQ(result.products.size(), 1U);
    EXPECT_EQ(result.products[0].id, 1U);
    EXPECT_EQ(result.total_items, 1U);
    ASSERT_TRUE(fixture.products.last_list_query.has_value());
    ASSERT_TRUE(fixture.products.last_list_query->is_active.has_value());
    EXPECT_TRUE(*fixture.products.last_list_query->is_active);

    const auto product = fixture.service.get_public_product(1);
    EXPECT_EQ(product.name, "Wireless Mouse");

    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_public_product(2);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_public_product(404);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(ProductServiceTest, CreateProductRequiresPermissionAndNormalizesFields) {
    ProductServiceFixture fixture;
    const auto input = valid_create_product_input();

    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_product("customer", input);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    const auto created = fixture.service.create_product("admin", input);
    EXPECT_EQ(created.id, 1U);
    EXPECT_EQ(created.category_id, 1U);
    EXPECT_EQ(created.name, "Wireless Mouse");
    EXPECT_EQ(created.slug, "wireless-mouse");
    EXPECT_EQ(created.sku, "WM-001");
    ASSERT_TRUE(created.description.has_value());
    EXPECT_EQ(*created.description, "Ergonomic mouse");
    EXPECT_EQ(created.price, "19.50");
    EXPECT_TRUE(created.is_active);
    EXPECT_EQ(created.created_at, "2026-01-01 00:00:00");
    ASSERT_EQ(created.images.size(), 1U);
    EXPECT_EQ(created.images[0].id, 1U);
    EXPECT_EQ(created.images[0].product_id, 1U);
    EXPECT_EQ(created.images[0].url, "https://cdn.example.com/mouse.jpg");
    ASSERT_TRUE(created.images[0].alt_text.has_value());
    EXPECT_EQ(*created.images[0].alt_text, "Front view");
    EXPECT_EQ(created.images[0].sort_order, 0U);

    CreateProductInput explicit_input;
    explicit_input.category_id = 2;
    explicit_input.name = "Clean Code";
    explicit_input.slug = " Clean_Code--Book ";
    explicit_input.sku = "bk.001";
    explicit_input.description = "   ";
    explicit_input.price = "00100";
    explicit_input.is_active = false;
    ProductImageInput second_image;
    second_image.url = "https://cdn.example.com/back.jpg";
    second_image.sort_order = 5;
    ProductImageInput first_image;
    first_image.url = "https://cdn.example.com/cover.jpg";
    explicit_input.images = {first_image, second_image};
    const auto explicit_created = fixture.service.create_product("admin", explicit_input);
    EXPECT_EQ(explicit_created.slug, "clean-code-book");
    EXPECT_EQ(explicit_created.sku, "BK.001");
    EXPECT_FALSE(explicit_created.description.has_value());
    EXPECT_EQ(explicit_created.price, "100.00");
    EXPECT_FALSE(explicit_created.is_active);
    ASSERT_EQ(explicit_created.images.size(), 2U);
    EXPECT_EQ(explicit_created.images[0].sort_order, 0U);
    EXPECT_EQ(explicit_created.images[1].sort_order, 5U);
}

TEST(ProductServiceTest, CreateProductValidatesFieldsCategoryAndImages) {
    ProductServiceFixture fixture;
    CreateProductInput invalid;
    invalid.category_id = 404;
    invalid.name = "   ";
    invalid.slug = "bad/slug!";
    invalid.sku = "bad sku!";
    invalid.description = std::string(5001, 'x');
    invalid.price = "19.999";
    ProductImageInput invalid_image;
    invalid_image.url = "   ";
    invalid_image.alt_text = std::string(256, 'x');
    invalid_image.sort_order = 10001;
    invalid.images.push_back(invalid_image);

    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_product("admin", invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 9U);
        EXPECT_EQ(error.details()[0].field, "name");
        EXPECT_EQ(error.details()[1].field, "slug");
        EXPECT_EQ(error.details()[2].field, "sku");
        EXPECT_EQ(error.details()[3].field, "description");
        EXPECT_EQ(error.details()[4].field, "price");
        EXPECT_EQ(error.details()[5].field, "category_id");
        EXPECT_EQ(error.details()[6].field, "images[0].url");
        EXPECT_EQ(error.details()[7].field, "images[0].alt_text");
        EXPECT_EQ(error.details()[8].field, "images[0].sort_order");
    }

    CreateProductInput zero_category;
    zero_category.name = "Mouse";
    zero_category.sku = "WM-1";
    zero_category.price = "10";
    zero_category.category_id = 0;
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_product("admin", zero_category);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "category_id");
    }

    CreateProductInput generated_slug_failure;
    generated_slug_failure.category_id = 1;
    generated_slug_failure.name = "!!!";
    generated_slug_failure.sku = "WM-1";
    generated_slug_failure.price = "10";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_product("admin", generated_slug_failure);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "slug");
    }

    CreateProductInput too_many_images = valid_create_product_input();
    too_many_images.images.assign(21,
                                  ProductImageInput{"https://cdn.example.com/image.jpg", std::nullopt, std::nullopt});
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_product("admin", too_many_images);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "images");
    }

    CreateProductInput maximum_price = valid_create_product_input();
    maximum_price.price = "9999999999.99";
    const auto created = fixture.service.create_product("admin", maximum_price);
    EXPECT_EQ(created.price, "9999999999.99");

    CreateProductInput over_maximum_price = valid_create_product_input();
    over_maximum_price.price = "10000000000.00";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_product("admin", over_maximum_price);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "price");
    }
}

TEST(ProductServiceTest, UpdateProductRequiresChangeAndSynchronizesImages) {
    ProductServiceFixture fixture;
    Product existing = make_product(1, 1, "Mouse", "mouse", "WM-001", "19.99");
    existing.images.push_back(make_image(7, 1, "https://cdn.example.com/mouse.jpg", 0));
    fixture.products.products.push_back(existing);

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_product("customer", 1, UpdateProductInput{});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_product("admin", 1, UpdateProductInput{});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
    }

    UpdateProductInput fields;
    fields.name = "  Updated Mouse  ";
    fields.slug = " Updated_Mouse ";
    fields.sku = "wm-002";
    fields.description = std::optional<std::string>{};
    fields.price = "25";
    fields.is_active = false;
    fields.category_id = 2;
    const auto updated = fixture.service.update_product("admin", 1, fields);
    EXPECT_EQ(updated.name, "Updated Mouse");
    EXPECT_EQ(updated.slug, "updated-mouse");
    EXPECT_EQ(updated.sku, "WM-002");
    EXPECT_FALSE(updated.description.has_value());
    EXPECT_EQ(updated.price, "25.00");
    EXPECT_FALSE(updated.is_active);
    EXPECT_EQ(updated.category_id, 2U);
    EXPECT_EQ(updated.created_at, "2026-01-01 00:00:00");
    EXPECT_EQ(updated.updated_at, "2026-01-02 00:00:00");
    ASSERT_EQ(updated.images.size(), 1U);
    EXPECT_EQ(updated.images[0].id, 7U);
    ASSERT_TRUE(fixture.products.last_replace_images.has_value());
    EXPECT_FALSE(*fixture.products.last_replace_images);

    UpdateProductInput clear_images;
    clear_images.images = std::vector<ProductImageInput>{};
    const auto cleared = fixture.service.update_product("admin", 1, clear_images);
    EXPECT_TRUE(cleared.images.empty());
    ASSERT_TRUE(fixture.products.last_replace_images.has_value());
    EXPECT_TRUE(*fixture.products.last_replace_images);

    UpdateProductInput replace_images;
    ProductImageInput image;
    image.url = "https://cdn.example.com/new.jpg";
    replace_images.images = std::vector<ProductImageInput>{image};
    const auto replaced = fixture.service.update_product("admin", 1, replace_images);
    ASSERT_EQ(replaced.images.size(), 1U);
    EXPECT_EQ(replaced.images[0].id, 1U);
    EXPECT_EQ(replaced.images[0].url, "https://cdn.example.com/new.jpg");

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_product("admin", 404, fields);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(ProductServiceTest, UpdateProductValidatesFieldsCategoryAndImages) {
    ProductServiceFixture fixture;
    fixture.products.products.push_back(make_product(1, 1, "Mouse", "mouse", "WM-001", "19.99"));

    UpdateProductInput invalid;
    invalid.category_id = 404;
    invalid.name = " ";
    invalid.slug = "bad slug!";
    invalid.sku = "bad sku!";
    invalid.description = std::string(5001, 'x');
    invalid.price = "19.999";
    ProductImageInput invalid_image;
    invalid_image.url = "   ";
    invalid.images = std::vector<ProductImageInput>{invalid_image};

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_product("admin", 1, invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 7U);
        EXPECT_EQ(error.details()[0].field, "name");
        EXPECT_EQ(error.details()[1].field, "slug");
        EXPECT_EQ(error.details()[2].field, "sku");
        EXPECT_EQ(error.details()[3].field, "description");
        EXPECT_EQ(error.details()[4].field, "price");
        EXPECT_EQ(error.details()[5].field, "category_id");
        EXPECT_EQ(error.details()[6].field, "images[0].url");
    }
}

TEST(ProductServiceTest, DeleteProductRequiresPermissionAndReportsMissingProducts) {
    ProductServiceFixture fixture;
    fixture.products.products.push_back(make_product(1, 1, "Mouse", "mouse", "WM-001", "19.99"));

    try {
        fixture.service.delete_product("customer", 1);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    fixture.service.delete_product("admin", 1);
    EXPECT_FALSE(fixture.products.find_by_id(1).has_value());

    try {
        fixture.service.delete_product("admin", 1);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(ProductServiceTest, AdminListProductsRequiresPermissionAndValidatesQuery) {
    ProductServiceFixture fixture;
    fixture.products.products.push_back(
        make_product(1, 1, "Wireless Mouse", "wireless-mouse", "WM-001", "19.99", false));
    fixture.products.products.push_back(make_product(2, 1, "USB Cable", "usb-cable", "CB-001", "5.00", true));
    fixture.products.products.push_back(make_product(3, 2, "Novel", "novel", "BK-001", "12.00", true));

    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_products("customer", ProductListQuery{});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    ProductListQuery query;
    query.page = 2;
    query.per_page = 1;
    query.search = "  mouse  ";
    query.category_id = 1;
    query.is_active = false;
    query.min_price = " 10 ";
    query.max_price = " 30.5 ";
    query.sort_by = ProductSortField::price;
    query.sort_order = ProductSortOrder::ascending;
    const auto result = fixture.service.list_products("admin", query);
    ASSERT_TRUE(fixture.products.last_list_query.has_value());
    ASSERT_TRUE(fixture.products.last_list_query->search.has_value());
    EXPECT_EQ(*fixture.products.last_list_query->search, "mouse");
    ASSERT_TRUE(fixture.products.last_list_query->min_price.has_value());
    EXPECT_EQ(*fixture.products.last_list_query->min_price, "10.00");
    ASSERT_TRUE(fixture.products.last_list_query->max_price.has_value());
    EXPECT_EQ(*fixture.products.last_list_query->max_price, "30.50");
    EXPECT_EQ(result.total_items, 1U);
    EXPECT_TRUE(result.products.empty());

    const auto inactive = fixture.service.get_product("admin", 1);
    EXPECT_FALSE(inactive.is_active);

    ProductListQuery invalid;
    invalid.page = 0;
    invalid.per_page = 101;
    invalid.category_id = 0;
    invalid.search = std::string(101, 'x');
    invalid.min_price = "invalid";
    invalid.max_price = "also-invalid";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_products("admin", invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 6U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
        EXPECT_EQ(error.details()[2].field, "category_id");
        EXPECT_EQ(error.details()[3].field, "search");
        EXPECT_EQ(error.details()[4].field, "min_price");
        EXPECT_EQ(error.details()[5].field, "max_price");
    }

    ProductListQuery inverted_range;
    inverted_range.min_price = "20";
    inverted_range.max_price = "10";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_products("admin", inverted_range);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "max_price");
    }
}

TEST(ProductServiceTest, PublicListValidatesQueryParameters) {
    ProductServiceFixture fixture;

    ProductListQuery invalid;
    invalid.page = 0;
    invalid.per_page = 101;
    invalid.category_id = 0;
    invalid.min_price = "invalid";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_public_products(invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 4U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
        EXPECT_EQ(error.details()[2].field, "category_id");
        EXPECT_EQ(error.details()[3].field, "min_price");
    }
}

TEST(ProductServiceTest, CreateProductProvisionsInventoryWhenConfigured) {
    ProductServiceFixture fixture;
    FakeInventoryProvisioner provisioner;
    ProductService service{fixture.products, fixture.category_service, fixture.authorization, &provisioner};

    const auto created = service.create_product("admin", valid_create_product_input());
    ASSERT_EQ(provisioner.product_ids.size(), 1U);
    EXPECT_EQ(provisioner.product_ids[0], created.id);
}

TEST(ProductServiceTest, PropagatesDuplicateSlugAndSkuConflicts) {
    ProductServiceFixture fixture;
    fixture.products.products.push_back(make_product(1, 1, "Mouse", "mouse", "WM-001", "19.99"));
    fixture.products.products.push_back(make_product(2, 1, "Keyboard", "keyboard", "KB-001", "49.99"));

    CreateProductInput duplicate_slug = valid_create_product_input();
    duplicate_slug.slug = "MOUSE";
    duplicate_slug.sku = "OTHER-SKU";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_product("admin", duplicate_slug);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    CreateProductInput duplicate_sku = valid_create_product_input();
    duplicate_sku.name = "Other Product";
    duplicate_sku.slug = "other-product";
    duplicate_sku.sku = "kb-001";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_product("admin", duplicate_sku);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    UpdateProductInput update;
    update.slug = "keyboard";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_product("admin", 1, update);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }
}
