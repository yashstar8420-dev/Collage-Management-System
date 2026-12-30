#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
make local
case "${1:-demo}" in
  demo|tests)
    db="$(mktemp "$PWD/build/college_demo_XXXXXXXX.db")"
    export CMS_SQLITE_PATH="$db"
    printf 'Local fictional demo database: %s\n' "$db"
    build/college_local init
    build/college_local demo
    build/college_local verify
    build/college_local module-test all
    printf '%s\n' "$db" > build/last-local-db.txt
    [ "${1:-demo}" = tests ] || build/college_local menu
    ;;
  menu|verify)
    [ -f build/last-local-db.txt ] || { echo 'Run the fresh demo first.' >&2; exit 1; }
    CMS_SQLITE_PATH="$(cat build/last-local-db.txt)"
    export CMS_SQLITE_PATH
    [ -f "$CMS_SQLITE_PATH" ] || { echo 'Previous local database file missing.' >&2; exit 1; }
    build/college_local "$1"
    ;;
  *) echo 'Usage: sh scripts/run-local.sh [demo|menu|verify|tests]' >&2; exit 2 ;;
esac
