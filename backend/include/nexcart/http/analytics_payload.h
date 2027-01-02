#pragma once

#include <json/json.h>

#include "nexcart/domain/analytics/analytics.h"

namespace nexcart::http {

[[nodiscard]] Json::Value analytics_report_to_json(const domain::analytics::AnalyticsReport& report);

}
