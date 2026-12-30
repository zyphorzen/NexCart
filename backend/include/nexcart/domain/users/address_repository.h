#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "nexcart/domain/users/address.h"

namespace nexcart::domain::users {

class AddressRepository {
public:
    virtual ~AddressRepository() = default;

    [[nodiscard]] virtual std::vector<Address> list_by_user(std::uint64_t user_id) = 0;
    [[nodiscard]] virtual std::optional<Address> find_by_id_for_user(std::uint64_t address_id,
                                                                     std::uint64_t user_id) = 0;
    [[nodiscard]] virtual Address create(const Address& address) = 0;
    [[nodiscard]] virtual Address update(const Address& address) = 0;
    virtual bool remove(std::uint64_t address_id, std::uint64_t user_id) = 0;
};

}
