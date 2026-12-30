#pragma once

#include <cstdint>

namespace nexcart::domain::inventory {

class InventoryProvisioner {
public:
    virtual ~InventoryProvisioner() = default;

    virtual void provision_for_product(std::uint64_t product_id) = 0;
};

}
