#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/application/users/user_service.h"
#include "nexcart/core/error.h"

namespace {

using nexcart::application::authorization::AuthorizationService;
using nexcart::application::users::AdminUpdateUserInput;
using nexcart::application::users::CreateAddressInput;
using nexcart::application::users::UpdateAddressInput;
using nexcart::application::users::UpdateProfileInput;
using nexcart::application::users::UserService;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::users::Address;
using nexcart::domain::users::AddressRepository;
using nexcart::domain::users::NewUser;
using nexcart::domain::users::User;
using nexcart::domain::users::UserListQuery;
using nexcart::domain::users::UserListResult;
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

    UserListResult list(const UserListQuery& query) override {
        last_list_query = query;
        return UserListResult{users, static_cast<std::uint64_t>(users.size())};
    }

    User update(const User& user) override {
        for (const auto& other : users) {
            if (other.id != user.id && other.email == user.email) {
                throw AppError(ErrorCode::conflict, "An account with this email already exists.");
            }
        }
        for (auto& existing : users) {
            if (existing.id == user.id) {
                existing = user;
                existing.updated_at = "2026-01-02 00:00:00";
                return existing;
            }
        }
        throw AppError(ErrorCode::not_found, "User not found.");
    }

    std::vector<User> users;
    std::optional<UserListQuery> last_list_query;

private:
    std::uint64_t next_id_{1};
};

class FakeAddressRepository final : public AddressRepository {
public:
    std::vector<Address> list_by_user(std::uint64_t user_id) override {
        std::vector<Address> result;
        for (const auto& address : addresses) {
            if (address.user_id == user_id) {
                result.push_back(address);
            }
        }
        std::sort(result.begin(), result.end(), [](const Address& left, const Address& right) {
            if (left.is_default != right.is_default) {
                return left.is_default;
            }
            return left.id < right.id;
        });
        return result;
    }

    std::optional<Address> find_by_id_for_user(std::uint64_t address_id, std::uint64_t user_id) override {
        const auto iterator =
            std::find_if(addresses.begin(), addresses.end(), [address_id, user_id](const Address& address) {
                return address.id == address_id && address.user_id == user_id;
            });
        if (iterator == addresses.end()) {
            return std::nullopt;
        }
        return *iterator;
    }

    Address create(const Address& address) override {
        const bool has_existing = std::any_of(addresses.begin(), addresses.end(), [&address](const Address& existing) {
            return existing.user_id == address.user_id;
        });
        const bool make_default = address.is_default || !has_existing;
        if (make_default) {
            clear_default(address.user_id);
        }
        Address created = address;
        created.id = next_id_++;
        created.is_default = make_default;
        created.created_at = "2026-01-01 00:00:00";
        created.updated_at = "2026-01-01 00:00:00";
        addresses.push_back(created);
        return created;
    }

    Address update(const Address& address) override {
        const auto iterator = std::find_if(addresses.begin(), addresses.end(), [&address](const Address& existing) {
            return existing.id == address.id && existing.user_id == address.user_id;
        });
        if (iterator == addresses.end()) {
            throw AppError(ErrorCode::not_found, "Address not found.");
        }
        const bool was_default = iterator->is_default;
        bool final_default = address.is_default;
        if (final_default) {
            clear_default(address.user_id);
        } else if (was_default) {
            const auto replacement =
                std::find_if(addresses.begin(), addresses.end(), [&address](const Address& existing) {
                    return existing.user_id == address.user_id && existing.id != address.id;
                });
            if (replacement == addresses.end()) {
                final_default = true;
            } else {
                replacement->is_default = true;
            }
        }
        Address updated = address;
        updated.is_default = final_default;
        updated.created_at = iterator->created_at;
        updated.updated_at = "2026-01-02 00:00:00";
        *iterator = updated;
        return updated;
    }

    bool remove(std::uint64_t address_id, std::uint64_t user_id) override {
        const auto iterator =
            std::find_if(addresses.begin(), addresses.end(), [address_id, user_id](const Address& address) {
                return address.id == address_id && address.user_id == user_id;
            });
        if (iterator == addresses.end()) {
            return false;
        }
        const bool was_default = iterator->is_default;
        addresses.erase(iterator);
        if (was_default) {
            const auto replacement =
                std::find_if(addresses.begin(), addresses.end(),
                             [user_id](const Address& address) { return address.user_id == user_id; });
            if (replacement != addresses.end()) {
                replacement->is_default = true;
            }
        }
        return true;
    }

    std::vector<Address> addresses;

private:
    void clear_default(std::uint64_t user_id) {
        for (auto& address : addresses) {
            if (address.user_id == user_id) {
                address.is_default = false;
            }
        }
    }

    std::uint64_t next_id_{1};
};

User make_user(std::uint64_t id, std::string role, std::string email, bool active = true) {
    User user;
    user.id = id;
    user.role_id = role == "admin" ? 2U : 1U;
    user.role_name = std::move(role);
    user.email = std::move(email);
    user.password_hash = "hashed-password";
    user.full_name = "Existing User";
    user.phone = "+62 812-0000";
    user.is_active = active;
    user.created_at = "2026-01-01 00:00:00";
    user.updated_at = "2026-01-01 00:00:00";
    return user;
}

CreateAddressInput valid_address_input() {
    CreateAddressInput input;
    input.label = " Home ";
    input.recipient_name = " Recipient Name ";
    input.phone = " +62 812-3456 ";
    input.address_line_1 = " Jalan Satu ";
    input.address_line_2 = " Blok A ";
    input.city = " Jakarta ";
    input.state = " DKI ";
    input.postal_code = " 12345 ";
    input.country_code = " id ";
    return input;
}

struct UserServiceFixture {
    FakeUserRepository users;
    FakeAddressRepository addresses;
    AuthorizationService authorization;
    UserService service{users, addresses, authorization};
};

}

TEST(UserServiceTest, GetProfileRequiresCustomerPermissionAndActiveAccount) {
    UserServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "customer", "active@example.com"));
    fixture.users.users.push_back(make_user(2, "customer", "inactive@example.com", false));

    const auto profile = fixture.service.get_profile(1, "customer");
    EXPECT_EQ(profile.id, 1U);
    EXPECT_EQ(profile.email, "active@example.com");

    for (const auto& request :
         std::vector<std::pair<std::uint64_t, std::string_view>>{{1, "admin"}, {2, "customer"}, {404, "customer"}}) {
        SCOPED_TRACE(std::to_string(request.first) + ":" + std::string{request.second});
        try {
            [[maybe_unused]] const auto ignored = fixture.service.get_profile(request.first, request.second);
            FAIL() << "expected authorization failure";
        } catch (const AppError& error) {
            EXPECT_TRUE(error.code() == ErrorCode::forbidden || error.code() == ErrorCode::unauthorized);
        }
    }
}

TEST(UserServiceTest, UpdateProfileNormalizesFieldsAndClearsPhone) {
    UserServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "customer", "user@example.com"));

    UpdateProfileInput input;
    input.email = " New.Email@Example.COM ";
    input.full_name = " New Name ";
    input.phone = std::optional<std::string>{};
    const auto updated = fixture.service.update_profile(1, "customer", input);

    EXPECT_EQ(updated.email, "new.email@example.com");
    EXPECT_EQ(updated.full_name, "New Name");
    EXPECT_FALSE(updated.phone.has_value());
    ASSERT_TRUE(fixture.users.find_by_id(1).has_value());
    EXPECT_EQ(fixture.users.find_by_id(1)->email, "new.email@example.com");

    UpdateProfileInput phone_input;
    phone_input.phone = std::optional<std::string>{" +62 811-222 "};
    const auto phone_updated = fixture.service.update_profile(1, "customer", phone_input);
    ASSERT_TRUE(phone_updated.phone.has_value());
    EXPECT_EQ(*phone_updated.phone, "+62 811-222");
}

TEST(UserServiceTest, UpdateProfileRejectsEmptyAndInvalidFields) {
    UserServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "customer", "user@example.com"));

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_profile(1, "customer", UpdateProfileInput{});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
    }

    UpdateProfileInput invalid;
    invalid.email = "invalid-email";
    invalid.full_name = "   ";
    invalid.phone = std::optional<std::string>{"not-a-phone"};
    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_profile(1, "customer", invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 3U);
        EXPECT_EQ(error.details()[0].field, "email");
        EXPECT_EQ(error.details()[1].field, "full_name");
        EXPECT_EQ(error.details()[2].field, "phone");
    }
}

TEST(UserServiceTest, UpdateProfilePropagatesDuplicateEmailConflict) {
    UserServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "customer", "first@example.com"));
    fixture.users.users.push_back(make_user(2, "customer", "taken@example.com"));

    UpdateProfileInput input;
    input.email = "TAKEN@example.com";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_profile(1, "customer", input);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }
}

TEST(UserServiceTest, CreateAddressNormalizesFieldsAndAssignsFirstDefault) {
    UserServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "customer", "user@example.com"));

    const auto created = fixture.service.create_address(1, "customer", valid_address_input());

    EXPECT_EQ(created.id, 1U);
    EXPECT_EQ(created.user_id, 1U);
    EXPECT_EQ(created.label, "Home");
    EXPECT_EQ(created.recipient_name, "Recipient Name");
    EXPECT_EQ(created.phone, "+62 812-3456");
    EXPECT_EQ(created.address_line_1, "Jalan Satu");
    ASSERT_TRUE(created.address_line_2.has_value());
    EXPECT_EQ(*created.address_line_2, "Blok A");
    EXPECT_EQ(created.city, "Jakarta");
    ASSERT_TRUE(created.state.has_value());
    EXPECT_EQ(*created.state, "DKI");
    EXPECT_EQ(created.postal_code, "12345");
    EXPECT_EQ(created.country_code, "ID");
    EXPECT_TRUE(created.is_default);
}

TEST(UserServiceTest, CreateAddressValidatesRequiredFields) {
    UserServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "customer", "user@example.com"));

    CreateAddressInput invalid;
    invalid.label = "   ";
    invalid.recipient_name = "";
    invalid.phone = "invalid";
    invalid.address_line_1 = "";
    invalid.city = "";
    invalid.postal_code = "";
    invalid.country_code = "USA";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.create_address(1, "customer", invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 7U);
        EXPECT_EQ(error.details()[0].field, "label");
        EXPECT_EQ(error.details()[1].field, "recipient_name");
        EXPECT_EQ(error.details()[2].field, "phone");
        EXPECT_EQ(error.details()[3].field, "address_line_1");
        EXPECT_EQ(error.details()[4].field, "city");
        EXPECT_EQ(error.details()[5].field, "postal_code");
        EXPECT_EQ(error.details()[6].field, "country_code");
    }
}

TEST(UserServiceTest, AddressCrudEnforcesOwnershipAndDefaultTransitions) {
    UserServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "customer", "user@example.com"));
    fixture.users.users.push_back(make_user(2, "customer", "other@example.com"));

    const auto first = fixture.service.create_address(1, "customer", valid_address_input());
    CreateAddressInput second_input = valid_address_input();
    second_input.label = "Office";
    const auto second = fixture.service.create_address(1, "customer", second_input);
    EXPECT_TRUE(first.is_default);
    EXPECT_FALSE(second.is_default);

    const auto other_address = fixture.service.create_address(2, "customer", valid_address_input());
    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_address(1, "customer", other_address.id);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    UpdateAddressInput update;
    update.city = " Bandung ";
    update.state = std::optional<std::string>{};
    update.is_default = true;
    const auto updated = fixture.service.update_address(1, "customer", second.id, update);
    EXPECT_EQ(updated.city, "Bandung");
    EXPECT_FALSE(updated.state.has_value());
    EXPECT_TRUE(updated.is_default);
    EXPECT_FALSE(fixture.addresses.find_by_id_for_user(first.id, 1)->is_default);

    const auto addresses = fixture.service.list_addresses(1, "customer");
    ASSERT_EQ(addresses.size(), 2U);
    EXPECT_EQ(addresses[0].id, second.id);
    EXPECT_TRUE(addresses[0].is_default);

    fixture.service.delete_address(1, "customer", second.id);
    const auto remaining = fixture.service.list_addresses(1, "customer");
    ASSERT_EQ(remaining.size(), 1U);
    EXPECT_EQ(remaining[0].id, first.id);
    EXPECT_TRUE(remaining[0].is_default);

    try {
        fixture.service.delete_address(1, "customer", second.id);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(UserServiceTest, UpdateAddressRejectsEmptyAndInvalidChanges) {
    UserServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "customer", "user@example.com"));
    const auto created = fixture.service.create_address(1, "customer", valid_address_input());

    try {
        [[maybe_unused]] const auto ignored =
            fixture.service.update_address(1, "customer", created.id, UpdateAddressInput{});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
    }

    UpdateAddressInput invalid;
    invalid.city = "   ";
    invalid.country_code = "12";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_address(1, "customer", created.id, invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 2U);
        EXPECT_EQ(error.details()[0].field, "city");
        EXPECT_EQ(error.details()[1].field, "country_code");
    }
}

TEST(UserServiceTest, AdminListUsersRequiresPermissionAndValidatesQuery) {
    UserServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "admin", "admin@example.com"));
    fixture.users.users.push_back(make_user(2, "customer", "customer@example.com"));

    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_users("customer", UserListQuery{});
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    UserListQuery query;
    query.search = "  customer  ";
    query.role_name = " customer ";
    const auto result = fixture.service.list_users("admin", query);
    EXPECT_EQ(result.total_items, 2U);
    ASSERT_TRUE(fixture.users.last_list_query.has_value());
    ASSERT_TRUE(fixture.users.last_list_query->search.has_value());
    EXPECT_EQ(*fixture.users.last_list_query->search, "customer");
    ASSERT_TRUE(fixture.users.last_list_query->role_name.has_value());
    EXPECT_EQ(*fixture.users.last_list_query->role_name, "customer");

    UserListQuery invalid;
    invalid.page = 0;
    invalid.per_page = 101;
    invalid.search = std::string(101, 'x');
    invalid.role_name = "guest";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.list_users("admin", invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 4U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
        EXPECT_EQ(error.details()[2].field, "search");
        EXPECT_EQ(error.details()[3].field, "role");
    }
}

TEST(UserServiceTest, AdminCanReadAndUpdateUserAccounts) {
    UserServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "admin", "admin@example.com"));
    fixture.users.users.push_back(make_user(2, "customer", "customer@example.com"));
    fixture.users.users.push_back(make_user(3, "customer", "taken@example.com"));

    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_user("customer", 2);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    const auto user = fixture.service.get_user("admin", 2);
    EXPECT_EQ(user.email, "customer@example.com");

    try {
        [[maybe_unused]] const auto ignored = fixture.service.get_user("admin", 404);
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }

    AdminUpdateUserInput input;
    input.role = "admin";
    input.is_active = false;
    input.full_name = " Updated User ";
    input.phone = std::optional<std::string>{};
    const auto updated = fixture.service.update_user(1, "admin", 2, input);
    EXPECT_EQ(updated.role_name, "admin");
    EXPECT_FALSE(updated.is_active);
    EXPECT_EQ(updated.full_name, "Updated User");
    EXPECT_FALSE(updated.phone.has_value());

    AdminUpdateUserInput duplicate;
    duplicate.email = "taken@example.com";
    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_user(1, "admin", 2, duplicate);
        FAIL() << "expected conflict";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::conflict);
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_user(1, "admin", 404, AdminUpdateUserInput{});
        FAIL() << "expected not found";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::not_found);
    }
}

TEST(UserServiceTest, AdminCannotDeactivateOrDemoteOwnAccount) {
    UserServiceFixture fixture;
    fixture.users.users.push_back(make_user(1, "admin", "admin@example.com"));

    AdminUpdateUserInput self_change;
    self_change.role = "customer";
    self_change.is_active = false;
    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_user(1, "admin", 1, self_change);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 2U);
        EXPECT_EQ(error.details()[0].field, "role");
        EXPECT_EQ(error.details()[1].field, "is_active");
    }

    try {
        [[maybe_unused]] const auto ignored = fixture.service.update_user(1, "admin", 1, AdminUpdateUserInput{});
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
    }
}
