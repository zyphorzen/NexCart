#pragma once

#include <string>
#include <string_view>

namespace nexcart::domain::auth {

class PasswordHasher {
public:
    virtual ~PasswordHasher() = default;

    [[nodiscard]] virtual std::string hash(std::string_view password) const = 0;
    [[nodiscard]] virtual bool verify(std::string_view password, std::string_view password_hash) const = 0;
};

}
