#!/usr/bin/env bash
set -euo pipefail

binary="${1:?backend binary path is required}"
port="${NEXCART_SMOKE_PORT:-18080}"
log_file="$(mktemp)"
server_pid=""

cleanup() {
    if [[ -n "$server_pid" ]] && kill -0 "$server_pid" 2>/dev/null; then
        kill "$server_pid" 2>/dev/null || true
        wait "$server_pid" 2>/dev/null || true
    fi
    rm -f "$log_file"
}

trap cleanup EXIT

NEXCART_PORT="$port" NEXCART_DB_PASSWORD="${NEXCART_DB_PASSWORD:-test-password}" \
    NEXCART_JWT_SECRET="${NEXCART_JWT_SECRET:-test-jwt-secret-for-smoke-tests-32-chars}" "$binary" >"$log_file" 2>&1 &
server_pid=$!

for _ in $(seq 1 50); do
    if ! kill -0 "$server_pid" 2>/dev/null; then
        cat "$log_file" >&2
        echo "backend exited before accepting HTTP requests" >&2
        exit 1
    fi

    status="$(curl --silent --output /dev/null --write-out '%{http_code}' "http://127.0.0.1:${port}/" || true)"
    if [[ "$status" =~ ^[1-5][0-9][0-9]$ ]]; then
        exit 0
    fi

    sleep 0.1
done

cat "$log_file" >&2
echo "backend did not accept HTTP requests on port ${port}" >&2
exit 1
