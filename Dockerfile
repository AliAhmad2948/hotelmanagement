# =====================================================================
# Harborview Hotel Management System - Linux Docker Deployment
# Multi-stage build: compiles C++ CGI backend, then runs slim Apache2
# =====================================================================

# ---------- Stage 1: Build C++ CGI Backend ----------
FROM debian:bookworm-slim AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
        g++ \
        libmariadb-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY backend/main.cpp backend/database.cpp backend/database.h ./backend/

RUN g++ -std=c++17 -O2 -Wall \
        backend/main.cpp backend/database.cpp \
        -I/usr/include/mariadb -lmariadb \
        -o /src/hotel.cgi

# ---------- Stage 2: Minimal Apache + CGI Runtime ----------
FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
        apache2 \
        libmariadb3 \
        ca-certificates \
        mariadb-client \
    && rm -rf /var/lib/apt/lists/*

# Switch to mpm_prefork (simple and low-memory for mod_cgi) and enable CGI
RUN a2dismod mpm_event mpm_worker || true \
    && a2enmod mpm_prefork cgi headers

# Tune Apache for small containers (Render free tier: 512 MB RAM)
COPY docker/apache-hotel.conf /etc/apache2/sites-available/000-default.conf

# Deploy static frontend (HTML, CSS, JS)
RUN mkdir -p /var/www/html/hotel-management
COPY frontend/ /var/www/html/hotel-management/

# Deploy compiled Linux C++ CGI backend
COPY --from=builder /src/hotel.cgi /usr/lib/cgi-bin/hotel.cgi
RUN chmod 755 /usr/lib/cgi-bin/hotel.cgi

# Copy SQL files and safe initialization script (does not overwrite existing data)
COPY database/schema.sql database/sample_data.sql /app/database/
COPY docker/init_db.sh /usr/local/bin/init_db.sh
COPY docker/entrypoint.sh /usr/local/bin/entrypoint.sh
RUN chmod 755 /usr/local/bin/init_db.sh /usr/local/bin/entrypoint.sh

# Default environment variables (DB_PASS must be supplied securely at runtime)
ENV PORT=8080 \
    DB_HOST="" \
    DB_PORT=4000 \
    DB_USER="" \
    DB_PASS="" \
    DB_NAME=hotel_management \
    DB_SSL=true \
    DB_SSL_CA=/etc/ssl/certs/ca-certificates.crt \
    AUTO_INIT_DB=false

EXPOSE 8080

CMD ["/usr/local/bin/entrypoint.sh"]
