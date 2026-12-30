#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace nexcart::domain::categories {

struct Category {
    std::uint64_t id{0};
    std::optional<std::uint64_t> parent_id;
    std::string name;
    std::string slug;
    std::optional<std::string> description;
    bool is_active{true};
    std::string created_at;
    std::string updated_at;
};

}
