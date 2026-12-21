#!/bin/sh
# Builds the core natively and validates its output with real frp releases.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
W=$(mktemp -d); cd "$W"
gcc -Wall -Wextra -o t "$ROOT/tests/test.c" "$ROOT/src/core.c"
./t
for v in 0.72.1 0.51.3; do
  curl -sfL https://github.com/fatedier/frp/releases/download/v$v/frp_${v}_linux_amd64.tar.gz | tar xz
done
N=frp_0.72.1_linux_amd64; O=frp_0.51.3_linux_amd64
for c in frpc frps; do
  echo "== $c"; $N/$c verify -c $c.toml; $N/$c verify -c $c.ini; $O/$c verify -c $c.ini
done
$N/frps verify -c frps_table.toml
