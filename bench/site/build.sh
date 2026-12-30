#!/bin/bash
# The website of the scores, ready to be copied to a web server.	build.sh MODELS OUT
# MODELS: the system's list of all Macs, /usr/share/ppc/models.txt (system/disc.sh puts it together). OUT: a new or an earlier folder; the results in it stay
set -euo pipefail; H=$(realpath "$(dirname "$0")"); mkdir -p "$2/results"; cp "$H/index.php" "$H/../tests" "$H/../reference" "$2/"; cp "$1" "$2/models.txt"
printf 'Require all denied\n' > "$2/results/.htaccess"; echo "site: $(grep -c '^[A-Z]' "$2/models.txt") Macs, $(grep -c '	' "$2/tests") tests"
