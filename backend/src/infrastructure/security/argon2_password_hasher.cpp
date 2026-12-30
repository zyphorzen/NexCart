#include "nexcart/infrastructure/security/argon2_password_hasher.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <argon2.h>
#include <openssl/rand.h>

#include "nexcart/core/error.h"

namespace nexcart::infrastructure::security {

Argon2PasswordHasher::Argon2PasswordHasher(Argon2Parameters parameters) : parameters_(std::move(parameters)) {
    const bool invalid_parameters =
        parameters_.iterations == 0 || parameters_.parallelism == 0 ||
        parameters_.memory_kib < 8U * parameters_.parallelism || parameters_.salt_length < 8U ||
        parameters_.salt_length > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max()) ||
        parameters_.hash_length < 4U ||
        parameters_.hash_length > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max());
    if (invalid_parameters) {
        throw std::invalid_argument("Invalid Argon2 parameters");
    }
}

std::string Argon2PasswordHasher::hash(std::string_view password) const {
    std::vector<unsigned char> salt(parameters_.salt_length);
    if (RAND_bytes(salt.data(), static_cast<int>(salt.size())) != 1) {
        throw core::AppError(core::ErrorCode::internal_error, "Failed to generate a password salt");
    }

    const auto encoded_length =
        argon2_encodedlen(parameters_.iterations, parameters_.memory_kib, parameters_.parallelism,
                          static_cast<std::uint32_t>(parameters_.salt_length),
                          static_cast<std::uint32_t>(parameters_.hash_length), Argon2_id);
    std::string encoded(encoded_length, '\0');
    const int result = argon2id_hash_encoded(parameters_.iterations, parameters_.memory_kib, parameters_.parallelism,
                                             password.data(), password.size(), salt.data(), salt.size(),
                                             parameters_.hash_length, encoded.data(), encoded.size());
    if (result != ARGON2_OK) {
        throw core::AppError(core::ErrorCode::internal_error, "Failed to hash the password");
    }
    encoded.resize(std::strlen(encoded.c_str()));
    return encoded;
}

bool Argon2PasswordHasher::verify(std::string_view password, std::string_view password_hash) const {
    if (password_hash.empty()) {
        return false;
    }
    const std::string encoded{password_hash};
    return argon2id_verify(encoded.c_str(), password.data(), password.size()) == ARGON2_OK;
}

}
