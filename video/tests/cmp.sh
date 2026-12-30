#!/bin/bash
# cmp.sh A B: which clips differ, and in how many frames
cd /w/ppc/g5l/video/dec; s=0; for f in $1/*.md5; do c=$(basename $f .md5); [ -s $2/$c.md5 ] || { echo "  NOT THERE: $2/$c"; continue; }; if cmp -s $f $2/$c.md5; then s=$((s+1)); else echo "  differs: $c, $(diff <(awk '{print $NF}' $f) <(awk '{print $NF}' $2/$c.md5) | grep -c '^<') of $(wc -l < $f)"; fi; done; echo "$1 / $2: $s the same of $(ls $1/*.md5 | wc -l)"
