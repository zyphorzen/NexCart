#pragma once

#include "nexcart/domain/analytics/analytics.h"

namespace nexcart::domain::analytics {

class AnalyticsRepository {
public:
    virtual ~AnalyticsRepository() = default;

    [[nodiscard]] virtual AnalyticsReport build_report() = 0;
};

}
