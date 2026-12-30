#include "nexcart/application/categories/category_service.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#include "nexcart/core/error.h"
#include "nexcart/core/validation.h"
#include "nexcart/domain/authorization/permission.h"

namespace nexcart::application::categories {
namespace {

constexpr std::size_t maximum_name_length = 100;
constexpr std::size_t maximum_slug_length = 120;
constexpr std::size_t maximum_description_length = 500;
constexpr std::size_t maximum_search_length = 100;
constexpr std::size_t maximum_page = 1000000;
constexpr std::size_t maximum_per_page = 100;

bool is_ascii_alphanumeric(char character) {
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
           (character >= '0' && character <= '9');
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
        details.push_back({"slug", "must be between 1 and 120 characters"});
        return;
    }
    target = normalized;
}

void normalize_name(const std::string& value, std::string& target, std::vector<core::ErrorDetail>& details) {
    const std::string normalized = core::trim(value);
    if (normalized.empty() || normalized.size() > maximum_name_length) {
        details.push_back({"name", "must be between 1 and 100 characters"});
        return;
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
        details.push_back({"description", "must be at most 500 characters"});
        return;
    }
    target = normalized;
}

bool has_category_change(const UpdateCategoryInput& input) {
    return input.name.has_value() || input.slug.has_value() || input.description.has_value() ||
           input.parent_id.has_value() || input.is_active.has_value();
}

}

CategoryService::CategoryService(domain::categories::CategoryRepository& categories,
                                 const authorization::AuthorizationService& authorization)
    : categories_(categories), authorization_(authorization) {}

domain::categories::CategoryListResult
CategoryService::list_public_categories(const domain::categories::CategoryListQuery& query) {
    domain::categories::CategoryListQuery normalized = query;
    normalized.is_active = true;
    return list_categories_for_query(normalized);
}

domain::categories::Category CategoryService::get_public_category(std::uint64_t category_id) {
    const auto category = categories_.find_by_id(category_id);
    if (!category.has_value() || !category->is_active) {
        throw core::AppError(core::ErrorCode::not_found, "Category not found.");
    }
    return *category;
}

domain::categories::CategoryListResult
CategoryService::list_categories(std::string_view actor_role, const domain::categories::CategoryListQuery& query) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_categories);
    return list_categories_for_query(query);
}

domain::categories::Category CategoryService::get_category(std::string_view actor_role, std::uint64_t category_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_categories);
    return require_category(category_id);
}

domain::categories::Category CategoryService::create_category(std::string_view actor_role,
                                                              const CreateCategoryInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_categories);
    std::vector<core::ErrorDetail> details;

    domain::categories::Category category;
    normalize_name(input.name, category.name, details);

    if (input.slug.has_value()) {
        normalize_slug(*input.slug, category.slug, details);
    } else if (!category.name.empty()) {
        const std::string generated = generate_slug(category.name);
        if (generated.empty() || generated.size() > maximum_slug_length) {
            details.push_back({"slug", "must be provided when a slug cannot be generated from the name"});
        } else {
            category.slug = generated;
        }
    }

    normalize_description(input.description, category.description, details);
    category.parent_id = input.parent_id;
    category.is_active = input.is_active;
    validate_parent(category.parent_id, std::nullopt, details);

    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return categories_.create(category);
}

domain::categories::Category CategoryService::update_category(std::string_view actor_role, std::uint64_t category_id,
                                                              const UpdateCategoryInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_categories);
    domain::categories::Category category = require_category(category_id);
    if (!has_category_change(input)) {
        throw core::AppError(core::ErrorCode::validation_failed, "At least one category field must be provided.");
    }

    std::vector<core::ErrorDetail> details;
    if (input.name.has_value()) {
        normalize_name(*input.name, category.name, details);
    }
    if (input.slug.has_value()) {
        normalize_slug(*input.slug, category.slug, details);
    }
    if (input.description.has_value()) {
        normalize_description(*input.description, category.description, details);
    }
    if (input.parent_id.has_value()) {
        category.parent_id = *input.parent_id;
    }
    if (input.is_active.has_value()) {
        category.is_active = *input.is_active;
    }
    validate_parent(category.parent_id, category_id, details);

    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return categories_.update(category);
}

void CategoryService::delete_category(std::string_view actor_role, std::uint64_t category_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_categories);
    [[maybe_unused]] const auto category = require_category(category_id);
    if (categories_.has_children(category_id)) {
        throw core::AppError(core::ErrorCode::conflict, "Category cannot be deleted while it has child categories.");
    }
    if (!categories_.remove(category_id)) {
        throw core::AppError(core::ErrorCode::not_found, "Category not found.");
    }
}

bool CategoryService::category_exists(std::uint64_t category_id) {
    return categories_.find_by_id(category_id).has_value();
}

domain::categories::CategoryListResult
CategoryService::list_categories_for_query(const domain::categories::CategoryListQuery& query) {
    std::vector<core::ErrorDetail> details;
    if (query.page < 1U || query.page > maximum_page) {
        details.push_back({"page", "must be between 1 and 1000000"});
    }
    if (query.per_page < 1U || query.per_page > maximum_per_page) {
        details.push_back({"per_page", "must be between 1 and 100"});
    }
    if (query.parent_id.has_value() && *query.parent_id == 0) {
        details.push_back({"parent_id", "must be a positive integer"});
    }

    domain::categories::CategoryListQuery normalized = query;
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

    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return categories_.list(normalized);
}

void CategoryService::validate_parent(std::optional<std::uint64_t> parent_id, std::optional<std::uint64_t> category_id,
                                      std::vector<core::ErrorDetail>& details) {
    if (!parent_id.has_value()) {
        return;
    }
    if (category_id.has_value() && *parent_id == *category_id) {
        details.push_back({"parent_id", "must not reference the category itself"});
        return;
    }

    const auto parent = categories_.find_by_id(*parent_id);
    if (!parent.has_value()) {
        details.push_back({"parent_id", "must reference an existing category"});
        return;
    }
    if (!category_id.has_value()) {
        return;
    }

    std::unordered_set<std::uint64_t> visited;
    std::optional<std::uint64_t> cursor = parent->parent_id;
    while (cursor.has_value()) {
        if (*cursor == *category_id) {
            details.push_back({"parent_id", "must not create a parent cycle"});
            return;
        }
        if (!visited.insert(*cursor).second) {
            details.push_back({"parent_id", "must not create a parent cycle"});
            return;
        }
        const auto ancestor = categories_.find_by_id(*cursor);
        if (!ancestor.has_value()) {
            return;
        }
        cursor = ancestor->parent_id;
    }
}

domain::categories::Category CategoryService::require_category(std::uint64_t category_id) {
    const auto category = categories_.find_by_id(category_id);
    if (!category.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Category not found.");
    }
    return *category;
}

}
