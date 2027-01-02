#pragma once

#include <string_view>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/domain/analytics/analytics.h"
#include "nexcart/domain/analytics/analytics_repository.h"

namespace nexcart::application::analytics {

class AnalyticsService {
public:
    AnalyticsService(domain::analytics::AnalyticsRepository& analytics,
                     const authorization::AuthorizationService& authorization);

    [[nodiscard]] domain::analytics::AnalyticsReport get_report(std::string_view actor_role);

private:
    domain::analytics::AnalyticsRepository& analytics_;
    const authorization::AuthorizationService& authorization_;
};

}
