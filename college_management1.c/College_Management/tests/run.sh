#!/bin/sh
set -eu
exe="${CMS_TEST_EXE:-build/college_sqlite}"
db="$(mktemp -t college-test.XXXXXX)"
trap 'rm -f "$db"' EXIT HUP INT TERM
export CMS_SQLITE_PATH="$db"
"$exe" init
"$exe" demo
"$exe" verify
"$exe" module-test all
