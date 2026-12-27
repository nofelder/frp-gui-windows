#!/bin/sh
# Builds the core natively and validates its output with real frp releases.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
W=$(mktemp -d); cd "$W"
gcc -Wall -Wextra -o t "$ROOT/tests/test.c" "$ROOT/src/core.c" "$ROOT/src/fv.c"
./t
for v in 0.72.1 0.51.3; do
  curl -sfL https://github.com/fatedier/frp/releases/download/v$v/frp_${v}_linux_amd64.tar.gz | tar xz
done
N=frp_0.72.1_linux_amd64; O=frp_0.51.3_linux_amd64
for c in frpc frps; do
  echo "== $c"; $N/$c verify -c $c.toml; $N/$c verify -c $c.ini; $O/$c verify -c $c.ini
done
$N/frps verify -c frps_table.toml
# version detection on real binaries of several versions and platforms
gcc -O2 -w -o fvtest "$ROOT/tests/fvtest.c" "$ROOT/src/fv.c"
mkdir bins
for spec in 0.21.0:linux_amd64 0.35.1:linux_amd64 0.51.3:linux_mipsle 0.55.1:linux_arm64 0.61.2:linux_amd64 0.72.1:linux_mipsle; do
  v=${spec%:*}; p=${spec#*:}; mkdir bins/${v}_$p
  curl -sfL https://github.com/fatedier/frp/releases/download/v$v/frp_${v}_$p.tar.gz | tar xz --strip-components=1 -C bins/${v}_$p --wildcards '*/frpc' '*/frps'
done
./fvtest bins | tee fv.log; grep -q "truth inside class 12," fv.log
