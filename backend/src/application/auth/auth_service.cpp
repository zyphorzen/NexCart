#include "nexcart/application/auth/auth_service.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/core/error.h"

namespace nexcart::application::auth {
namespace {

constexpr std::size_t minimum_password_length = 8;
constexpr std::size_t maximum_password_length = 128;
constexpr std::size_t maximum_email_length = 254;
constexpr std::size_t maximum_local_part_length = 64;
constexpr std::size_t maximum_full_name_length = 150;
constexpr std::size_t maximum_phone_length = 30;
constexpr std::size_t maximum_refresh_token_length = 512;

std::string trim(std::string_view value) {
    const auto is_space = [](char character) { return std::isspace(static_cast<unsigned char>(character)) != 0; };
    std::size_t start = 0;
    while (start < value.size() && is_space(value[start])) {
        ++start;
    }
    std::size_t end = value.size();
    while (end > start && is_space(value[end - 1U])) {
        --end;
    }
    return std::string{value.substr(start, end - start)};
}

std::string to_lower_ascii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](char character) {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    });
    return value;
}

bool is_ascii_letter(char character) {
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z');
}

bool is_ascii_digit(char character) {
    return character >= '0' && character <= '9';
}

bool is_valid_local_character(char character) {
    return is_ascii_letter(character) || is_ascii_digit(character) ||
           std::string_view{".!#$%&'*+/=?^_`{|}~-"}.find(character) != std::string_view::npos;
}

bool is_valid_domain_character(char character) {
    return is_ascii_letter(character) || is_ascii_digit(character) || character == '-';
}

bool is_valid_domain_label(std::string_view label, bool is_final_label) {
    if (label.empty() || label.size() > 63U || label.front() == '-' || label.back() == '-') {
        return false;
    }
    if (!std::all_of(label.begin(), label.end(), is_valid_domain_character)) {
        return false;
    }
    if (is_final_label) {
        return label.size() >= 2U && std::all_of(label.begin(), label.end(), is_ascii_letter);
    }
    return true;
}

bool is_valid_email(std::string_view email) {
    if (email.empty() || email.size() > maximum_email_length) {
        return false;
    }
    const auto at = email.find('@');
    if (at == std::string_view::npos || at == 0 || at + 1U >= email.size() ||
        email.find('@', at + 1U) != std::string_view::npos) {
        return false;
    }
    const std::string_view local = email.substr(0, at);
    const std::string_view domain = email.substr(at + 1U);
    if (local.size() > maximum_local_part_length || local.front() == '.' || local.back() == '.' ||
        local.find("..") != std::string_view::npos ||
        !std::all_of(local.begin(), local.end(), is_valid_local_character)) {
        return false;
    }
    if (domain.empty() || domain.front() == '.' || domain.back() == '.') {
        return false;
    }

    std::size_t start = 0;
    while (start <= domain.size()) {
        const auto dot = domain.find('.', start);
        const bool is_final = dot == std::string_view::npos;
        const std::string_view label = is_final ? domain.substr(start) : domain.substr(start, dot - start);
        if (!is_valid_domain_label(label, is_final)) {
            return false;
        }
        if (is_final) {
            break;
        }
        start = dot + 1U;
    }
    return true;
}

bool is_valid_phone(std::string_view phone) {
    if (phone.empty() || phone.size() > maximum_phone_length) {
        return false;
    }
    bool has_digit = false;
    for (const char character : phone) {
        if (is_ascii_digit(character)) {
            has_digit = true;
            continue;
        }
        if (character != '+' && character != '-' && character != ' ' && character != '(' && character != ')') {
            return false;
        }
    }
    return has_digit;
}

std::optional<std::string> normalize_phone(const std::optional<std::string>& phone) {
    if (!phone.has_value()) {
        return std::nullopt;
    }
    std::string trimmed = trim(*phone);
    if (trimmed.empty()) {
        return std::nullopt;
    }
    return trimmed;
}

bool is_all_whitespace(std::string_view value) {
    return std::all_of(value.begin(), value.end(),
                       [](char character) { return std::isspace(static_cast<unsigned char>(character)) != 0; });
}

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

    const std::string normalized_email = to_lower_ascii(trim(input.email));
    if (!is_valid_email(normalized_email)) {
        details.push_back({"email", "must be a valid email address"});
    }

    if (input.password.size() < minimum_password_length || input.password.size() > maximum_password_length ||
        is_all_whitespace(input.password)) {
        details.push_back({"password", "must be between 8 and 128 characters"});
    }

    const std::string normalized_full_name = trim(input.full_name);
    if (normalized_full_name.empty() || normalized_full_name.size() > maximum_full_name_length) {
        details.push_back({"full_name", "must be between 1 and 150 characters"});
    }

    const std::optional<std::string> normalized_phone = normalize_phone(input.phone);
    if (normalized_phone.has_value() && !is_valid_phone(*normalized_phone)) {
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
    const std::string normalized_email = to_lower_ascii(trim(input.email));
    if (!is_valid_email(normalized_email)) {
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
