#!/bin/sh
# Run from a Git checkout. Never include local files or credentials in the build.
set -eu
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
git archive --format=tar HEAD > "$root/src.tar"
mkdir "$root/src"
tar -xf "$root/src.tar" -C "$root/src"
mkdir "$root/out"
docker run --rm --platform linux/amd64 -v "$root/src:/src:ro" -v "$root/out:/out" \
  debian:trixie-slim sh /src/tools/container.sh
mkdir -p dist
# Keep unexpected files from being published alongside a fresh release.
if [ -n "$(ls -A dist)" ]; then echo 'Use an empty dist directory.' >&2; exit 1; fi
cp -R "$root/out/." dist/
(cd dist && sha256sum -c SHA256SUMS)
