#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/categories/category.h"
#include "nexcart/domain/categories/category_query.h"
#include "nexcart/domain/categories/category_repository.h"

namespace nexcart::application::categories {

struct CreateCategoryInput {
    std::string name;
    std::optional<std::string> slug;
    std::optional<std::string> description;
    std::optional<std::uint64_t> parent_id;
    bool is_active{true};
};

struct UpdateCategoryInput {
    std::optional<std::string> name;
    std::optional<std::string> slug;
    std::optional<std::optional<std::string>> description;
    std::optional<std::optional<std::uint64_t>> parent_id;
    std::optional<bool> is_active;
};

class CategoryService {
public:
    CategoryService(domain::categories::CategoryRepository& categories,
                    const authorization::AuthorizationService& authorization);

    [[nodiscard]] domain::categories::CategoryListResult
    list_public_categories(const domain::categories::CategoryListQuery& query);
    [[nodiscard]] domain::categories::Category get_public_category(std::uint64_t category_id);

    [[nodiscard]] domain::categories::CategoryListResult
    list_categories(std::string_view actor_role, const domain::categories::CategoryListQuery& query);
    [[nodiscard]] domain::categories::Category get_category(std::string_view actor_role, std::uint64_t category_id);
    [[nodiscard]] domain::categories::Category create_category(std::string_view actor_role,
                                                               const CreateCategoryInput& input);
    [[nodiscard]] domain::categories::Category update_category(std::string_view actor_role, std::uint64_t category_id,
                                                               const UpdateCategoryInput& input);
    void delete_category(std::string_view actor_role, std::uint64_t category_id);

    [[nodiscard]] bool category_exists(std::uint64_t category_id);

private:
    [[nodiscard]] domain::categories::CategoryListResult
    list_categories_for_query(const domain::categories::CategoryListQuery& query);
    void validate_parent(std::optional<std::uint64_t> parent_id, std::optional<std::uint64_t> category_id,
                         std::vector<core::ErrorDetail>& details);
    [[nodiscard]] domain::categories::Category require_category(std::uint64_t category_id);

    domain::categories::CategoryRepository& categories_;
    const authorization::AuthorizationService& authorization_;
};

}
