#!/bin/bash
# The website of the scores as an app for TrueNAS (24.10 or newer), or for any Docker Compose from 2.23.1 on: one file with everything in it.	truenas.sh MODELS OUT.yaml
# MODELS: as for build.sh. In OUT, the line "source:" needs the name of the disk pool
set -euo pipefail; H=$(realpath "$(dirname "$0")"); mkdir -p "$(dirname "$2")"
inside() { printf '  %s:\n    content: |\n' "$1"; sed -e 's/\$/$$/g' -e 's/^/      /' -e 's/[ \t]*$//'; }	# Compose reads $$ as $
{
cat <<'Y'
# The table of the PPC-Mac-Linux benchmark, as a custom app for TrueNAS.
# One line to change: POOL, three lines below, is the name of your disk pool.
x-results: &results
  type: bind
  source: /mnt/POOL/ppc-benchmark
  target: /results
  bind:
    create_host_path: false

services:
  # Runs once at each start: gives the folder to the user "apps" (568), then ends
  folder:
    image: php:8.5-apache
    user: "0:0"
    network_mode: none
    restart: "no"
    entrypoint: ["sh", "-c", "[ \"$$(stat -c %u:%g /results)\" = 568:568 ] || chown 568:568 /results"]
    volumes:
      - *results
    cap_drop: ["ALL"]
    cap_add: ["CHOWN", "FOWNER"]
    security_opt: ["no-new-privileges:true"]
  page:
    image: php:8.5-apache
    user: "568:568"
    restart: unless-stopped
    depends_on:
      folder:
        condition: service_completed_successfully
    ports:
      - "32081:80"
    environment:
      PPC_SCORES: /results
    volumes:
      - *results
    configs:
      - {source: page, target: /var/www/html/index.php}
      - {source: tests, target: /var/www/html/tests}
      - {source: reference, target: /var/www/html/reference}
      - {source: models, target: /var/www/html/models.txt}
      - {source: apache, target: /etc/apache2/sites-available/000-default.conf}
      - {source: php, target: /usr/local/etc/php/conf.d/ppc-benchmark.ini}
    healthcheck:
      test: ["CMD-SHELL", "test -w /results && curl -fsS -o /dev/null http://127.0.0.1/"]
      interval: 60s
      timeout: 10s
      retries: 3
      start_period: 20s
    cap_drop: ["ALL"]
    security_opt: ["no-new-privileges:true"]
    pids_limit: 100
    mem_limit: 256m
    cpus: 1

configs:
Y
inside apache <<'Y'
# No list of who came: the page promises that no address is kept
ServerName ppc-benchmark
ServerTokens Prod
ServerSignature Off
TraceEnable Off
<VirtualHost *:80>
    DocumentRoot /var/www/html
    ErrorLog /dev/stderr
    CustomLog /dev/null "-"
    LimitRequestBody 10000
    <Directory /var/www/html>
        Options None
        AllowOverride None
        Require all granted
    </Directory>
</VirtualHost>
Y
inside php <<'Y'
expose_php = Off
display_errors = Off
log_errors = On
memory_limit = 64M
Y
tr '\t' '|' < "$H/../tests" | inside tests; inside reference < "$H/../reference"; inside models < "$1"; inside page < "$H/index.php"
} > "$2"; echo "app: $(wc -c < "$2") bytes"
