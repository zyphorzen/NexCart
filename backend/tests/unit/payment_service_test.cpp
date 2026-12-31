#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/application/payments/payment_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/orders/order_query.h"
#include "nexcart/domain/orders/order_repository.h"
#include "nexcart/domain/payments/payment.h"
#include "nexcart/domain/payments/payment_query.h"
#include "nexcart/domain/payments/payment_repository.h"
#include "nexcart/infrastructure/payments/mock_payment_provider.h"

namespace {

using nexcart::application::authorization::AuthorizationService;
using nexcart::application::payments::CreatePaymentInput;
using nexcart::application::payments::PaymentService;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::orders::Order;
using nexcart::domain::orders::OrderDraft;
using nexcart::domain::orders::OrderListQuery;
using nexcart::domain::orders::OrderListResult;
using nexcart::domain::orders::OrderRepository;
using nexcart::domain::orders::OrderStatus;
using nexcart::domain::payments::can_transition;
using nexcart::domain::payments::Payment;
using nexcart::domain::payments::PaymentCreationResult;
using nexcart::domain::payments::PaymentDraft;
using nexcart::domain::payments::PaymentListQuery;
using nexcart::domain::payments::PaymentListResult;
using nexcart::domain::payments::PaymentRepository;
using nexcart::domain::payments::PaymentStatus;
using nexcart::infrastructure::payments::MockPaymentProvider;

Order make_order(std::uint64_t id, std::uint64_t user_id, OrderStatus status, const char* total_amount) {
    Order order;
    order.id = id;
    order.user_id = user_id;
    order.status = status;
    order.total_amount = total_amount;
    order.subtotal = total_amount;
    order.created_at = "2026-01-01 00:00:00";
    order.updated_at = "2026-01-01 00:00:00";
    return order;
}

class FakeOrderRepository final : public OrderRepository {
public:
    Order create_from_cart(const OrderDraft&) override {
        return {};
    }

    std::optional<Order> find_by_id(std::uint64_t order_id) override {
        for (const auto& order : orders) {
            if (order.id == order_id) {
                return order;
            }
        }
        return std::nullopt;
    }

    std::optional<Order> find_by_id_for_user(std::uint64_t order_id, std::uint64_t user_id) override {
        for (const auto& order : orders) {
            if (order.id == order_id && order.user_id == user_id) {
                return order;
            }
        }
        return std::nullopt;
    }

    OrderListResult list(const OrderListQuery&) override {
        return {};
    }

    Order update_status(std::uint64_t, OrderStatus, OrderStatus) override {
        return {};
    }

    Order cancel(std::uint64_t, std::optional<std::uint64_t>, OrderStatus) override {
        return {};
    }

    std::vector<Order> orders;
};

class FakePaymentRepository final : public PaymentRepository {
public:
    PaymentCreationResult create_idempotent(const PaymentDraft& draft) override {
        for (const auto& payment : payments) {
            if (payment.user_id == draft.user_id && payment.idempotency_key == draft.idempotency_key) {
                if (payment.order_id != draft.order_id) {
                    throw AppError(ErrorCode::conflict, "Idempotency key was already used for a different order.");
                }
                return PaymentCreationResult{payment, false};
            }
        }
        for (const auto& payment : payments) {
            if (payment.order_id == draft.order_id &&
                (payment.status == PaymentStatus::pending || payment.status == PaymentStatus::paid)) {
                throw AppError(ErrorCode::conflict, "Order already has an active payment.");
            }
        }
        Payment payment;
        payment.id = next_id++;
        payment.order_id = draft.order_id;
        payment.user_id = draft.user_id;
        payment.provider = draft.provider;
        payment.provider_reference = draft.provider_reference;
        payment.idempotency_key = draft.idempotency_key;
        payment.status = PaymentStatus::pending;
        payment.amount = draft.amount;
        payment.currency = draft.currency;
        payment.created_at = "2026-01-01 00:00:00";
        payment.updated_at = "2026-01-01 00:00:00";
        payments.push_back(payment);
        return PaymentCreationResult{payment, true};
    }

    std::optional<Payment> find_by_id(std::uint64_t payment_id) override {
        for (const auto& payment : payments) {
            if (payment.id == payment_id) {
                return payment;
            }
        }
        return std::nullopt;
    }

    std::optional<Payment> find_by_id_for_user(std::uint64_t payment_id, std::uint64_t user_id) override {
        for (const auto& payment : payments) {
            if (payment.id == payment_id && payment.user_id == user_id) {
                return payment;
            }
        }
        return std::nullopt;
    }

    std::optional<Payment> find_by_idempotency_key(std::uint64_t user_id, std::string_view idempotency_key) override {
        for (const auto& payment : payments) {
            if (payment.user_id == user_id && payment.idempotency_key == idempotency_key) {
                return payment;
            }
        }
        return std::nullopt;
    }

    PaymentListResult list(const PaymentListQuery& query) override {
        last_query = query;
        std::vector<Payment> matching;
        for (const auto& payment : payments) {
            if (query.status.has_value() && payment.status != *query.status) {
                continue;
            }
            if (query.order_id.has_value() && payment.order_id != *query.order_id) {
                continue;
            }
            if (query.user_id.has_value() && payment.user_id != *query.user_id) {
                continue;
            }
            if (query.provider.has_value() && payment.provider != *query.provider) {
                continue;
            }
            matching.push_back(payment);
        }
        PaymentListResult result;
        result.total_items = static_cast<std::uint64_t>(matching.size());
        const std::size_t offset = (query.page - 1U) * query.per_page;
        for (std::size_t index = offset; index < matching.size() && result.payments.size() < query.per_page; ++index) {
            result.payments.push_back(matching[index]);
        }
        return result;
    }

    Payment update_status(std::uint64_t payment_id, PaymentStatus expected_status, PaymentStatus new_status,
                          std::optional<std::string> failure_reason) override {
        for (auto& payment : payments) {
            if (payment.id != payment_id) {
                continue;
            }
            if (payment.status != expected_status) {
                throw AppError(ErrorCode::conflict, "Payment status has changed. Please refresh and try again.");
            }
            if (!can_transition(payment.status, new_status)) {
                throw AppError(ErrorCode::conflict, "Invalid payment status transition.");
            }
            payment.status = new_status;
            if (new_status == PaymentStatus::paid) {
                payment.paid_at = "2026-01-02 00:00:00";
                payment.failure_reason = std::nullopt;
            } else if (new_status == PaymentStatus::failed) {
                payment.failure_reason = std::move(failure_reason);
            } else {
                payment.failure_reason = std::nullopt;
            }
            payment.updated_at = "2026-01-02 00:00:00";
            return payment;
        }
        throw AppError(ErrorCode::not_found, "Payment not found.");
    }

    std::vector<Payment> payments;
    std::optional<PaymentListQuery> last_query;

private:
    std::uint64_t next_id{1};
};

CreatePaymentInput make_input(std::uint64_t order_id, std::string idempotency_key) {
    CreatePaymentInput input;
    input.order_id = order_id;
    input.idempotency_key = std::move(idempotency_key);
    return input;
}

template <typename Action>
void expect_error(Action&& action, ErrorCode expected_code, const char* expected_field = nullptr) {
    try {
        action();
        FAIL() << "expected an AppError";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), expected_code);
        if (expected_field != nullptr) {
            ASSERT_EQ(error.details().size(), 1U);
            EXPECT_EQ(error.details()[0].field, expected_field);
        }
    }
}

TEST(PaymentServiceTest, CreatesPendingPaymentForOwnedPendingOrder) {
    FakePaymentRepository payments_repository;
    FakeOrderRepository orders_repository;
    orders_repository.orders.push_back(make_order(10, 7, OrderStatus::pending, "40.00"));
    MockPaymentProvider provider;
    AuthorizationService authorization;
    PaymentService service(payments_repository, orders_repository, provider, authorization);

    const auto result = service.create_payment("customer", 7, make_input(10, "order-10-attempt-1"));
    EXPECT_TRUE(result.created);
    EXPECT_EQ(result.payment.id, 1U);
    EXPECT_EQ(result.payment.order_id, 10U);
    EXPECT_EQ(result.payment.user_id, 7U);
    EXPECT_EQ(result.payment.provider, "mock");
    EXPECT_EQ(result.payment.provider_reference, "mock_order-10-attempt-1");
    EXPECT_EQ(result.payment.status, PaymentStatus::pending);
    EXPECT_EQ(result.payment.amount, "40.00");
    EXPECT_EQ(result.payment.currency, "USD");
    EXPECT_FALSE(result.payment.failure_reason.has_value());
    EXPECT_FALSE(result.payment.paid_at.has_value());
}

TEST(PaymentServiceTest, ReplaysIdempotentPaymentAndRejectsKeyReuseForAnotherOrder) {
    FakePaymentRepository payments_repository;
    FakeOrderRepository orders_repository;
    orders_repository.orders.push_back(make_order(10, 7, OrderStatus::pending, "40.00"));
    orders_repository.orders.push_back(make_order(11, 7, OrderStatus::pending, "15.00"));
    MockPaymentProvider provider;
    AuthorizationService authorization;
    PaymentService service(payments_repository, orders_repository, provider, authorization);

    const auto first = service.create_payment("customer", 7, make_input(10, "shared-key"));
    ASSERT_TRUE(first.created);
    const auto replay = service.create_payment("customer", 7, make_input(10, "shared-key"));
    EXPECT_FALSE(replay.created);
    EXPECT_EQ(replay.payment.id, first.payment.id);
    EXPECT_EQ(payments_repository.payments.size(), 1U);

    expect_error([&] { (void)service.create_payment("customer", 7, make_input(11, "shared-key")); },
                 ErrorCode::conflict);
}

TEST(PaymentServiceTest, RejectsInvalidPaymentRequestsAndIneligibleOrders) {
    FakePaymentRepository payments_repository;
    FakeOrderRepository orders_repository;
    orders_repository.orders.push_back(make_order(10, 7, OrderStatus::pending, "40.00"));
    orders_repository.orders.push_back(make_order(12, 7, OrderStatus::confirmed, "25.00"));
    MockPaymentProvider provider;
    AuthorizationService authorization;
    PaymentService service(payments_repository, orders_repository, provider, authorization);

    expect_error([&] { (void)service.create_payment("admin", 7, make_input(10, "key-1")); }, ErrorCode::forbidden);
    expect_error([&] { (void)service.create_payment("customer", 7, make_input(0, "key-1")); },
                 ErrorCode::validation_failed, "order_id");
    expect_error([&] { (void)service.create_payment("customer", 7, make_input(10, "")); }, ErrorCode::validation_failed,
                 "idempotency_key");
    expect_error([&] { (void)service.create_payment("customer", 7, make_input(10, "bad key")); },
                 ErrorCode::validation_failed, "idempotency_key");
    expect_error([&] { (void)service.create_payment("customer", 7, make_input(10, std::string(101U, 'a'))); },
                 ErrorCode::validation_failed, "idempotency_key");

    CreatePaymentInput invalid_provider = make_input(10, "key-2");
    invalid_provider.provider = "stripe";
    expect_error([&] { (void)service.create_payment("customer", 7, invalid_provider); }, ErrorCode::validation_failed,
                 "provider");

    expect_error([&] { (void)service.create_payment("customer", 8, make_input(10, "key-3")); }, ErrorCode::not_found);
    expect_error([&] { (void)service.create_payment("customer", 7, make_input(12, "key-4")); }, ErrorCode::conflict);

    CreatePaymentInput trimmed_provider = make_input(10, "key-5");
    trimmed_provider.provider = " mock ";
    const auto created = service.create_payment("customer", 7, trimmed_provider);
    EXPECT_TRUE(created.created);
    EXPECT_EQ(created.payment.provider, "mock");
}

TEST(PaymentServiceTest, RejectsSecondActivePaymentForSameOrder) {
    FakePaymentRepository payments_repository;
    FakeOrderRepository orders_repository;
    orders_repository.orders.push_back(make_order(10, 7, OrderStatus::pending, "40.00"));
    MockPaymentProvider provider;
    AuthorizationService authorization;
    PaymentService service(payments_repository, orders_repository, provider, authorization);

    ASSERT_TRUE(service.create_payment("customer", 7, make_input(10, "first-key")).created);
    expect_error([&] { (void)service.create_payment("customer", 7, make_input(10, "second-key")); },
                 ErrorCode::conflict);
    EXPECT_EQ(payments_repository.payments.size(), 1U);
}

TEST(PaymentServiceTest, VerifiesPendingPaymentAndTreatsPaidVerificationIdempotently) {
    FakePaymentRepository payments_repository;
    FakeOrderRepository orders_repository;
    orders_repository.orders.push_back(make_order(10, 7, OrderStatus::pending, "40.00"));
    orders_repository.orders.push_back(make_order(11, 8, OrderStatus::pending, "20.00"));
    MockPaymentProvider provider;
    AuthorizationService authorization;
    PaymentService service(payments_repository, orders_repository, provider, authorization);

    const auto created = service.create_payment("customer", 7, make_input(10, "good-key"));
    const auto verified = service.verify_payment("customer", 7, created.payment.id);
    EXPECT_EQ(verified.status, PaymentStatus::paid);
    ASSERT_TRUE(verified.paid_at.has_value());
    EXPECT_EQ(*verified.paid_at, "2026-01-02 00:00:00");
    EXPECT_FALSE(verified.failure_reason.has_value());

    const auto repeated = service.verify_payment("customer", 7, created.payment.id);
    EXPECT_EQ(repeated.status, PaymentStatus::paid);
    EXPECT_EQ(repeated.updated_at, "2026-01-02 00:00:00");

    const auto other = service.create_payment("customer", 8, make_input(11, "admin-key"));
    const auto admin_verified = service.verify_any_payment("admin", other.payment.id);
    EXPECT_EQ(admin_verified.status, PaymentStatus::paid);

    expect_error([&] { (void)service.verify_payment("admin", 7, created.payment.id); }, ErrorCode::forbidden);
    expect_error([&] { (void)service.verify_any_payment("customer", other.payment.id); }, ErrorCode::forbidden);
    expect_error([&] { (void)service.verify_payment("customer", 8, created.payment.id); }, ErrorCode::not_found);
    expect_error([&] { (void)service.verify_payment("customer", 7, 0); }, ErrorCode::validation_failed, "id");
    expect_error([&] { (void)service.verify_any_payment("admin", 0); }, ErrorCode::validation_failed, "id");
}

TEST(PaymentServiceTest, RecordsFailedVerificationWithProviderReason) {
    FakePaymentRepository payments_repository;
    FakeOrderRepository orders_repository;
    orders_repository.orders.push_back(make_order(10, 7, OrderStatus::pending, "40.00"));
    MockPaymentProvider provider;
    AuthorizationService authorization;
    PaymentService service(payments_repository, orders_repository, provider, authorization);

    const auto created = service.create_payment("customer", 7, make_input(10, "fail_card"));
    EXPECT_EQ(created.payment.provider_reference, "mock_fail_card");
    const auto verified = service.verify_payment("customer", 7, created.payment.id);
    EXPECT_EQ(verified.status, PaymentStatus::failed);
    ASSERT_TRUE(verified.failure_reason.has_value());
    EXPECT_EQ(*verified.failure_reason, "Mock payment declined.");
    EXPECT_FALSE(verified.paid_at.has_value());
    expect_error([&] { (void)service.verify_payment("customer", 7, created.payment.id); }, ErrorCode::conflict);
}

TEST(PaymentServiceTest, CancelsOnlyPendingPayments) {
    FakePaymentRepository payments_repository;
    FakeOrderRepository orders_repository;
    orders_repository.orders.push_back(make_order(10, 7, OrderStatus::pending, "40.00"));
    orders_repository.orders.push_back(make_order(11, 7, OrderStatus::pending, "20.00"));
    MockPaymentProvider provider;
    AuthorizationService authorization;
    PaymentService service(payments_repository, orders_repository, provider, authorization);

    const auto pending = service.create_payment("customer", 7, make_input(10, "cancel-key"));
    const auto cancelled = service.cancel_payment("customer", 7, pending.payment.id);
    EXPECT_EQ(cancelled.status, PaymentStatus::cancelled);
    expect_error([&] { (void)service.cancel_payment("customer", 7, pending.payment.id); }, ErrorCode::conflict);

    const auto paid_source = service.create_payment("customer", 7, make_input(11, "paid-key"));
    ASSERT_EQ(service.verify_payment("customer", 7, paid_source.payment.id).status, PaymentStatus::paid);
    expect_error([&] { (void)service.cancel_payment("customer", 7, paid_source.payment.id); }, ErrorCode::conflict);
    expect_error([&] { (void)service.cancel_payment("admin", 7, paid_source.payment.id); }, ErrorCode::forbidden);
    expect_error([&] { (void)service.cancel_payment("customer", 8, paid_source.payment.id); }, ErrorCode::not_found);
}

TEST(PaymentServiceTest, ScopesCustomerPaymentListsAndAuthorizesAdminLists) {
    FakePaymentRepository payments_repository;
    FakeOrderRepository orders_repository;
    orders_repository.orders.push_back(make_order(10, 7, OrderStatus::pending, "40.00"));
    orders_repository.orders.push_back(make_order(11, 7, OrderStatus::pending, "20.00"));
    orders_repository.orders.push_back(make_order(12, 8, OrderStatus::pending, "15.00"));
    MockPaymentProvider provider;
    AuthorizationService authorization;
    PaymentService service(payments_repository, orders_repository, provider, authorization);

    const auto first = service.create_payment("customer", 7, make_input(10, "shared-key"));
    const auto second = service.create_payment("customer", 7, make_input(11, "other-key"));
    const auto third = service.create_payment("customer", 8, make_input(12, "shared-key"));
    ASSERT_EQ(service.verify_payment("customer", 7, first.payment.id).status, PaymentStatus::paid);

    const auto customer_list = service.list_payments("customer", 7, PaymentListQuery{});
    EXPECT_EQ(customer_list.total_items, 2U);
    ASSERT_EQ(customer_list.payments.size(), 2U);
    EXPECT_EQ(customer_list.payments[0].user_id, 7U);
    EXPECT_EQ(customer_list.payments[1].user_id, 7U);
    ASSERT_TRUE(payments_repository.last_query.has_value());
    EXPECT_EQ(payments_repository.last_query->user_id, 7U);

    PaymentListQuery paid_query;
    paid_query.status = PaymentStatus::paid;
    const auto paid_list = service.list_payments("customer", 7, paid_query);
    EXPECT_EQ(paid_list.total_items, 1U);
    EXPECT_EQ(paid_list.payments[0].id, first.payment.id);

    PaymentListQuery user_filter;
    user_filter.user_id = 8;
    const auto admin_list = service.list_all_payments("admin", user_filter);
    EXPECT_EQ(admin_list.total_items, 1U);
    EXPECT_EQ(admin_list.payments[0].id, third.payment.id);

    expect_error([&] { (void)service.list_all_payments("customer", PaymentListQuery{}); }, ErrorCode::forbidden);
    expect_error([&] { (void)service.get_any_payment("customer", first.payment.id); }, ErrorCode::forbidden);
    const auto owned = service.get_payment("customer", 7, second.payment.id);
    EXPECT_EQ(owned.id, second.payment.id);
    const auto admin_get = service.get_any_payment("admin", third.payment.id);
    EXPECT_EQ(admin_get.id, third.payment.id);
    expect_error([&] { (void)service.get_payment("customer", 8, first.payment.id); }, ErrorCode::not_found);
    expect_error([&] { (void)service.get_payment("customer", 7, 0); }, ErrorCode::validation_failed, "id");
    expect_error([&] { (void)service.get_any_payment("admin", 0); }, ErrorCode::validation_failed, "id");

    PaymentListQuery invalid_query;
    invalid_query.page = 0;
    expect_error([&] { (void)service.list_payments("customer", 7, invalid_query); }, ErrorCode::validation_failed,
                 "page");
    invalid_query = PaymentListQuery{};
    invalid_query.per_page = 101;
    expect_error([&] { (void)service.list_payments("customer", 7, invalid_query); }, ErrorCode::validation_failed,
                 "per_page");
    invalid_query = PaymentListQuery{};
    invalid_query.order_id = 0;
    expect_error([&] { (void)service.list_payments("customer", 7, invalid_query); }, ErrorCode::validation_failed,
                 "order_id");
    invalid_query = PaymentListQuery{};
    invalid_query.user_id = 0;
    expect_error([&] { (void)service.list_all_payments("admin", invalid_query); }, ErrorCode::validation_failed,
                 "user_id");
    invalid_query = PaymentListQuery{};
    invalid_query.provider = std::string{};
    expect_error([&] { (void)service.list_payments("customer", 7, invalid_query); }, ErrorCode::validation_failed,
                 "provider");
}

TEST(MockPaymentProviderTest, ProducesDeterministicReferenceAndVerificationOutcomes) {
    MockPaymentProvider provider;
    EXPECT_EQ(provider.name(), "mock");

    const auto initiated = provider.initiate(nexcart::domain::payments::PaymentInitiationRequest{
        .idempotency_key = "attempt-1",
        .amount = "40.00",
        .currency = "USD",
    });
    EXPECT_EQ(initiated.provider_reference, "mock_attempt-1");

    const auto paid = provider.verify(nexcart::domain::payments::PaymentVerificationRequest{
        .provider_reference = "mock_attempt-1",
        .amount = "40.00",
        .currency = "USD",
    });
    EXPECT_EQ(paid.outcome, nexcart::domain::payments::PaymentVerificationOutcome::paid);
    EXPECT_FALSE(paid.failure_reason.has_value());

    const auto declined = provider.verify(nexcart::domain::payments::PaymentVerificationRequest{
        .provider_reference = "mock_fail_attempt-1",
        .amount = "40.00",
        .currency = "USD",
    });
    EXPECT_EQ(declined.outcome, nexcart::domain::payments::PaymentVerificationOutcome::failed);
    ASSERT_TRUE(declined.failure_reason.has_value());
    EXPECT_EQ(*declined.failure_reason, "Mock payment declined.");

    const auto unknown = provider.verify(nexcart::domain::payments::PaymentVerificationRequest{
        .provider_reference = "external-1",
        .amount = "40.00",
        .currency = "USD",
    });
    EXPECT_EQ(unknown.outcome, nexcart::domain::payments::PaymentVerificationOutcome::failed);
    ASSERT_TRUE(unknown.failure_reason.has_value());
    EXPECT_EQ(*unknown.failure_reason, "Unknown payment reference.");

    const auto incomplete = provider.verify(nexcart::domain::payments::PaymentVerificationRequest{
        .provider_reference = "mock_attempt-1",
        .amount = "",
        .currency = "USD",
    });
    EXPECT_EQ(incomplete.outcome, nexcart::domain::payments::PaymentVerificationOutcome::failed);
    ASSERT_TRUE(incomplete.failure_reason.has_value());
    EXPECT_EQ(*incomplete.failure_reason, "Payment details are incomplete.");
}

}
