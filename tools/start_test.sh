#!/bin/bash
# Starts a finished GEM-Selektor package and checks that it keeps running (Linux and macOS).
# Usage: start_test.sh <program> [<folder to hide>]
# The folder to hide is the conda environment of the build: the program must work with the libraries of its package.
# On Linux, run it under xvfb-run when the machine has no screen.
program=$1; hide=$2
[ -x "$program" ] || { echo "::error::no program $program"; exit 1; }
work=$(mktemp -d); user=$work/gems; log=$work/log.txt
pid=
cleanup() {
    [ -n "$pid" ] && kill -9 "$pid" 2>/dev/null
    [ -n "$hide" ] && [ -d "$hide.hidden" ] && mv "$hide.hidden" "$hide"
    rm -rf "$work"
}
trap cleanup EXIT
if [ -n "$hide" ]; then mv "$hide" "$hide.hidden" || exit 1; fi

# only the basic settings: no library paths and no conda variables
env -i HOME="$work" PATH=/usr/bin:/bin LANG=en_US.UTF-8 DISPLAY="$DISPLAY" XAUTHORITY="$XAUTHORITY" TMPDIR="${TMPDIR:-/tmp}" \
    "$program" -d -u "$user" > "$log" 2>&1 &
pid=$!
running() { kill -0 "$pid" 2>/dev/null; }

# the program writes this file after it has read its settings and projects; the main window opens after that
settings=$user/projects/gemsdbf.conf
for _ in $(seq 120); do [ -f "$settings" ] && break; running || break; sleep 1; done
started=no; [ -f "$settings" ] && started=yes && sleep 10
ended=no; code=none
if ! running; then ended=yes; wait "$pid"; code=$?; pid=; fi
tail -n 40 "$log"
if [ $started = no ] || [ $ended = yes ]; then
    echo "::error::GEM-Selektor did not start (settings written: $started, ended by itself: $ended, exit code: $code)"
    exit 1
fi
echo "GEM-Selektor started and kept running"
