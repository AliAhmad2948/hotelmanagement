#!/bin/sh
# =====================================================================
# Safe TiDB Cloud / MySQL Database Initialization Script
# - Applies database/schema.sql (uses CREATE TABLE IF NOT EXISTS)
# - Imports database/sample_data.sql ONLY when rooms table has 0 rows
# - Never drops tables or overwrites existing online records
# - Always verifies TLS certificate using DB_SSL_CA (never skips verify)
# =====================================================================
set -eu

DB_HOST="${DB_HOST:-}"
DB_PORT="${DB_PORT:-4000}"
DB_USER="${DB_USER:-}"
DB_PASS="${DB_PASS:-}"
DB_NAME="${DB_NAME:-hotel_management}"
DB_SSL_CA="${DB_SSL_CA:-/etc/ssl/certs/ca-certificates.crt}"
SCHEMA_FILE="/app/database/schema.sql"
SAMPLE_FILE="/app/database/sample_data.sql"

if [ -z "$DB_HOST" ] || [ -z "$DB_USER" ] || [ -z "$DB_PASS" ]; then
    echo "[ERROR] DB_HOST, DB_USER, and DB_PASS environment variables are required." >&2
    exit 1
fi

if [ ! -f "$DB_SSL_CA" ]; then
    echo "[ERROR] CA certificate file not found: $DB_SSL_CA" >&2
    exit 1
fi

# Pass password via MYSQL_PWD so it does not appear in process args
export MYSQL_PWD="$DB_PASS"

SSL_ARGS="--ssl-ca=${DB_SSL_CA} --ssl-verify-server-cert"
CONN_ARGS="-h ${DB_HOST} -P ${DB_PORT} -u ${DB_USER} ${SSL_ARGS}"

echo "[DB-INIT] Creating database/tables if they do not exist (schema.sql)..."
mysql $CONN_ARGS < "$SCHEMA_FILE"

ROOM_COUNT="$(mysql $CONN_ARGS -N -B -e "SELECT COUNT(*) FROM \`${DB_NAME}\`.rooms;")"
echo "[DB-INIT] Existing rooms count in ${DB_NAME}: ${ROOM_COUNT}"

if [ "$ROOM_COUNT" = "0" ]; then
    echo "[DB-INIT] Database is empty -> importing sample_data.sql..."
    mysql $CONN_ARGS "$DB_NAME" < "$SAMPLE_FILE"
    echo "[DB-INIT] Sample data imported."
else
    echo "[DB-INIT] Existing data detected -> skipping sample_data.sql (no records overwritten)."
fi

unset MYSQL_PWD
echo "[DB-INIT] Done."
