#include "nexcart/application/analytics/analytics_service.h"

#include <string_view>

#include "nexcart/domain/analytics/analytics.h"
#include "nexcart/domain/analytics/analytics_repository.h"
#include "nexcart/domain/authorization/permission.h"

namespace nexcart::application::analytics {

AnalyticsService::AnalyticsService(domain::analytics::AnalyticsRepository& analytics,
                                   const authorization::AuthorizationService& authorization)
    : analytics_(analytics), authorization_(authorization) {}

domain::analytics::AnalyticsReport AnalyticsService::get_report(std::string_view actor_role) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::view_analytics);
    return analytics_.build_report();
}

}
