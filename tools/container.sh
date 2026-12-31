#!/bin/sh
set -eu
export DEBIAN_FRONTEND=noninteractive LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=946684800
apt-get update -qq
apt-get install -y --no-install-recommends g++ python3 curl ca-certificates libisl23 libmpc3
mkdir /tmp/m
while read -r hash path; do
  curl --fail --silent --show-error --location --retry 3 "https://deb.debian.org/debian/$path" -o /tmp/package.deb
  echo "$hash  /tmp/package.deb" | sha256sum -c -
  dpkg-deb -x /tmp/package.deb /tmp/m
done < /src/tools/mingw.sha256
export PATH="/tmp/m/usr/bin:$PATH"
cd /src
g++ -std=c++17 -Wall -Wextra tests.cpp -o /tmp/tests
/tmp/tests
for pass in first second; do
  mkdir "/tmp/$pass"
  cp -R /src/. "/tmp/$pass/"
  (cd "/tmp/$pass" && sh build.sh)
  python3 tools/package.py /src "/tmp/$pass" "/tmp/$pass/output"
done
diff -qr /tmp/first/output /tmp/second/output
cp /tmp/first/output/* /out/
