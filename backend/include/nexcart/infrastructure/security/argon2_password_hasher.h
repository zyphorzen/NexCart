#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "nexcart/domain/auth/password_hasher.h"

namespace nexcart::infrastructure::security {

struct Argon2Parameters {
    std::uint32_t iterations{2};
    std::uint32_t memory_kib{19456};
    std::uint32_t parallelism{1};
    std::size_t salt_length{16};
    std::size_t hash_length{32};
};

class Argon2PasswordHasher final : public domain::auth::PasswordHasher {
public:
    explicit Argon2PasswordHasher(Argon2Parameters parameters = {});

    [[nodiscard]] std::string hash(std::string_view password) const override;
    [[nodiscard]] bool verify(std::string_view password, std::string_view password_hash) const override;

private:
    Argon2Parameters parameters_;
};

}
