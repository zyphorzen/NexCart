#!/usr/bin/env bash
set -euo pipefail

binary="${1:?backend binary path is required}"
port="${NEXCART_ERROR_SMOKE_PORT:-18081}"
log_file="$(mktemp)"
body_file="$(mktemp)"
server_pid=""
status=""
content_type=""

cleanup() {
    if [[ -n "$server_pid" ]] && kill -0 "$server_pid" 2>/dev/null; then
        kill "$server_pid" 2>/dev/null || true
        wait "$server_pid" 2>/dev/null || true
    fi
    rm -f "$log_file" "$body_file"
}

trap cleanup EXIT

NEXCART_PORT="$port" NEXCART_DB_PASSWORD="${NEXCART_DB_PASSWORD:-test-password}" \
    NEXCART_JWT_SECRET="${NEXCART_JWT_SECRET:-test-jwt-secret-for-smoke-tests-32-chars}" "$binary" >"$log_file" 2>&1 &
server_pid=$!

for _ in $(seq 1 50); do
    if ! kill -0 "$server_pid" 2>/dev/null; then
        cat "$log_file" >&2
        echo "backend exited before serving the error envelope" >&2
        exit 1
    fi

    result="$(curl --silent --output "$body_file" --write-out '%{http_code} %{content_type}' \
        "http://127.0.0.1:${port}/api/v1/__nexcart_missing__" || true)"
    status="${result%% *}"
    content_type="${result#* }"
    if [[ "$status" == "404" ]]; then
        break
    fi

    sleep 0.1
done

if [[ "$status" != "404" ]]; then
    cat "$log_file" >&2
    echo "expected HTTP 404 for an unknown route, received ${status:-no response}" >&2
    exit 1
fi

if [[ "$content_type" != application/json* ]]; then
    echo "expected a JSON content type, received ${content_type:-none}" >&2
    exit 1
fi

if ! grep -Eq '"success"[[:space:]]*:[[:space:]]*false' "$body_file"; then
    cat "$body_file" >&2
    echo "error envelope is missing success=false" >&2
    exit 1
fi

if ! grep -Eq '"code"[[:space:]]*:[[:space:]]*"not_found"' "$body_file"; then
    cat "$body_file" >&2
    echo "error envelope is missing the not_found code" >&2
    exit 1
fi

if ! grep -Eq '"message"[[:space:]]*:[[:space:]]*"[^"]+"' "$body_file"; then
    cat "$body_file" >&2
    echo "error envelope is missing a message" >&2
    exit 1
fi
