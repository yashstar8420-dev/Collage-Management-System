#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
case "${CMS_DB_NAME:-college_lab}" in college_lab|college_lab_*) ;; *) echo 'Use a private college_lab database.' >&2; exit 1 ;; esac
make mysql
echo "Use a new, empty fictional lab database. This demo does not clear existing records."
printf 'Type DEMO to proceed: '
read -r answer
[ "$answer" = DEMO ] || exit 0
build/college_mysql init
build/college_mysql demo
build/college_mysql verify
build/college_mysql module-test all
build/college_mysql menu
