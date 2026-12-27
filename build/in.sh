#!/bin/bash
# In WSL: run one of these scripts in the build container (its folder is ~/project0G/ppc/g5l here, /w/ppc/g5l there).
# in.sh SCRIPT [ARGS]; the log is ~/project0G/ppc/g5l/logs/SCRIPT.log
# The container is called project0G; BOX=NAME in front takes another one.
set -u
H=$(cd "$(dirname "$0")/.." && pwd); W=~/project0G/ppc/g5l; mkdir -p $W/logs $W/proj; B=${BOX:-project0G}; docker start $B > /dev/null
rm -rf $W/proj/live $W/proj/kernel; cp -r "$H/build" "$H/kernel" "$H/live" $W/proj/
s=$1; shift; r=bash; case $s in *.py) r="python3 -I";; esac
docker exec -e JOBS -e T -e ARGS -w /w/ppc/g5l $B $r /w/ppc/g5l/proj/build/$s "$@" > $W/logs/$s.log 2>&1; rc=$?
tail -n ${TAIL:-40} $W/logs/$s.log; echo "== $s exit $rc"; exit $rc
