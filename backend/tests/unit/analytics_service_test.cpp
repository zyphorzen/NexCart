#include <gtest/gtest.h>

#include <string>

#include "nexcart/application/analytics/analytics_service.h"
#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/analytics/analytics.h"
#include "nexcart/domain/analytics/analytics_repository.h"

namespace {

using nexcart::application::analytics::AnalyticsService;
using nexcart::application::authorization::AuthorizationService;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::analytics::AnalyticsReport;
using nexcart::domain::analytics::AnalyticsRepository;

class FakeAnalyticsRepository final : public AnalyticsRepository {
public:
    AnalyticsReport build_report() override {
        ++calls;
        return report;
    }

    AnalyticsReport report;
    int calls{0};
};

}

TEST(AnalyticsServiceTest, ReturnsReportForAdministrators) {
    FakeAnalyticsRepository repository;
    repository.report.sales_overview.total_orders = 12;
    repository.report.sales_overview.gross_sales = "259.98";
    repository.report.inventory_statistics.total_products = 4;
    const AuthorizationService authorization;
    AnalyticsService service{repository, authorization};

    const auto report = service.get_report("admin");
    EXPECT_EQ(repository.calls, 1);
    EXPECT_EQ(report.sales_overview.total_orders, 12U);
    EXPECT_EQ(report.sales_overview.gross_sales, "259.98");
    EXPECT_EQ(report.inventory_statistics.total_products, 4U);
}

TEST(AnalyticsServiceTest, RejectsCustomersAndUnknownRoles) {
    FakeAnalyticsRepository repository;
    const AuthorizationService authorization;
    AnalyticsService service{repository, authorization};

    try {
        [[maybe_unused]] const auto report = service.get_report("customer");
        FAIL() << "expected forbidden error";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    try {
        [[maybe_unused]] const auto report = service.get_report("guest");
        FAIL() << "expected forbidden error";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }
    EXPECT_EQ(repository.calls, 0);
}
