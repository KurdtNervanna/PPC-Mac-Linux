#!/bin/bash
# In WSL: run one of these scripts in the build container (its folder is ~/xnux86/ppc/g5l here, /w/ppc/g5l there).
# in.sh SCRIPT [ARGS]; the log is ~/xnux86/ppc/g5l/logs/SCRIPT.log
set -u
H=$(cd "$(dirname "$0")/.." && pwd); W=~/xnux86/ppc/g5l; mkdir -p $W/logs $W/proj; docker start xnux86 > /dev/null
rm -rf $W/proj/live $W/proj/kernel; cp -r "$H/build" "$H/kernel" "$H/live" $W/proj/
s=$1; shift; r=bash; case $s in *.py) r="python3 -I";; esac
docker exec -e JOBS -e T -e ARGS -w /w/ppc/g5l xnux86 $r /w/ppc/g5l/proj/build/$s "$@" > $W/logs/$s.log 2>&1; rc=$?
tail -n ${TAIL:-40} $W/logs/$s.log; echo "== $s exit $rc"; exit $rc
