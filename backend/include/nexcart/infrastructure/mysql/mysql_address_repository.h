#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "nexcart/domain/users/address.h"
#include "nexcart/domain/users/address_repository.h"
#include "nexcart/infrastructure/database/db_client_provider.h"

namespace nexcart::infrastructure::mysql {

class MysqlAddressRepository final : public domain::users::AddressRepository {
public:
    explicit MysqlAddressRepository(database::DbClientProvider client_provider);

    [[nodiscard]] std::vector<domain::users::Address> list_by_user(std::uint64_t user_id) override;
    [[nodiscard]] std::optional<domain::users::Address> find_by_id_for_user(std::uint64_t address_id,
                                                                            std::uint64_t user_id) override;
    [[nodiscard]] domain::users::Address create(const domain::users::Address& address) override;
    [[nodiscard]] domain::users::Address update(const domain::users::Address& address) override;
    bool remove(std::uint64_t address_id, std::uint64_t user_id) override;

private:
    database::DbClientProvider client_provider_;
};

}
