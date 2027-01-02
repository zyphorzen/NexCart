#pragma once

#include "nexcart/domain/analytics/analytics_repository.h"
#include "nexcart/infrastructure/database/db_client_provider.h"

namespace nexcart::infrastructure::mysql {

class MysqlAnalyticsRepository final : public domain::analytics::AnalyticsRepository {
public:
    explicit MysqlAnalyticsRepository(database::DbClientProvider client_provider);

    [[nodiscard]] domain::analytics::AnalyticsReport build_report() override;

private:
    database::DbClientProvider client_provider_;
};

}
