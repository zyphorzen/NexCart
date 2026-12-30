#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "nexcart/domain/auth/password_hasher.h"
#include "nexcart/domain/auth/refresh_token_repository.h"
#include "nexcart/domain/auth/token_service.h"
#include "nexcart/domain/users/user.h"
#include "nexcart/domain/users/user_repository.h"

namespace nexcart::application::auth {

struct RegisterInput {
    std::string email;
    std::string password;
    std::string full_name;
    std::optional<std::string> phone;
};

struct LoginInput {
    std::string email;
    std::string password;
};

struct AuthTokens {
    std::string token_type{"Bearer"};
    std::string access_token;
    std::string refresh_token;
    std::int64_t expires_in{0};
};

struct AuthSession {
    domain::users::User user;
    AuthTokens tokens;
};

class AuthService {
public:
    AuthService(domain::users::UserRepository& users, domain::auth::RefreshTokenRepository& refresh_tokens,
                const domain::auth::PasswordHasher& password_hasher, const domain::auth::TokenService& token_service);

    [[nodiscard]] AuthSession register_account(const RegisterInput& input);
    [[nodiscard]] AuthSession login(const LoginInput& input);
    [[nodiscard]] AuthTokens refresh(std::string_view refresh_token);
    void logout(std::uint64_t user_id, std::string_view refresh_token);
    [[nodiscard]] domain::users::User current_user(std::uint64_t user_id);

private:
    [[nodiscard]] AuthTokens issue_tokens(const domain::users::User& user);

    domain::users::UserRepository& users_;
    domain::auth::RefreshTokenRepository& refresh_tokens_;
    const domain::auth::PasswordHasher& password_hasher_;
    const domain::auth::TokenService& token_service_;
};

}
