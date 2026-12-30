#pragma once

#include <cstdint>
#include <optional>

#include "nexcart/domain/products/product_repository.h"
#include "nexcart/infrastructure/database/db_client_provider.h"

namespace nexcart::infrastructure::mysql {

class MysqlProductRepository final : public domain::products::ProductRepository {
public:
    explicit MysqlProductRepository(database::DbClientProvider client_provider);

    [[nodiscard]] std::optional<domain::products::Product> find_by_id(std::uint64_t product_id) override;
    [[nodiscard]] domain::products::ProductListResult list(const domain::products::ProductListQuery& query) override;
    [[nodiscard]] domain::products::Product create(const domain::products::Product& product) override;
    [[nodiscard]] domain::products::Product update(const domain::products::Product& product,
                                                   bool replace_images) override;
    bool remove(std::uint64_t product_id) override;

private:
    database::DbClientProvider client_provider_;
};

}
