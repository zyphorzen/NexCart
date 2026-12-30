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
#include "nexcart/core/error.h"

namespace {

using nexcart::application::authorization::AuthorizationService;
using nexcart::application::categories::CategoryService;
using nexcart::application::categories::CreateCategoryInput;
using nexcart::application::categories::UpdateCategoryInput;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::categories::Category;
using nexcart::domain::categories::CategoryListQuery;
using nexcart::domain::categories::CategoryListResult;
using nexcart::domain::categories::CategoryRepository;
using nexcart::domain::categories::CategorySortField;
using nexcart::domain::categories::CategorySortOrder;

std::string lower_ascii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](char character) {
        if (character >= 'A' && character <= 'Z') {
            return static_cast<char>(character - 'A' + 'a');
        }
        return character;
    });
    return value;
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

    CategoryListResult list(const CategoryListQuery& query) override {
        last_list_query = query;
        std::vector<Category> filtered;
        for (const auto& category : categories) {
            if (query.is_active.has_value() && category.is_active != *query.is_active) {
                continue;
            }
            if (query.parent_id.has_value() &&
                (!category.parent_id.has_value() || *category.parent_id != *query.parent_id)) {
                continue;
            }
            if (query.search.has_value()) {
                const std::string needle = lower_ascii(*query.search);
                if (lower_ascii(category.name).find(needle) == std::string::npos &&
                    lower_ascii(category.slug).find(needle) == std::string::npos) {
                    continue;
                }
            }
            filtered.push_back(category);
        }
        std::sort(filtered.begin(), filtered.end(), [&query](const Category& left, const Category& right) {
            const auto key_for = [&query](const Category& category) -> const std::string& {
                switch (query.sort_by) {
                case CategorySortField::name:
                    return category.name;
                case CategorySortField::created_at:
                    return category.created_at;
                case CategorySortField::updated_at:
                    return category.updated_at;
                }
                return category.name;
            };
            const std::string& left_key = key_for(left);
            const std::string& right_key = key_for(right);
            if (left_key != right_key) {
                return query.sort_order == CategorySortOrder::ascending ? left_key < right_key : left_key > right_key;
            }
            return left.id < right.id;
        });
        const std::uint64_t total = static_cast<std::uint64_t>(filtered.size());
        const std::size_t start = (query.page - 1U) * query.per_page;
        CategoryListResult result;
        result.total_items = total;
        if (start < filtered.size()) {
            const std::size_t end = std::min(filtered.size(), start + query.per_page);
            result.categories.assign(filtered.begin() + static_cast<std::ptrdiff_t>(start),
                                     filtered.begin() + static_cast<std::ptrdiff_t>(end));
        }
        return result;
    }

    Category create(const Category& category) override {
        ensure_unique(category, std::nullopt);
        Category created = category;
        created.id = next_id_++;
        created.created_at = "2026-01-01 00:00:00";
        created.updated_at = "2026-01-01 00:00:00";
        categories.push_back(created);
        return created;
    }

    Category update(const Category& category) override {
        ensure_unique(category, category.id);
        const auto iterator = std::find_if(categories.begin(), categories.end(), [&category](const Category& existing) {
            return existing.id == category.id;
        });
        if (iterator == categories.end()) {
            throw AppError(ErrorCode::not_found, "Category not found.");
        }
        Category updated = category;
        updated.created_at = iterator->created_at;
        updated.updated_at = "2026-01-02 00:00:00";
        *iterator = updated;
        return updated;
    }

    bool has_children(std::uint64_t category_id) override {
        return std::any_of(categories.begin(), categories.end(), [category_id](const Category& category) {
            return category.parent_id.has_value() && *category.parent_id == category_id;
        });
    }

    bool remove(std::uint64_t category_id) override {
        const auto iterator =
            std::find_if(categories.begin(), categories.end(),
                         [category_id](const Category& category) { return category.id == category_id; });
        if (iterator == categories.end()) {
            return false;
        }
        categories.erase(iterator);
        return true;
    }

    std::vector<Category> categories;
    std::optional<CategoryListQuery> last_list_query;

private:
    void ensure_unique(const Category& category, std::optional<std::uint64_t> ignored_id) const {
        for (const auto& existing : categories) {
            if (ignored_id.has_value() && existing.id == *ignored_id) {
                continue;
            }
            if (lower_ascii(existing.name) == lower_ascii(category.name)) {
                throw AppError(ErrorCode::conflict, "A category with this name already exists.");
            }
            if (lower_ascii(existing.slug) == lower_ascii(category.slug)) {
                throw AppError(ErrorCode::conflict, "A category with this slug already exists.");
            }
        }
    }

    std::uint64_t next_id_{1};
};

Category make_category(std::uint64_t id, std::optional<std::uint64_t> parent_id, std::string name, std::string slug,
                       bool active = true, std::optional<std::string> description = std::nullopt) {
    Category category;
    category.id = id;
    category.parent_id = parent_id;
    category.name = std::move(name);
    category.slug = std::move(slug);
    category.description = std::move(description);
    category.is_active = active;
    category.created_at = "2026-01-01 00:00:00";
    category.updated_at = "2026-01-01 00:00:00";
    return category;
}

struct CategoryServiceFixture {
    FakeCategoryRepository categories;
    AuthorizationService authorization;
    CategoryService service{categories, authorization};
};

}

TEST(CategoryServiceTest, PublicListingAndLookupExposeOnlyActiveCategories) {
    CategoryServiceFixture fixture;
    fixture.categories.categories.push_back(make_category(1, std::nullopt, "Electronics", "electronics"));
    fixture.categories.categories.push_back(
        make_category(2, std::nullopt, "Archived", "archived", false, std::string{"Old category"}));
    fixture.categories.categories.push_back(make_category(3, 1, "Laptops", "laptops"));
    fixture.categories.categories.push_back(make_category(4, 1, "Retired Laptops", "retired-laptops", false));

    CategoryListQuery query;
    query.is_active = false;
    query.parent_id = 1;
    const auto result = fixture.service.list_public_categories(query);
    ASSERT_EQ(result.categories.size(), 1U);
    EXPECT_EQ(result.categories[0].id, 3U);
    EXPECT_EQ(result.total_items, 1U);
    ASSERT_TRUE(fixture.categories.last_list_query.has_value());
    ASSERT_TRUE(fixture.categories.last_list_query->is_active.has_value());
    EXPECT_TRUE(*fixture.categories.last_list_query->is_active);

    const auto category = fixture.service.get_public_category(3);
    EXPECT_EQ(category.name, "Laptops");

    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_public_category(2);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_public_category(404);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(CategoryServiceTest, CreateCategoryRequiresAdminPermissionAndNormalizesFields) {
    CategoryServiceFixture fixture;

    CreateCategoryInput input;
    input.name = "  Home & Living  ";
    input.description = "  Furniture and decor  ";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_category("customer", input);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    const auto created = fixture.service.create_category("admin", input);
    EXPECT_EQ(created.id, 1U);
    EXPECT_EQ(created.name, "Home & Living");
    EXPECT_EQ(created.slug, "home-living");
    ASSERT_TRUE(created.description.has_value());
    EXPECT_EQ(*created.description, "Furniture and decor");
    EXPECT_FALSE(created.parent_id.has_value());
    EXPECT_TRUE(created.is_active);
    EXPECT_EQ(created.created_at, "2026-01-01 00:00:00");

    CreateCategoryInput explicit_input;
    explicit_input.name = "Smart Home Devices";
    explicit_input.slug = "  Smart_Home--Devices  ";
    explicit_input.description = "   ";
    explicit_input.parent_id = 1;
    explicit_input.is_active = false;
    const auto explicit_created = fixture.service.create_category("admin", explicit_input);
    EXPECT_EQ(explicit_created.name, "Smart Home Devices");
    EXPECT_EQ(explicit_created.slug, "smart-home-devices");
    EXPECT_FALSE(explicit_created.description.has_value());
    ASSERT_TRUE(explicit_created.parent_id.has_value());
    EXPECT_EQ(*explicit_created.parent_id, 1U);
    EXPECT_FALSE(explicit_created.is_active);
}

TEST(CategoryServiceTest, CreateCategoryValidatesFieldsAndParent) {
    CategoryServiceFixture fixture;

    CreateCategoryInput invalid;
    invalid.name = "   ";
    invalid.slug = "bad/slug!";
    invalid.description = std::string(501, 'x');
    invalid.parent_id = 404;
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_category("admin", invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 4U);
        EXPECT_EQ(error.details()[0].field, "name");
        EXPECT_EQ(error.details()[1].field, "slug");
        EXPECT_EQ(error.details()[2].field, "description");
        EXPECT_EQ(error.details()[3].field, "parent_id");
    }

    CreateCategoryInput unmatchable_name;
    unmatchable_name.name = "!!!";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_category("admin", unmatchable_name);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "slug");
    }
}

TEST(CategoryServiceTest, UpdateCategoryRequiresChangeAndPreventsParentCycles) {
    CategoryServiceFixture fixture;
    fixture.categories.categories.push_back(make_category(1, std::nullopt, "Root", "root"));
    fixture.categories.categories.push_back(make_category(2, 1, "Child", "child"));
    fixture.categories.categories.push_back(make_category(3, 2, "Grandchild", "grandchild"));

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_category("customer", 1, UpdateCategoryInput{});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_category("admin", 1, UpdateCategoryInput{});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
    }

    UpdateCategoryInput self_parent;
    self_parent.parent_id = std::uint64_t{1};
    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_category("admin", 1, self_parent);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "parent_id");
    }

    UpdateCategoryInput cycle;
    cycle.parent_id = std::uint64_t{3};
    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_category("admin", 1, cycle);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "parent_id");
    }

    UpdateCategoryInput valid;
    valid.name = "  Consumer Electronics  ";
    valid.slug = " Consumer_Electronics ";
    valid.description = std::optional<std::string>{};
    valid.parent_id = std::optional<std::uint64_t>{};
    valid.is_active = false;
    const auto updated = fixture.service.update_category("admin", 2, valid);
    EXPECT_EQ(updated.name, "Consumer Electronics");
    EXPECT_EQ(updated.slug, "consumer-electronics");
    EXPECT_FALSE(updated.description.has_value());
    EXPECT_FALSE(updated.parent_id.has_value());
    EXPECT_FALSE(updated.is_active);
    EXPECT_EQ(updated.created_at, "2026-01-01 00:00:00");
    EXPECT_EQ(updated.updated_at, "2026-01-02 00:00:00");

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_category("admin", 404, valid);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(CategoryServiceTest, UpdateCategoryValidatesFieldsAndParentExistence) {
    CategoryServiceFixture fixture;
    fixture.categories.categories.push_back(make_category(1, std::nullopt, "Root", "root"));

    UpdateCategoryInput invalid;
    invalid.name = " ";
    invalid.slug = "invalid slug!";
    invalid.description = std::string(501, 'x');
    invalid.parent_id = std::uint64_t{404};
    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_category("admin", 1, invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 4U);
        EXPECT_EQ(error.details()[0].field, "name");
        EXPECT_EQ(error.details()[1].field, "slug");
        EXPECT_EQ(error.details()[2].field, "description");
        EXPECT_EQ(error.details()[3].field, "parent_id");
    }
}

TEST(CategoryServiceTest, DeleteCategoryProtectsHierarchyAndReportsMissingCategories) {
    CategoryServiceFixture fixture;
    fixture.categories.categories.push_back(make_category(1, std::nullopt, "Root", "root"));
    fixture.categories.categories.push_back(make_category(2, 1, "Child", "child"));

    try {
        fixture.service.delete_category("customer", 2);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        fixture.service.delete_category("admin", 1);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    fixture.service.delete_category("admin", 2);
    EXPECT_FALSE(fixture.categories.find_by_id(2).has_value());

    try {
        fixture.service.delete_category("admin", 2);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(CategoryServiceTest, AdminListAndLookupRequirePermissionAndValidateQuery) {
    CategoryServiceFixture fixture;
    fixture.categories.categories.push_back(make_category(1, std::nullopt, "Electronics", "electronics"));
    fixture.categories.categories.push_back(make_category(2, 1, "Laptops", "laptops", false));
    fixture.categories.categories.push_back(make_category(3, 1, "Phones", "phones", true));

    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_categories("customer", CategoryListQuery{});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_category("customer", 2);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    CategoryListQuery query;
    query.page = 2;
    query.per_page = 1;
    query.search = "  laptop  ";
    query.parent_id = 1;
    query.is_active = false;
    query.sort_by = CategorySortField::created_at;
    query.sort_order = CategorySortOrder::descending;
    const auto result = fixture.service.list_categories("admin", query);
    ASSERT_TRUE(fixture.categories.last_list_query.has_value());
    ASSERT_TRUE(fixture.categories.last_list_query->search.has_value());
    EXPECT_EQ(*fixture.categories.last_list_query->search, "laptop");
    ASSERT_TRUE(fixture.categories.last_list_query->is_active.has_value());
    EXPECT_FALSE(*fixture.categories.last_list_query->is_active);
    EXPECT_EQ(result.total_items, 1U);
    EXPECT_TRUE(result.categories.empty());

    const auto inactive = fixture.service.get_category("admin", 2);
    EXPECT_FALSE(inactive.is_active);
    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_category("admin", 404);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    CategoryListQuery invalid;
    invalid.page = 0;
    invalid.per_page = 101;
    invalid.search = std::string(101, 'x');
    invalid.parent_id = 0;
    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_categories("admin", invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 4U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
        EXPECT_EQ(error.details()[2].field, "parent_id");
        EXPECT_EQ(error.details()[3].field, "search");
    }
}

TEST(CategoryServiceTest, PublicListValidatesQueryParameters) {
    CategoryServiceFixture fixture;

    CategoryListQuery invalid;
    invalid.page = 0;
    invalid.per_page = 101;
    invalid.parent_id = 0;
    invalid.search = std::string(101, 'x');
    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_public_categories(invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 4U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
        EXPECT_EQ(error.details()[2].field, "parent_id");
        EXPECT_EQ(error.details()[3].field, "search");
    }
}

TEST(CategoryServiceTest, PropagatesDuplicateNameAndSlugConflicts) {
    CategoryServiceFixture fixture;
    fixture.categories.categories.push_back(make_category(1, std::nullopt, "Electronics", "electronics"));
    fixture.categories.categories.push_back(make_category(2, std::nullopt, "Books", "books"));

    CreateCategoryInput duplicate_name;
    duplicate_name.name = "electronics";
    duplicate_name.slug = "different-slug";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_category("admin", duplicate_name);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    CreateCategoryInput duplicate_slug;
    duplicate_slug.name = "Different Name";
    duplicate_slug.slug = "BOOKS";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_category("admin", duplicate_slug);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    UpdateCategoryInput update;
    update.name = "Books";
    update.slug = "electronics";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_category("admin", 2, update);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }
}

TEST(CategoryServiceTest, ReportsCategoryExistenceForCatalogCoordination) {
    CategoryServiceFixture fixture;
    fixture.categories.categories.push_back(make_category(1, std::nullopt, "Electronics", "electronics"));

    EXPECT_TRUE(fixture.service.category_exists(1));
    EXPECT_FALSE(fixture.service.category_exists(404));
}
