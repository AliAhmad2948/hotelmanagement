#!/bin/sh
# =====================================================================
# Container Entrypoint for Harborview Hotel Management System
# - Configures Apache to listen on $PORT (required by Render / cloud hosts)
# - Validates required env vars WITHOUT printing DB_PASS
# - Optionally runs safe schema/sample import when AUTO_INIT_DB=true
# =====================================================================
set -eu

PORT="${PORT:-8080}"
DB_HOST="${DB_HOST:-}"
DB_PORT="${DB_PORT:-4000}"
DB_USER="${DB_USER:-}"
DB_NAME="${DB_NAME:-hotel_management}"
DB_SSL="${DB_SSL:-true}"
DB_SSL_CA="${DB_SSL_CA:-/etc/ssl/certs/ca-certificates.crt}"
AUTO_INIT_DB="${AUTO_INIT_DB:-false}"

# Validate PORT is numeric
case "$PORT" in
    ''|*[!0-9]*)
        echo "[ERROR] Invalid PORT value: $PORT" >&2
        exit 1
        ;;
esac

# Update Apache Listen port and VirtualHost port
cat > /etc/apache2/ports.conf <<EOF
Listen ${PORT}
EOF
sed -i "s/__PORT__/${PORT}/g" /etc/apache2/sites-available/000-default.conf

# Non-secret configuration summary
echo "[START] Harborview Hotel Management System"
echo "[START] Listening on port: ${PORT}"
echo "[START] DB_HOST: ${DB_HOST:-<not set>}"
echo "[START] DB_PORT: ${DB_PORT}"
echo "[START] DB_NAME: ${DB_NAME}"
echo "[START] DB_SSL:  ${DB_SSL}"
echo "[START] DB_SSL_CA: ${DB_SSL_CA}"

if [ "${DB_SSL}" = "true" ] || [ "${DB_SSL}" = "1" ]; then
    if [ ! -f "${DB_SSL_CA}" ]; then
        echo "[ERROR] TLS CA certificate file not found: ${DB_SSL_CA}" >&2
        exit 1
    fi
fi

if [ -z "${DB_HOST}" ] || [ -z "${DB_USER}" ] || [ -z "${DB_PASS:-}" ]; then
    echo "[WARN] One or more DB environment variables (DB_HOST, DB_USER, DB_PASS) are not set." >&2
    echo "[WARN] The website will load, but API calls will fail until configured." >&2
fi

# Safe database initialization ONLY when explicitly enabled
if [ "${AUTO_INIT_DB}" = "true" ] || [ "${AUTO_INIT_DB}" = "1" ]; then
    echo "[START] AUTO_INIT_DB=true -> running safe schema/sample check..."
    /usr/local/bin/init_db.sh || {
        echo "[WARN] Safe DB initialization failed. Continuing to start Apache." >&2
    }
fi

# Verify Apache configuration before launching
apache2ctl configtest

exec apache2ctl -D FOREGROUND
