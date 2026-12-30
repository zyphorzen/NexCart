#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

#include "nexcart/infrastructure/security/jwt_token_service.h"

namespace {

using nexcart::infrastructure::security::JwtTokenService;

constexpr const char* test_secret = "test-jwt-secret-with-at-least-32-characters";

bool is_hex_string(std::string_view value) {
    if (value.size() != 64U) {
        return false;
    }
    for (const char character : value) {
        const bool valid = (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
        if (!valid) {
            return false;
        }
    }
    return true;
}

bool is_base64url_string(std::string_view value) {
    for (const char character : value) {
        const bool valid = (character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
                           (character >= '0' && character <= '9') || character == '-' || character == '_';
        if (!valid) {
            return false;
        }
    }
    return true;
}

}

TEST(JwtTokenServiceTest, CreatesAndVerifiesAccessTokens) {
    const JwtTokenService service{test_secret, std::chrono::seconds{900}, std::chrono::seconds{2592000}};

    const std::string token = service.create_access_token(42, "customer");
    const auto claims = service.verify_access_token(token);

    ASSERT_TRUE(claims.has_value());
    EXPECT_EQ(claims->user_id, 42U);
    EXPECT_EQ(claims->role, "customer");
    EXPECT_EQ(service.access_token_ttl(), std::chrono::seconds{900});
    EXPECT_EQ(service.refresh_token_ttl(), std::chrono::seconds{2592000});
}

TEST(JwtTokenServiceTest, RejectsTokensSignedWithAnotherSecret) {
    const JwtTokenService issuer{test_secret, std::chrono::seconds{900}, std::chrono::seconds{2592000}};
    const JwtTokenService verifier{"another-jwt-secret-with-at-least-32-characters", std::chrono::seconds{900},
                                   std::chrono::seconds{2592000}};

    const std::string token = issuer.create_access_token(7, "admin");

    EXPECT_FALSE(verifier.verify_access_token(token).has_value());
}

TEST(JwtTokenServiceTest, RejectsTamperedTokens) {
    const JwtTokenService service{test_secret, std::chrono::seconds{900}, std::chrono::seconds{2592000}};

    std::string token = service.create_access_token(9, "customer");
    token[token.size() / 2U] = token[token.size() / 2U] == 'a' ? 'b' : 'a';

    EXPECT_FALSE(service.verify_access_token(token).has_value());
}

TEST(JwtTokenServiceTest, RejectsMalformedTokens) {
    const JwtTokenService service{test_secret, std::chrono::seconds{900}, std::chrono::seconds{2592000}};

    EXPECT_FALSE(service.verify_access_token("").has_value());
    EXPECT_FALSE(service.verify_access_token("not-a-token").has_value());
    EXPECT_FALSE(service.verify_access_token("a.b").has_value());
    EXPECT_FALSE(service.verify_access_token("a.b.c.d").has_value());
    EXPECT_FALSE(service.verify_access_token("!!!.@@@.###").has_value());
    EXPECT_FALSE(service.verify_access_token("a.b.").has_value());
}

TEST(JwtTokenServiceTest, RejectsExpiredAccessTokens) {
    const JwtTokenService service{test_secret, std::chrono::seconds{0}, std::chrono::seconds{2592000}};

    const std::string token = service.create_access_token(11, "customer");

    EXPECT_FALSE(service.verify_access_token(token).has_value());
}

TEST(JwtTokenServiceTest, GeneratesOpaqueRefreshTokensAndStableHashes) {
    const JwtTokenService service{test_secret, std::chrono::seconds{900}, std::chrono::seconds{2592000}};

    const std::string first = service.create_refresh_token();
    const std::string second = service.create_refresh_token();

    EXPECT_EQ(first.size(), 43U);
    EXPECT_TRUE(is_base64url_string(first));
    EXPECT_NE(first, second);

    const std::string first_hash = service.hash_refresh_token(first);
    EXPECT_TRUE(is_hex_string(first_hash));
    EXPECT_EQ(first_hash, service.hash_refresh_token(first));
    EXPECT_NE(first_hash, service.hash_refresh_token(second));
    EXPECT_NE(first_hash, first);
}

TEST(JwtTokenServiceTest, RejectsEmptySecret) {
    EXPECT_THROW(JwtTokenService("", std::chrono::seconds{900}, std::chrono::seconds{2592000}), std::invalid_argument);
}
