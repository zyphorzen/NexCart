#include <gtest/gtest.h>

#include <cstdint>
#include <string>

#include "nexcart/infrastructure/security/argon2_password_hasher.h"

namespace {

using nexcart::infrastructure::security::Argon2Parameters;
using nexcart::infrastructure::security::Argon2PasswordHasher;

Argon2Parameters fast_parameters() {
    return Argon2Parameters{1, 64, 1, 16, 16};
}

}

TEST(PasswordHasherTest, HashesAndVerifiesPasswordsWithArgon2id) {
    const Argon2PasswordHasher hasher{fast_parameters()};

    const std::string encoded = hasher.hash("correct-horse-battery-staple");

    EXPECT_NE(encoded, "correct-horse-battery-staple");
    EXPECT_EQ(encoded.rfind("$argon2id$", 0), 0U);
    EXPECT_TRUE(hasher.verify("correct-horse-battery-staple", encoded));
    EXPECT_FALSE(hasher.verify("wrong-password", encoded));
}

TEST(PasswordHasherTest, UsesUniqueSaltsForEachHash) {
    const Argon2PasswordHasher hasher{fast_parameters()};

    const std::string first = hasher.hash("same-password");
    const std::string second = hasher.hash("same-password");

    EXPECT_NE(first, second);
    EXPECT_TRUE(hasher.verify("same-password", first));
    EXPECT_TRUE(hasher.verify("same-password", second));
}

TEST(PasswordHasherTest, RejectsEmptyOrMalformedHashes) {
    const Argon2PasswordHasher hasher{fast_parameters()};

    EXPECT_FALSE(hasher.verify("password", ""));
    EXPECT_FALSE(hasher.verify("password", "not-an-argon2-hash"));
    EXPECT_FALSE(hasher.verify("password", "$argon2id$v=19$m=64,t=1,p=1$invalid"));
}

TEST(PasswordHasherTest, DefaultParametersProduceArgon2idHashes) {
    const Argon2PasswordHasher hasher;

    const std::string encoded = hasher.hash("default-parameter-password");

    EXPECT_EQ(encoded.rfind("$argon2id$", 0), 0U);
    EXPECT_NE(encoded.find("m=19456,t=2,p=1"), std::string::npos);
    EXPECT_TRUE(hasher.verify("default-parameter-password", encoded));
}

TEST(PasswordHasherTest, RejectsInvalidParameters) {
    EXPECT_THROW(Argon2PasswordHasher(Argon2Parameters{0, 64, 1, 16, 16}), std::invalid_argument);
    EXPECT_THROW(Argon2PasswordHasher(Argon2Parameters{1, 8, 2, 16, 16}), std::invalid_argument);
    EXPECT_THROW(Argon2PasswordHasher(Argon2Parameters{1, 64, 1, 4, 16}), std::invalid_argument);
    EXPECT_THROW(Argon2PasswordHasher(Argon2Parameters{1, 64, 1, 16, 2}), std::invalid_argument);
}
