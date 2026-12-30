#include "nexcart/infrastructure/security/jwt_token_service.h"

#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <json/json.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include "nexcart/core/error.h"

namespace nexcart::infrastructure::security {
namespace {

constexpr std::string_view token_issuer = "nexcart";
constexpr std::size_t refresh_token_bytes = 32;
constexpr std::size_t jti_bytes = 16;
constexpr std::size_t maximum_token_length = 4096;
constexpr std::int64_t allowed_clock_skew_seconds = 60;

std::string base64url_encode(std::string_view input) {
    static constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string output;
    output.reserve(((input.size() + 2U) / 3U) * 4U);

    std::size_t index = 0;
    while (index + 3U <= input.size()) {
        const auto byte0 = static_cast<std::uint32_t>(static_cast<unsigned char>(input[index]));
        const auto byte1 = static_cast<std::uint32_t>(static_cast<unsigned char>(input[index + 1U]));
        const auto byte2 = static_cast<std::uint32_t>(static_cast<unsigned char>(input[index + 2U]));
        const std::uint32_t block = (byte0 << 16U) | (byte1 << 8U) | byte2;
        output.push_back(alphabet[(block >> 18U) & 0x3FU]);
        output.push_back(alphabet[(block >> 12U) & 0x3FU]);
        output.push_back(alphabet[(block >> 6U) & 0x3FU]);
        output.push_back(alphabet[block & 0x3FU]);
        index += 3U;
    }

    const std::size_t remaining = input.size() - index;
    if (remaining == 1U) {
        const auto byte0 = static_cast<std::uint32_t>(static_cast<unsigned char>(input[index]));
        const std::uint32_t block = byte0 << 16U;
        output.push_back(alphabet[(block >> 18U) & 0x3FU]);
        output.push_back(alphabet[(block >> 12U) & 0x3FU]);
    } else if (remaining == 2U) {
        const auto byte0 = static_cast<std::uint32_t>(static_cast<unsigned char>(input[index]));
        const auto byte1 = static_cast<std::uint32_t>(static_cast<unsigned char>(input[index + 1U]));
        const std::uint32_t block = (byte0 << 16U) | (byte1 << 8U);
        output.push_back(alphabet[(block >> 18U) & 0x3FU]);
        output.push_back(alphabet[(block >> 12U) & 0x3FU]);
        output.push_back(alphabet[(block >> 6U) & 0x3FU]);
    }
    return output;
}

std::optional<std::string> base64url_decode(std::string_view input) {
    if (input.empty()) {
        return std::string{};
    }
    if (input.size() % 4U == 1U) {
        return std::nullopt;
    }

    const auto decode_character = [](char character) -> int {
        if (character >= 'A' && character <= 'Z') {
            return character - 'A';
        }
        if (character >= 'a' && character <= 'z') {
            return character - 'a' + 26;
        }
        if (character >= '0' && character <= '9') {
            return character - '0' + 52;
        }
        if (character == '-') {
            return 62;
        }
        if (character == '_') {
            return 63;
        }
        return -1;
    };

    std::string output;
    output.reserve((input.size() * 3U) / 4U);
    std::uint32_t buffer = 0;
    int bits = 0;
    for (const char character : input) {
        const int value = decode_character(character);
        if (value < 0) {
            return std::nullopt;
        }
        buffer = (buffer << 6U) | static_cast<std::uint32_t>(value);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            output.push_back(static_cast<char>((buffer >> static_cast<std::uint32_t>(bits)) & 0xFFU));
        }
    }
    if (bits > 0) {
        const std::uint32_t mask = (1U << static_cast<std::uint32_t>(bits)) - 1U;
        if ((buffer & mask) != 0U) {
            return std::nullopt;
        }
    }
    return output;
}

std::string to_hex(std::string_view bytes) {
    static constexpr char hexadecimal_digits[] = "0123456789abcdef";
    std::string output;
    output.reserve(bytes.size() * 2U);
    for (const char character : bytes) {
        const auto value = static_cast<unsigned char>(character);
        output.push_back(hexadecimal_digits[(value >> 4U) & 0x0FU]);
        output.push_back(hexadecimal_digits[value & 0x0FU]);
    }
    return output;
}

std::optional<std::string> hmac_sha256(std::string_view key, std::string_view data) {
    using PkeyPtr = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
    PkeyPtr pkey(EVP_PKEY_new_raw_private_key(EVP_PKEY_HMAC, nullptr,
                                              reinterpret_cast<const unsigned char*>(key.data()), key.size()),
                 &EVP_PKEY_free);
    if (pkey == nullptr) {
        return std::nullopt;
    }

    using ContextPtr = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;
    ContextPtr context(EVP_MD_CTX_new(), &EVP_MD_CTX_free);
    if (context == nullptr) {
        return std::nullopt;
    }
    if (EVP_DigestSignInit(context.get(), nullptr, EVP_sha256(), nullptr, pkey.get()) != 1) {
        return std::nullopt;
    }
    if (EVP_DigestSignUpdate(context.get(), data.data(), data.size()) != 1) {
        return std::nullopt;
    }

    std::size_t signature_length = 0;
    if (EVP_DigestSignFinal(context.get(), nullptr, &signature_length) != 1) {
        return std::nullopt;
    }
    std::string signature(signature_length, '\0');
    if (EVP_DigestSignFinal(context.get(), reinterpret_cast<unsigned char*>(signature.data()), &signature_length) !=
        1) {
        return std::nullopt;
    }
    signature.resize(signature_length);
    return signature;
}

std::string sha256_hex(std::string_view data) {
    unsigned char digest[EVP_MAX_MD_SIZE] = {};
    unsigned int digest_length = 0;
    if (EVP_Digest(data.data(), data.size(), digest, &digest_length, EVP_sha256(), nullptr) != 1) {
        throw core::AppError(core::ErrorCode::internal_error, "Failed to hash the refresh token");
    }
    return to_hex(std::string_view{reinterpret_cast<const char*>(digest), digest_length});
}

std::string random_bytes(std::size_t count) {
    std::string bytes(count, '\0');
    if (RAND_bytes(reinterpret_cast<unsigned char*>(bytes.data()), static_cast<int>(count)) != 1) {
        throw core::AppError(core::ErrorCode::internal_error, "Failed to generate secure random bytes");
    }
    return bytes;
}

std::string serialize_json(const Json::Value& value) {
    Json::StreamWriterBuilder builder;
    builder["indentation"] = "";
    builder["commentStyle"] = "None";
    std::string serialized = Json::writeString(builder, value);
    while (!serialized.empty() && (serialized.back() == '\n' || serialized.back() == '\r')) {
        serialized.pop_back();
    }
    return serialized;
}

std::optional<Json::Value> parse_json(std::string_view text) {
    Json::CharReaderBuilder builder;
    std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
    Json::Value value;
    std::string errors;
    if (reader == nullptr || !reader->parse(text.data(), text.data() + text.size(), &value, &errors)) {
        return std::nullopt;
    }
    return value;
}

std::optional<std::int64_t> read_integer(const Json::Value& value) {
    if (value.isInt64()) {
        return value.asInt64();
    }
    if (value.isUInt64() && value.asUInt64() <= static_cast<Json::UInt64>(std::numeric_limits<std::int64_t>::max())) {
        return static_cast<std::int64_t>(value.asUInt64());
    }
    return std::nullopt;
}

std::optional<std::uint64_t> parse_user_id(std::string_view text) {
    if (text.empty()) {
        return std::nullopt;
    }
    std::uint64_t user_id = 0;
    const auto [ptr, error] = std::from_chars(text.data(), text.data() + text.size(), user_id);
    if (error != std::errc{} || ptr != text.data() + text.size()) {
        return std::nullopt;
    }
    return user_id;
}

std::int64_t current_unix_seconds() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch())
        .count();
}

}

JwtTokenService::JwtTokenService(std::string secret, std::chrono::seconds access_token_ttl,
                                 std::chrono::seconds refresh_token_ttl)
    : secret_(std::move(secret)), access_token_ttl_(access_token_ttl), refresh_token_ttl_(refresh_token_ttl) {
    if (secret_.empty()) {
        throw std::invalid_argument("JWT secret must not be empty");
    }
}

std::string JwtTokenService::create_access_token(std::uint64_t user_id, std::string_view role) const {
    Json::Value header{Json::objectValue};
    header["alg"] = "HS256";
    header["typ"] = "JWT";

    const std::int64_t issued_at = current_unix_seconds();
    const std::int64_t expires_at = issued_at + static_cast<std::int64_t>(access_token_ttl_.count());
    Json::Value payload{Json::objectValue};
    payload["iss"] = std::string{token_issuer};
    payload["sub"] = std::to_string(user_id);
    payload["role"] = std::string{role};
    payload["iat"] = issued_at;
    payload["exp"] = expires_at;
    payload["jti"] = to_hex(random_bytes(jti_bytes));

    const std::string encoded_header = base64url_encode(serialize_json(header));
    const std::string encoded_payload = base64url_encode(serialize_json(payload));
    const std::string signing_input = encoded_header + "." + encoded_payload;
    const auto signature = hmac_sha256(secret_, signing_input);
    if (!signature.has_value()) {
        throw core::AppError(core::ErrorCode::internal_error, "Failed to sign the access token");
    }
    return signing_input + "." + base64url_encode(*signature);
}

std::optional<domain::auth::AccessTokenClaims> JwtTokenService::verify_access_token(std::string_view token) const {
    if (token.empty() || token.size() > maximum_token_length) {
        return std::nullopt;
    }

    const auto first_dot = token.find('.');
    if (first_dot == std::string_view::npos) {
        return std::nullopt;
    }
    const auto second_dot = token.find('.', first_dot + 1U);
    if (second_dot == std::string_view::npos || token.find('.', second_dot + 1U) != std::string_view::npos) {
        return std::nullopt;
    }

    const std::string_view encoded_header = token.substr(0, first_dot);
    const std::string_view encoded_payload = token.substr(first_dot + 1U, second_dot - first_dot - 1U);
    const std::string_view encoded_signature = token.substr(second_dot + 1U);
    if (encoded_header.empty() || encoded_payload.empty() || encoded_signature.empty()) {
        return std::nullopt;
    }

    const auto decoded_header = base64url_decode(encoded_header);
    const auto decoded_signature = base64url_decode(encoded_signature);
    if (!decoded_header.has_value() || !decoded_signature.has_value()) {
        return std::nullopt;
    }
    const auto header = parse_json(*decoded_header);
    if (!header.has_value() || !header->isObject() || (*header)["alg"].asString() != "HS256" ||
        (*header)["typ"].asString() != "JWT") {
        return std::nullopt;
    }

    const std::string_view signing_input = token.substr(0, second_dot);
    const auto expected_signature = hmac_sha256(secret_, signing_input);
    if (!expected_signature.has_value() || expected_signature->size() != decoded_signature->size() ||
        CRYPTO_memcmp(expected_signature->data(), decoded_signature->data(), expected_signature->size()) != 0) {
        return std::nullopt;
    }

    const auto decoded_payload = base64url_decode(encoded_payload);
    if (!decoded_payload.has_value()) {
        return std::nullopt;
    }
    const auto payload = parse_json(*decoded_payload);
    if (!payload.has_value() || !payload->isObject()) {
        return std::nullopt;
    }
    if ((*payload)["iss"].asString() != token_issuer) {
        return std::nullopt;
    }
    if (!(*payload)["sub"].isString() || !(*payload)["role"].isString()) {
        return std::nullopt;
    }

    const auto user_id = parse_user_id((*payload)["sub"].asString());
    const std::string role = (*payload)["role"].asString();
    if (!user_id.has_value() || *user_id == 0 || role.empty()) {
        return std::nullopt;
    }

    const auto issued_at = read_integer((*payload)["iat"]);
    const auto expires_at = read_integer((*payload)["exp"]);
    if (!issued_at.has_value() || !expires_at.has_value()) {
        return std::nullopt;
    }
    const std::int64_t now = current_unix_seconds();
    if (*expires_at <= now) {
        return std::nullopt;
    }
    if (*issued_at > now + allowed_clock_skew_seconds || *issued_at > *expires_at) {
        return std::nullopt;
    }

    return domain::auth::AccessTokenClaims{*user_id, role};
}

std::string JwtTokenService::create_refresh_token() const {
    return base64url_encode(random_bytes(refresh_token_bytes));
}

std::string JwtTokenService::hash_refresh_token(std::string_view token) const {
    return sha256_hex(token);
}

std::chrono::seconds JwtTokenService::access_token_ttl() const {
    return access_token_ttl_;
}

std::chrono::seconds JwtTokenService::refresh_token_ttl() const {
    return refresh_token_ttl_;
}

}
