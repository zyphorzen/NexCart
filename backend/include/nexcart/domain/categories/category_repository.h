#pragma once

#include <cstdint>
#include <optional>

#include "nexcart/domain/categories/category.h"
#include "nexcart/domain/categories/category_query.h"

namespace nexcart::domain::categories {

class CategoryRepository {
public:
    virtual ~CategoryRepository() = default;

    [[nodiscard]] virtual std::optional<Category> find_by_id(std::uint64_t category_id) = 0;
    [[nodiscard]] virtual CategoryListResult list(const CategoryListQuery& query) = 0;
    [[nodiscard]] virtual Category create(const Category& category) = 0;
    [[nodiscard]] virtual Category update(const Category& category) = 0;
    [[nodiscard]] virtual bool has_children(std::uint64_t category_id) = 0;
    virtual bool remove(std::uint64_t category_id) = 0;
};

}
