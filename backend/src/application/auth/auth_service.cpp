#include "nexcart/application/auth/auth_service.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/core/error.h"
#include "nexcart/core/validation.h"

namespace nexcart::application::auth {
namespace {

constexpr std::size_t minimum_password_length = 8;
constexpr std::size_t maximum_password_length = 128;
constexpr std::size_t maximum_full_name_length = 150;
constexpr std::size_t maximum_refresh_token_length = 512;

void validate_refresh_token(std::string_view refresh_token) {
    if (refresh_token.empty() || refresh_token.size() > maximum_refresh_token_length) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"refresh_token", "must not be empty"}});
    }
}

}

AuthService::AuthService(domain::users::UserRepository& users, domain::auth::RefreshTokenRepository& refresh_tokens,
                         const domain::auth::PasswordHasher& password_hasher,
                         const domain::auth::TokenService& token_service)
    : users_(users), refresh_tokens_(refresh_tokens), password_hasher_(password_hasher), token_service_(token_service) {
}

AuthSession AuthService::register_account(const RegisterInput& input) {
    std::vector<core::ErrorDetail> details;

    const std::string normalized_email = core::to_lower_ascii(core::trim(input.email));
    if (!core::is_valid_email(normalized_email)) {
        details.push_back({"email", "must be a valid email address"});
    }

    if (input.password.size() < minimum_password_length || input.password.size() > maximum_password_length ||
        core::is_all_whitespace(input.password)) {
        details.push_back({"password", "must be between 8 and 128 characters"});
    }

    const std::string normalized_full_name = core::trim(input.full_name);
    if (normalized_full_name.empty() || normalized_full_name.size() > maximum_full_name_length) {
        details.push_back({"full_name", "must be between 1 and 150 characters"});
    }

    const std::optional<std::string> normalized_phone = core::normalize_optional_text(input.phone);
    if (normalized_phone.has_value() && !core::is_valid_phone(*normalized_phone)) {
        details.push_back({"phone", "must be a valid phone number with at most 30 characters"});
    }

    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }

    const domain::users::NewUser new_user{"customer", normalized_email, password_hasher_.hash(input.password),
                                          normalized_full_name, normalized_phone};
    domain::users::User created = users_.create(new_user);
    auto tokens = issue_tokens(created);
    return AuthSession{std::move(created), std::move(tokens)};
}

AuthSession AuthService::login(const LoginInput& input) {
    std::vector<core::ErrorDetail> details;
    const std::string normalized_email = core::to_lower_ascii(core::trim(input.email));
    if (!core::is_valid_email(normalized_email)) {
        details.push_back({"email", "must be a valid email address"});
    }
    if (input.password.empty()) {
        details.push_back({"password", "must not be empty"});
    }
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }

    const auto user = users_.find_by_email(normalized_email);
    const bool password_matches = user.has_value() && password_hasher_.verify(input.password, user->password_hash);
    if (!user.has_value() || !password_matches || !user->is_active) {
        throw core::AppError(core::ErrorCode::unauthorized, "Invalid email or password.");
    }
    return AuthSession{*user, issue_tokens(*user)};
}

AuthTokens AuthService::refresh(std::string_view refresh_token) {
    validate_refresh_token(refresh_token);

    const std::string replacement_token = token_service_.create_refresh_token();
    const auto user_id = refresh_tokens_.rotate_active_token(token_service_.hash_refresh_token(refresh_token),
                                                             token_service_.hash_refresh_token(replacement_token),
                                                             token_service_.refresh_token_ttl());
    if (!user_id.has_value()) {
        throw core::AppError(core::ErrorCode::unauthorized, "The refresh token is invalid or expired.");
    }

    const auto user = users_.find_by_id(*user_id);
    if (!user.has_value() || !user->is_active) {
        throw core::AppError(core::ErrorCode::unauthorized, "The refresh token is invalid or expired.");
    }

    AuthTokens tokens;
    tokens.access_token = token_service_.create_access_token(user->id, user->role_name);
    tokens.refresh_token = replacement_token;
    tokens.expires_in = static_cast<std::int64_t>(token_service_.access_token_ttl().count());
    return tokens;
}

void AuthService::logout(std::uint64_t user_id, std::string_view refresh_token) {
    validate_refresh_token(refresh_token);
    refresh_tokens_.revoke(token_service_.hash_refresh_token(refresh_token), user_id);
}

domain::users::User AuthService::current_user(std::uint64_t user_id) {
    const auto user = users_.find_by_id(user_id);
    if (!user.has_value() || !user->is_active) {
        throw core::AppError(core::ErrorCode::unauthorized);
    }
    return *user;
}

AuthTokens AuthService::issue_tokens(const domain::users::User& user) {
    AuthTokens tokens;
    tokens.access_token = token_service_.create_access_token(user.id, user.role_name);
    tokens.refresh_token = token_service_.create_refresh_token();
    tokens.expires_in = static_cast<std::int64_t>(token_service_.access_token_ttl().count());
    refresh_tokens_.store(user.id, token_service_.hash_refresh_token(tokens.refresh_token),
                          token_service_.refresh_token_ttl());
    return tokens;
}

}
