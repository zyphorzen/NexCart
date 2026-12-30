#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/application/auth/auth_service.h"
#include "nexcart/core/error.h"

namespace {

using nexcart::application::auth::AuthService;
using nexcart::application::auth::LoginInput;
using nexcart::application::auth::RegisterInput;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::auth::AccessTokenClaims;
using nexcart::domain::auth::PasswordHasher;
using nexcart::domain::auth::RefreshTokenRepository;
using nexcart::domain::auth::TokenService;
using nexcart::domain::users::NewUser;
using nexcart::domain::users::User;
using nexcart::domain::users::UserRepository;

class FakeUserRepository final : public UserRepository {
public:
    std::optional<User> find_by_email(std::string_view email) override {
        const auto iterator =
            std::find_if(users.begin(), users.end(), [email](const User& user) { return user.email == email; });
        if (iterator == users.end()) {
            return std::nullopt;
        }
        return *iterator;
    }

    std::optional<User> find_by_id(std::uint64_t user_id) override {
        const auto iterator =
            std::find_if(users.begin(), users.end(), [user_id](const User& user) { return user.id == user_id; });
        if (iterator == users.end()) {
            return std::nullopt;
        }
        return *iterator;
    }

    User create(const NewUser& new_user) override {
        if (find_by_email(new_user.email).has_value()) {
            throw AppError(ErrorCode::conflict, "An account with this email already exists.");
        }
        User user;
        user.id = next_id_++;
        user.role_name = new_user.role_name;
        user.role_id = new_user.role_name == "admin" ? 2U : 1U;
        user.email = new_user.email;
        user.password_hash = new_user.password_hash;
        user.full_name = new_user.full_name;
        user.phone = new_user.phone;
        user.is_active = true;
        user.created_at = "2026-01-01 00:00:00";
        user.updated_at = "2026-01-01 00:00:00";
        users.push_back(user);
        return user;
    }

    nexcart::domain::users::UserListResult list(const nexcart::domain::users::UserListQuery&) override {
        return nexcart::domain::users::UserListResult{users, static_cast<std::uint64_t>(users.size())};
    }

    User update(const User& user) override {
        for (auto& existing : users) {
            if (existing.id == user.id) {
                existing = user;
                return existing;
            }
        }
        throw AppError(ErrorCode::not_found, "User not found.");
    }

    std::vector<User> users;

private:
    std::uint64_t next_id_{1};
};

struct StoredRefreshToken {
    std::uint64_t user_id{0};
    bool revoked{false};
};

class FakeRefreshTokenRepository final : public RefreshTokenRepository {
public:
    void store(std::uint64_t user_id, std::string_view token_hash, std::chrono::seconds) override {
        tokens[std::string{token_hash}] = StoredRefreshToken{user_id, false};
    }

    std::optional<std::uint64_t> rotate_active_token(std::string_view current_token_hash,
                                                     std::string_view replacement_token_hash,
                                                     std::chrono::seconds) override {
        const auto iterator = tokens.find(std::string{current_token_hash});
        if (iterator == tokens.end() || iterator->second.revoked) {
            return std::nullopt;
        }
        iterator->second.revoked = true;
        const std::uint64_t user_id = iterator->second.user_id;
        tokens[std::string{replacement_token_hash}] = StoredRefreshToken{user_id, false};
        return user_id;
    }

    void revoke(std::string_view token_hash, std::uint64_t user_id) override {
        const auto iterator = tokens.find(std::string{token_hash});
        if (iterator != tokens.end() && iterator->second.user_id == user_id) {
            iterator->second.revoked = true;
        }
    }

    std::map<std::string, StoredRefreshToken> tokens;
};

class FakePasswordHasher final : public PasswordHasher {
public:
    std::string hash(std::string_view password) const override {
        return "hashed:" + std::string{password};
    }

    bool verify(std::string_view password, std::string_view password_hash) const override {
        return password_hash == hash(password);
    }
};

class FakeTokenService final : public TokenService {
public:
    std::string create_access_token(std::uint64_t user_id, std::string_view role) const override {
        return "access:" + std::to_string(user_id) + ":" + std::string{role};
    }

    std::optional<AccessTokenClaims> verify_access_token(std::string_view token) const override {
        if (token.rfind("access:", 0) != 0) {
            return std::nullopt;
        }
        const auto first_separator = token.find(':', 7);
        if (first_separator == std::string_view::npos) {
            return std::nullopt;
        }
        const auto second_separator = token.find(':', first_separator + 1);
        if (second_separator == std::string_view::npos) {
            return std::nullopt;
        }
        AccessTokenClaims claims;
        claims.user_id = static_cast<std::uint64_t>(std::stoull(std::string{token.substr(7, first_separator - 7)}));
        claims.role = std::string{token.substr(first_separator + 1, second_separator - first_separator - 1)};
        return claims;
    }

    std::string create_refresh_token() const override {
        return "refresh-" + std::to_string(next_refresh_token_++);
    }

    std::string hash_refresh_token(std::string_view token) const override {
        return "hash:" + std::string{token};
    }

    std::chrono::seconds access_token_ttl() const override {
        return std::chrono::seconds{900};
    }

    std::chrono::seconds refresh_token_ttl() const override {
        return std::chrono::seconds{2592000};
    }

private:
    mutable std::uint64_t next_refresh_token_{1};
};

User make_user(std::uint64_t id, std::string role, std::string email, std::string password, bool active = true) {
    User user;
    user.id = id;
    user.role_id = role == "admin" ? 2U : 1U;
    user.role_name = std::move(role);
    user.email = std::move(email);
    user.password_hash = "hashed:" + password;
    user.full_name = "Existing User";
    user.is_active = active;
    user.created_at = "2026-01-01 00:00:00";
    user.updated_at = "2026-01-01 00:00:00";
    return user;
}

struct AuthServiceFixture {
    FakeUserRepository users;
    FakeRefreshTokenRepository refresh_tokens;
    FakePasswordHasher password_hasher;
    FakeTokenService token_service;
    AuthService service{users, refresh_tokens, password_hasher, token_service};
};

}

TEST(AuthServiceTest, RegisterAccountCreatesCustomerAndIssuesTokens) {
    AuthServiceFixture fixture;

    const auto session = fixture.service.register_account(RegisterInput{
        "  New.User@Example.COM ",
        "password123",
        "  New User  ",
        " +62 812-3456 ",
    });

    EXPECT_EQ(session.user.id, 1U);
    EXPECT_EQ(session.user.role_name, "customer");
    EXPECT_EQ(session.user.email, "new.user@example.com");
    EXPECT_EQ(session.user.full_name, "New User");
    ASSERT_TRUE(session.user.phone.has_value());
    EXPECT_EQ(*session.user.phone, "+62 812-3456");
    EXPECT_EQ(session.user.password_hash, "hashed:password123");
    EXPECT_EQ(session.tokens.token_type, "Bearer");
    EXPECT_EQ(session.tokens.access_token, "access:1:customer");
    EXPECT_EQ(session.tokens.refresh_token, "refresh-1");
    EXPECT_EQ(session.tokens.expires_in, 900);

    ASSERT_EQ(fixture.users.users.size(), 1U);
    ASSERT_TRUE(fixture.refresh_tokens.tokens.contains("hash:refresh-1"));
    EXPECT_EQ(fixture.refresh_tokens.tokens.at("hash:refresh-1").user_id, 1U);
    EXPECT_FALSE(fixture.refresh_tokens.tokens.at("hash:refresh-1").revoked);
}

TEST(AuthServiceTest, RegisterAccountRejectsInvalidInputWithFieldDetails) {
    AuthServiceFixture fixture;

    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.register_account(RegisterInput{"invalid-email", "short", "   ", "not-a-phone"});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 4U);
        EXPECT_EQ(error.details()[0].field, "email");
        EXPECT_EQ(error.details()[1].field, "password");
        EXPECT_EQ(error.details()[2].field, "full_name");
        EXPECT_EQ(error.details()[3].field, "phone");
    }

    EXPECT_TRUE(fixture.users.users.empty());
    EXPECT_TRUE(fixture.refresh_tokens.tokens.empty());
}

TEST(AuthServiceTest, RegisterAccountRejectsDuplicateEmail) {
    AuthServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "customer", "taken@example.com", "password123"));

    try {
        [[maybe_unused]] const auto ignored = fixture.service.register_account(
            RegisterInput{"TAKEN@example.com", "password123", "New User", std::nullopt});
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
        EXPECT_EQ(std::string{error.what()}, "An account with this email already exists.");
    }
}

TEST(AuthServiceTest, LoginReturnsSessionForValidCredentials) {
    AuthServiceFixture fixture;
    fixture.users.users.push_back(make_user(5, "admin", "admin@example.com", "secret-password"));

    const auto session = fixture.service.login(LoginInput{"  ADMIN@Example.com ", "secret-password"});

    EXPECT_EQ(session.user.id, 5U);
    EXPECT_EQ(session.user.role_name, "admin");
    EXPECT_EQ(session.tokens.access_token, "access:5:admin");
    EXPECT_EQ(session.tokens.refresh_token, "refresh-1");
    EXPECT_EQ(session.tokens.expires_in, 900);
    ASSERT_TRUE(fixture.refresh_tokens.tokens.contains("hash:refresh-1"));
    EXPECT_EQ(fixture.refresh_tokens.tokens.at("hash:refresh-1").user_id, 5U);
}

TEST(AuthServiceTest, LoginRejectsUnknownWrongPasswordAndInactiveAccounts) {
    AuthServiceFixture fixture;
    fixture.users.users.push_back(make_user(5, "customer", "active@example.com", "right-password"));
    fixture.users.users.push_back(make_user(6, "customer", "inactive@example.com", "right-password", false));

    const std::vector<LoginInput> invalid_inputs{
        {"missing@example.com", "right-password"},
        {"active@example.com", "wrong-password"},
        {"inactive@example.com", "right-password"},
    };
    for (const auto& input : invalid_inputs) {
        SCOPED_TRACE(input.email);
        try {
            [[maybe_unused]] const auto ignored = fixture.service.login(input);
            FAIL() << "expected unauthorized";
        } catch (const AppError& error) {
            EXPECT_EQ(error.code(), ErrorCode::unauthorized);
            EXPECT_EQ(std::string{error.what()}, "Invalid email or password.");
        }
    }
    EXPECT_TRUE(fixture.refresh_tokens.tokens.empty());
}

TEST(AuthServiceTest, LoginValidatesInputShape) {
    AuthServiceFixture fixture;

    try {
        [[maybe_unused]] const auto ignored = fixture.service.login(LoginInput{"not-an-email", ""});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 2U);
        EXPECT_EQ(error.details()[0].field, "email");
        EXPECT_EQ(error.details()[1].field, "password");
    }
}

TEST(AuthServiceTest, RefreshRotatesTokensAndRevokesOldToken) {
    AuthServiceFixture fixture;
    fixture.users.users.push_back(make_user(5, "customer", "user@example.com", "password123"));
    fixture.refresh_tokens.tokens["hash:refresh-old"] = StoredRefreshToken{5, false};

    const auto tokens = fixture.service.refresh("refresh-old");

    EXPECT_EQ(tokens.access_token, "access:5:customer");
    EXPECT_EQ(tokens.refresh_token, "refresh-1");
    EXPECT_EQ(tokens.expires_in, 900);
    EXPECT_TRUE(fixture.refresh_tokens.tokens.at("hash:refresh-old").revoked);
    ASSERT_TRUE(fixture.refresh_tokens.tokens.contains("hash:refresh-1"));
    EXPECT_FALSE(fixture.refresh_tokens.tokens.at("hash:refresh-1").revoked);

    try {
        [[maybe_unused]] const auto ignored = fixture.service.refresh("refresh-old");
        FAIL() << "expected reused token to be rejected";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::unauthorized);
    }
}

TEST(AuthServiceTest, RefreshRejectsUnknownOrInactiveUsers) {
    AuthServiceFixture fixture;
    fixture.users.users.push_back(make_user(6, "customer", "inactive@example.com", "password123", false));
    fixture.refresh_tokens.tokens["hash:refresh-inactive"] = StoredRefreshToken{6, false};

    try {
        [[maybe_unused]] const auto ignored = fixture.service.refresh("unknown-token");
        FAIL() << "expected unknown token rejection";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::unauthorized);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.refresh("refresh-inactive");
        FAIL() << "expected inactive user rejection";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::unauthorized);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.refresh("");
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "refresh_token");
    }
}

TEST(AuthServiceTest, LogoutRevokesOnlyOwnedRefreshTokens) {
    AuthServiceFixture fixture;
    fixture.refresh_tokens.tokens["hash:owned-token"] = StoredRefreshToken{5, false};
    fixture.refresh_tokens.tokens["hash:other-token"] = StoredRefreshToken{9, false};

    fixture.service.logout(5, "owned-token");
    fixture.service.logout(5, "other-token");
    fixture.service.logout(5, "missing-token");

    EXPECT_TRUE(fixture.refresh_tokens.tokens.at("hash:owned-token").revoked);
    EXPECT_FALSE(fixture.refresh_tokens.tokens.at("hash:other-token").revoked);
}

TEST(AuthServiceTest, CurrentUserReturnsActiveUserAndRejectsUnavailableAccounts) {
    AuthServiceFixture fixture;
    fixture.users.users.push_back(make_user(5, "customer", "active@example.com", "password123"));
    fixture.users.users.push_back(make_user(6, "customer", "inactive@example.com", "password123", false));

    const auto user = fixture.service.current_user(5);
    EXPECT_EQ(user.id, 5U);
    EXPECT_EQ(user.email, "active@example.com");

    for (const std::uint64_t user_id : {6U, 404U}) {
        SCOPED_TRACE(user_id);
        try {
            [[maybe_unused]] const auto ignored = fixture.service.current_user(user_id);
            FAIL() << "expected unauthorized";
        } catch (const AppError& error) {
            EXPECT_EQ(error.code(), ErrorCode::unauthorized);
        }
    }
}
