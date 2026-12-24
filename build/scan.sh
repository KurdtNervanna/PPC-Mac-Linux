#!/bin/bash
# In the container: scan.c over every file of G4 Linux's system, seven at a time. The result: g5l/scan.txt
set -eo pipefail
pkill -f 'proj/build/scan\.py' || true
cd /w/ppc/g5l; gcc -O2 -o scan proj/build/scan.c; cd sys
time find . -xdev -type f -size +51c ! -path './lib/modules/*' ! -path './boot/*' -print0 | xargs -0 -P7 -n64 ../scan > ../scan.raw
grep -c '^P$' ../scan.raw | sed 's/$/ PowerPC programs and libraries looked at/'; grep -v '^P$' ../scan.raw | sort > ../scan.txt; cut -c1-230 ../scan.txt; echo SCAN_OK
