#!/usr/bin/env bash
set -euo pipefail

binary="${1:?backend binary path is required}"
port="${NEXCART_AUTHORIZATION_SMOKE_PORT:-18082}"
secret="${NEXCART_JWT_SECRET:-test-jwt-secret-for-authorization-smoke-32-chars}"
log_file="$(mktemp)"
body_file="$(mktemp)"
server_pid=""

cleanup() {
    if [[ -n "$server_pid" ]] && kill -0 "$server_pid" 2>/dev/null; then
        kill "$server_pid" 2>/dev/null || true
        wait "$server_pid" 2>/dev/null || true
    fi
    rm -f "$log_file" "$body_file"
}

trap cleanup EXIT

make_token() {
    python3 - "$secret" "$1" "$2" <<'PY'
import base64
import hashlib
import hmac
import json
import sys
import time

secret, role, user_id = sys.argv[1], sys.argv[2], sys.argv[3]


def encode(data):
    return base64.urlsafe_b64encode(data).rstrip(b"=").decode()


header = encode(json.dumps({"alg": "HS256", "typ": "JWT"}, separators=(",", ":")).encode())
now = int(time.time())
payload = encode(
    json.dumps(
        {
            "iss": "nexcart",
            "sub": user_id,
            "role": role,
            "iat": now,
            "exp": now + 900,
            "jti": "0123456789abcdef0123456789abcdef",
        },
        separators=(",", ":"),
    ).encode()
)
signing_input = f"{header}.{payload}"
signature = encode(hmac.new(secret.encode(), signing_input.encode(), hashlib.sha256).digest())
print(f"{signing_input}.{signature}")
PY
}

request() {
    local path="$1"
    local token="$2"
    local expected_status="$3"
    local expected_code="$4"
    local expected_pattern="${5:-}"
    local method="${6:-GET}"
    local args=(--silent --output "$body_file" --write-out '%{http_code}' --request "$method"
        "http://127.0.0.1:${port}${path}")
    if [[ -n "$token" ]]; then
        args+=(--header "Authorization: Bearer ${token}")
    fi

    local status
    status="$(curl "${args[@]}" || true)"
    if [[ "$status" != "$expected_status" ]]; then
        cat "$body_file" >&2
        echo "expected HTTP ${expected_status} for ${path}, received ${status:-no response}" >&2
        exit 1
    fi

    if [[ -n "$expected_code" ]] && ! grep -Eq "\"code\"[[:space:]]*:[[:space:]]*\"${expected_code}\"" "$body_file"; then
        cat "$body_file" >&2
        echo "expected error code ${expected_code} for ${path}" >&2
        exit 1
    fi

    if [[ -n "$expected_pattern" ]] && ! grep -Eq "$expected_pattern" "$body_file"; then
        cat "$body_file" >&2
        echo "expected response pattern for ${path}" >&2
        exit 1
    fi
}

NEXCART_PORT="$port" NEXCART_DB_PASSWORD="${NEXCART_DB_PASSWORD:-test-password}" \
    NEXCART_JWT_SECRET="$secret" "$binary" >"$log_file" 2>&1 &
server_pid=$!

ready=""
for _ in $(seq 1 50); do
    if ! kill -0 "$server_pid" 2>/dev/null; then
        cat "$log_file" >&2
        echo "backend exited before serving authorization routes" >&2
        exit 1
    fi

    status="$(curl --silent --output /dev/null --write-out '%{http_code}' \
        "http://127.0.0.1:${port}/api/v1/admin/access" || true)"
    if [[ "$status" == "401" ]]; then
        ready="yes"
        break
    fi

    sleep 0.1
done

if [[ -z "$ready" ]]; then
    cat "$log_file" >&2
    echo "backend did not serve authorization routes on port ${port}" >&2
    exit 1
fi

admin_token="$(make_token admin 1)"
customer_token="$(make_token customer 2)"

request "/api/v1/admin/access" "" "401" "unauthorized"
request "/api/v1/admin/access" "not-a-token" "401" "unauthorized"
request "/api/v1/admin/access" "$customer_token" "403" "forbidden"
request "/api/v1/admin/access" "$admin_token" "200" "" '"role"[[:space:]]*:[[:space:]]*"admin"'
request "/api/v1/customer/access" "" "401" "unauthorized"
request "/api/v1/customer/access" "$admin_token" "403" "forbidden"
request "/api/v1/customer/access" "$customer_token" "200" "" '"role"[[:space:]]*:[[:space:]]*"customer"'
request "/api/v1/users/me" "" "401" "unauthorized"
request "/api/v1/users/me" "$admin_token" "403" "forbidden"
request "/api/v1/users/me/addresses/not-a-number" "$customer_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"'
request "/api/v1/admin/users" "" "401" "unauthorized"
request "/api/v1/admin/users" "$customer_token" "403" "forbidden"
request "/api/v1/admin/users/not-a-number" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"'
request "/api/v1/categories/not-a-number" "" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"'
request "/api/v1/admin/categories" "" "401" "unauthorized"
request "/api/v1/admin/categories" "$customer_token" "403" "forbidden"
request "/api/v1/admin/categories/not-a-number" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"'
request "/api/v1/admin/categories?page=0" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"page"'
request "/api/v1/products/not-a-number" "" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"'
request "/api/v1/admin/products" "" "401" "unauthorized"
request "/api/v1/admin/products" "$customer_token" "403" "forbidden"
request "/api/v1/admin/products/not-a-number" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"'
request "/api/v1/admin/products?category_id=0" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"category_id"'
request "/api/v1/admin/inventory" "" "401" "unauthorized"
request "/api/v1/admin/inventory" "$customer_token" "403" "forbidden"
request "/api/v1/admin/inventory/not-a-number" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"'
request "/api/v1/admin/inventory?page=0" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"page"'
request "/api/v1/cart" "" "401" "unauthorized"
request "/api/v1/cart" "$admin_token" "403" "forbidden"
request "/api/v1/cart/items" "$admin_token" "403" "forbidden" "" "POST"
request "/api/v1/cart/items" "$customer_token" "400" "bad_request" "" "POST"
request "/api/v1/cart/items/not-a-number" "$customer_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"' "PATCH"
request "/api/v1/cart/items/not-a-number" "$customer_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"' "DELETE"
request "/api/v1/orders" "" "401" "unauthorized"
request "/api/v1/orders" "$admin_token" "403" "forbidden"
request "/api/v1/orders" "$customer_token" "400" "bad_request" "" "POST"
request "/api/v1/orders/not-a-number" "$customer_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"'
request "/api/v1/orders/not-a-number/cancel" "$customer_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"' "POST"
request "/api/v1/orders?status=bogus" "$customer_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"status"'
request "/api/v1/admin/orders" "" "401" "unauthorized"
request "/api/v1/admin/orders" "$customer_token" "403" "forbidden"
request "/api/v1/admin/orders/not-a-number" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"'
request "/api/v1/admin/orders/not-a-number/status" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"' "PATCH"
request "/api/v1/admin/orders?page=0" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"page"'
request "/api/v1/payments" "" "401" "unauthorized"
request "/api/v1/payments" "$admin_token" "403" "forbidden"
request "/api/v1/payments" "$admin_token" "403" "forbidden" "" "POST"
request "/api/v1/payments" "$customer_token" "400" "bad_request" "" "POST"
request "/api/v1/payments/not-a-number" "$customer_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"'
request "/api/v1/payments/not-a-number/verify" "$customer_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"' "POST"
request "/api/v1/payments/not-a-number/cancel" "$customer_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"' "POST"
request "/api/v1/payments?status=bogus" "$customer_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"status"'
request "/api/v1/admin/payments" "" "401" "unauthorized"
request "/api/v1/admin/payments" "$customer_token" "403" "forbidden"
request "/api/v1/admin/payments/not-a-number" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"'
request "/api/v1/admin/payments/not-a-number/verify" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"id"' "POST"
request "/api/v1/admin/payments?page=0" "$admin_token" "422" "validation_failed" '"field"[[:space:]]*:[[:space:]]*"page"'
request "/api/v1/admin/analytics" "" "401" "unauthorized"
request "/api/v1/admin/analytics" "$customer_token" "403" "forbidden"
