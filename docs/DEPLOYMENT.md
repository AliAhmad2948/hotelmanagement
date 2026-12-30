# Online Deployment Guide — Render (Free) + TiDB Cloud Starter

This guide explains how to deploy the **Harborview Hotel Management System** online for free using **Docker**, **Apache2 + C++ CGI**, and **TiDB Cloud Starter**, while keeping your existing local Windows XAMPP + `run.bat` workflow completely unchanged.

---

## Files Added for Linux Cloud Deployment

| File | Purpose |
| --- | --- |
| `Dockerfile` | Multi-stage Debian Bookworm build: compiles `backend/main.cpp` + `backend/database.cpp` with `g++` + `libmariadb-dev`, then runs a minimal `apache2` + `libmariadb3` + `ca-certificates` + `mariadb-client` runtime. |
| `docker/apache-hotel.conf` | Configures Apache `mpm_prefork` (tuned for 512 MB RAM), serves `frontend/` at `/` and `/hotel-management/`, runs `/cgi-bin/hotel.cgi`, and passes DB env vars via `PassEnv`. |
| `docker/entrypoint.sh` | Updates Apache to listen on `$PORT`, validates non-secret settings (never logs `DB_PASS`), verifies the CA file exists when TLS is enabled, and optionally runs `init_db.sh` only if `AUTO_INIT_DB=true`. |
| `docker/init_db.sh` | Safe TiDB/MySQL initializer using strict TLS verification (`--ssl-ca=... --ssl-verify-server-cert`). Applies `schema.sql` (`CREATE TABLE IF NOT EXISTS`) and imports `sample_data.sql` **only** if `rooms` has `0` rows. |
| `render.yaml` | Render Blueprint pre-configured for the **Free** Docker plan with `DB_PASS` marked `sync: false`. |
| `.dockerignore` | Excludes `.git`, Windows `backend/hotel.cgi`, `build.bat`, `run.bat`, docs, and secret files from the Docker build context. |
| `.gitignore` | Prevents accidentally committing `.env`, certificates, keys, and build artifacts. |

---

## Environment Variables Required on Render

| Variable | Value | Secret? |
| --- | --- | --- |
| `DB_HOST` | `gateway01.ap-northeast-1.prod.aws.tidbcloud.com` | No |
| `DB_PORT` | `4000` | No |
| `DB_USER` | `2Knwi6Cg2gNLpyH.root` | No |
| `DB_PASS` | *(Enter your TiDB Cloud password in Render Dashboard)* | **Yes** |
| `DB_NAME` | `hotel_management` | No |
| `DB_SSL` | `true` | No |
| `DB_SSL_CA` | `/etc/ssl/certs/ca-certificates.crt` | No |
| `AUTO_INIT_DB` | `false` *(set to `true` only once on a brand-new empty DB, or run `init_db.sh` manually)* | No |

> **Security:** Certificate verification is always enforced (`MYSQL_OPT_SSL_VERIFY_SERVER_CERT = 1` + `CLIENT_SSL` in C++ and `--ssl-verify-server-cert` in `init_db.sh`). Your database password is never stored in code or Git.

---

## Step-by-Step Deployment on Render (Free Tier)

1. Push the new deployment files to `https://github.com/AliAhmad2948/hotelmanagement`.
2. Sign in to **Render** (free account) → **New +** → **Web Service** (or **Blueprint** to auto-read `render.yaml`).
3. Connect the `AliAhmad2948/hotelmanagement` repository.
4. Select **Runtime: Docker**, **Instance Type: Free (512 MB RAM)**.
5. Set the environment variables above, entering your real TiDB Cloud password only in Render's **`DB_PASS`** secret field.
6. Wait for the Docker build and deploy to complete.

### One-Time Safe Database Import (Does Not Overwrite Existing Data)
Choose either option:
- **Option A (recommended):** In TiDB Cloud SQL Editor, run `database/schema.sql` and (only if the DB is empty) `database/sample_data.sql`.
- **Option B (via Render Shell / container):** Set `AUTO_INIT_DB=true` for **one** initial deploy on an empty DB (then switch back to `false`), or run `/usr/local/bin/init_db.sh` once inside a container shell. The script checks `SELECT COUNT(*) FROM rooms;` and skips `sample_data.sql` if any rows already exist.

---

## Local Docker Test Commands (When Docker Desktop Is Installed)

```bash
# Build image
docker build -t harborview-hotel .

# Run locally against TiDB Cloud (never commit the real password!)
docker run --rm -p 8080:8080 \
  -e PORT=8080 \
  -e DB_HOST=gateway01.ap-northeast-1.prod.aws.tidbcloud.com \
  -e DB_PORT=4000 \
  -e DB_USER=2Knwi6Cg2gNLpyH.root \
  -e DB_PASS="YOUR_TIDB_PASSWORD" \
  -e DB_NAME=hotel_management \
  -e DB_SSL=true \
  -e DB_SSL_CA=/etc/ssl/certs/ca-certificates.crt \
  harborview-hotel
```

Open `http://localhost:8080/` and `http://localhost:8080/cgi-bin/hotel.cgi?action=dashboard`.

---

## Render Free Tier (512 MB RAM) Assessment

- **Expected memory usage:** `apache2` (`mpm_prefork` tuned to `StartServers 2`, `MaxRequestWorkers 10`) typically uses ~15–40 MB RAM; each short-lived `hotel.cgi` process uses ~3–8 MB RAM and exits after serving the request.
- **Fit:** Well within 512 MB RAM for a university demonstration site.
- **Free-tier caveat:** Render free web services spin down after inactivity, so the first request after sleep takes ~30–60 seconds to wake up.
- **Honest verification note:** Because Docker is **not installed** on this Windows machine, the Linux Docker build itself has **not yet been executed locally** — verify the first Docker build on Docker Desktop or directly in Render's build logs.

---

## TiDB / MySQL Compatibility Summary

All SQL statements in `database/schema.sql`, `database/sample_data.sql`, and `backend/database.cpp` were reviewed for TiDB Cloud Starter compatibility:
- `CREATE DATABASE IF NOT EXISTS`, `USE`, `CREATE TABLE IF NOT EXISTS` — compatible.
- `INT AUTO_INCREMENT PRIMARY KEY`, `UNIQUE`, `DECIMAL(10, 2)`, `DATE`, `VARCHAR` — compatible.
- `FOREIGN KEY` and `ON DELETE CASCADE` — compatible on TiDB Cloud Starter (foreign keys enabled by default).
- `SELECT COUNT(*)`, `ORDER BY`, `INSERT`, `UPDATE`, `DELETE`, `JOIN`, and `mysql_insert_id()` — all compatible.
- Note: On distributed TiDB, `AUTO_INCREMENT` IDs may jump (e.g., `1, 30001`), which is normal and does not affect any feature in this app.
