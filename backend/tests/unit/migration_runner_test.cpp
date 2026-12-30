#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

#include "nexcart/infrastructure/database/migration_runner.h"

namespace {

using nexcart::infrastructure::database::load_migrations;
using nexcart::infrastructure::database::split_sql_statements;

class TempDirectory {
public:
    TempDirectory() {
        static std::atomic<unsigned long> counter{0};
        const auto suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "_" +
                            std::to_string(counter.fetch_add(1));
        path_ = std::filesystem::temp_directory_path() / ("nexcart_migration_test_" + suffix);
        std::filesystem::create_directories(path_);
    }

    ~TempDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    TempDirectory(const TempDirectory&) = delete;
    TempDirectory& operator=(const TempDirectory&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const {
        return path_;
    }

private:
    std::filesystem::path path_;
};

void write_file(const std::filesystem::path& path, const std::string& content) {
    std::ofstream output(path, std::ios::binary);
    ASSERT_TRUE(output.is_open());
    output << content;
    output.close();
    ASSERT_TRUE(output.good());
}

bool is_hex_string(const std::string& value) {
    return value.size() == 64 && std::all_of(value.begin(), value.end(), [](char character) {
               return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
           });
}

}

TEST(MigrationRunnerTest, SplitsStatementsBySemicolon) {
    const auto statements = split_sql_statements("CREATE TABLE items (id INT); INSERT INTO items VALUES (1);");

    ASSERT_EQ(statements.size(), 2U);
    EXPECT_EQ(statements[0], "CREATE TABLE items (id INT)");
    EXPECT_EQ(statements[1], "INSERT INTO items VALUES (1)");
}

TEST(MigrationRunnerTest, IgnoresSemicolonsInsideQuotedValues) {
    const auto statements =
        split_sql_statements("SELECT 'a;b', \"c;d\", `weird;name` FROM t; UPDATE t SET note = 'it''s; ok';");

    ASSERT_EQ(statements.size(), 2U);
    EXPECT_EQ(statements[0], "SELECT 'a;b', \"c;d\", `weird;name` FROM t");
    EXPECT_EQ(statements[1], "UPDATE t SET note = 'it''s; ok'");
}

TEST(MigrationRunnerTest, HandlesBackslashEscapedQuotes) {
    const auto statements = split_sql_statements(R"(INSERT INTO t VALUES ('it\'s; fine', "say \"hi;\""); SELECT 1;)");

    ASSERT_EQ(statements.size(), 2U);
    EXPECT_EQ(statements[0], "INSERT INTO t VALUES ('it\\'s; fine', \"say \\\"hi;\\\"\")");
    EXPECT_EQ(statements[1], "SELECT 1");
}

TEST(MigrationRunnerTest, ReturnsNoStatementsForWhitespaceOrEmptyDelimiters) {
    EXPECT_TRUE(split_sql_statements("").empty());
    EXPECT_TRUE(split_sql_statements("  \n\t ; ; ").empty());
}

TEST(MigrationRunnerTest, LoadsMigrationsInNumericOrder) {
    TempDirectory directory;
    write_file(directory.path() / "0002_second.sql", "SELECT 2;");
    write_file(directory.path() / "0001_first.sql", "SELECT 1;");
    write_file(directory.path() / "README.md", "documentation");

    const auto migrations = load_migrations(directory.path());

    ASSERT_TRUE(migrations.has_value());
    ASSERT_EQ(migrations->size(), 2U);
    EXPECT_EQ((*migrations)[0].version, "0001_first");
    EXPECT_EQ((*migrations)[0].sequence, 1U);
    EXPECT_EQ((*migrations)[0].sql, "SELECT 1;");
    EXPECT_TRUE(is_hex_string((*migrations)[0].checksum));
    EXPECT_EQ((*migrations)[1].version, "0002_second");
    EXPECT_EQ((*migrations)[1].sequence, 2U);
    EXPECT_TRUE(is_hex_string((*migrations)[1].checksum));
    EXPECT_NE((*migrations)[0].checksum, (*migrations)[1].checksum);
}

TEST(MigrationRunnerTest, OrdersMigrationsByNumericSequence) {
    TempDirectory directory;
    write_file(directory.path() / "10000_after.sql", "SELECT 2;");
    write_file(directory.path() / "9999_before.sql", "SELECT 1;");

    const auto migrations = load_migrations(directory.path());

    ASSERT_TRUE(migrations.has_value());
    ASSERT_EQ(migrations->size(), 2U);
    EXPECT_EQ((*migrations)[0].version, "9999_before");
    EXPECT_EQ((*migrations)[1].version, "10000_after");
}

TEST(MigrationRunnerTest, RejectsMissingDirectory) {
    const auto missing = std::filesystem::temp_directory_path() / "nexcart_missing_migrations_directory";

    const auto migrations = load_migrations(missing);

    ASSERT_FALSE(migrations.has_value());
    EXPECT_NE(migrations.error().message.find("does not exist"), std::string::npos);
}

TEST(MigrationRunnerTest, RejectsInvalidMigrationFilenames) {
    for (const std::string filename : {"1_short.sql", "0001-missing_underscore.sql", "0001_Uppercase.sql", "0001_.sql",
                                       "0001_bad-name.sql", "0001_bad name.sql"}) {
        SCOPED_TRACE(filename);
        TempDirectory directory;
        write_file(directory.path() / filename, "SELECT 1;");

        const auto migrations = load_migrations(directory.path());

        ASSERT_FALSE(migrations.has_value());
        EXPECT_FALSE(migrations.error().message.empty());
    }
}

TEST(MigrationRunnerTest, RejectsDuplicateSequenceNumbers) {
    TempDirectory directory;
    write_file(directory.path() / "0001_first.sql", "SELECT 1;");
    write_file(directory.path() / "0001_second.sql", "SELECT 2;");

    const auto migrations = load_migrations(directory.path());

    ASSERT_FALSE(migrations.has_value());
    EXPECT_NE(migrations.error().message.find("duplicate migration sequence"), std::string::npos);
}

TEST(MigrationRunnerTest, RejectsMigrationsWithoutSqlStatements) {
    TempDirectory directory;
    write_file(directory.path() / "0001_empty.sql", "  \n\t ; ");

    const auto migrations = load_migrations(directory.path());

    ASSERT_FALSE(migrations.has_value());
    EXPECT_NE(migrations.error().message.find("contains no SQL statements"), std::string::npos);
}
