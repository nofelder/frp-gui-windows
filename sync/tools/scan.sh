#!/bin/bash
# per version: detect string "frp<ver>", go version, ini/json tag keys of frpc and frps
cd /tmp/scan
for t in $(cat /tmp/frp/tags.txt); do
  v=${t#v}; [ -s out/$v.txt ] && continue
  mkdir -p out w; rm -rf w/*
  f=frp_${v}_linux_amd64
  curl -sfL --max-time 40 https://github.com/fatedier/frp/releases/download/$t/$f.tar.gz | tar xz -C w 2>/dev/null || { echo "$v FAIL" > out/$v.fail; continue; }
  d=w/$f; { 
    echo "VER $v"
    for b in frpc frps; do
      [ -f $d/$b ] || continue
      echo "BIN $b $(grep -aoE 'frp[0-9]+\.[0-9]+\.[0-9]+' $d/$b | sort -u | tr '\n' ' ')"
      echo "GO $b $(strings -n 5 $d/$b | grep -m1 -oE '^go1\.[0-9]+(\.[0-9]+)?')"
      strings -n 4 $d/$b | grep -oE '(ini|json|toml):"[A-Za-z0-9_]+' | sort -u | sed "s/^/TAG $b /"
    done
  } > out/$v.txt
done
