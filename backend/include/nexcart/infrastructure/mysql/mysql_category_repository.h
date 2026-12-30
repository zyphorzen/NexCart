#pragma once

#include <cstdint>
#include <optional>

#include "nexcart/domain/categories/category_repository.h"
#include "nexcart/infrastructure/database/db_client_provider.h"

namespace nexcart::infrastructure::mysql {

class MysqlCategoryRepository final : public domain::categories::CategoryRepository {
public:
    explicit MysqlCategoryRepository(database::DbClientProvider client_provider);

    [[nodiscard]] std::optional<domain::categories::Category> find_by_id(std::uint64_t category_id) override;
    [[nodiscard]] domain::categories::CategoryListResult
    list(const domain::categories::CategoryListQuery& query) override;
    [[nodiscard]] domain::categories::Category create(const domain::categories::Category& category) override;
    [[nodiscard]] domain::categories::Category update(const domain::categories::Category& category) override;
    [[nodiscard]] bool has_children(std::uint64_t category_id) override;
    bool remove(std::uint64_t category_id) override;

private:
    database::DbClientProvider client_provider_;
};

}
