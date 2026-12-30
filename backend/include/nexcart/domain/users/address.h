#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace nexcart::domain::users {

struct Address {
    std::uint64_t id{0};
    std::uint64_t user_id{0};
    std::string label{"Home"};
    std::string recipient_name;
    std::string phone;
    std::string address_line_1;
    std::optional<std::string> address_line_2;
    std::string city;
    std::optional<std::string> state;
    std::string postal_code;
    std::string country_code;
    bool is_default{false};
    std::string created_at;
    std::string updated_at;
};

}
