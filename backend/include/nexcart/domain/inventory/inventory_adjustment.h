#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace nexcart::domain::inventory {

struct InventoryAdjustment {
    std::uint64_t id{0};
    std::uint64_t product_id{0};
    std::int64_t delta{0};
    std::uint32_t quantity_before{0};
    std::uint32_t quantity_after{0};
    std::optional<std::string> reason;
    std::string created_at;
};

}
