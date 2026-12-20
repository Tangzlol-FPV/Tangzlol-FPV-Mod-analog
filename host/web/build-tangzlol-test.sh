#!/bin/sh
# Tangzlol-FPV Mod: a test page for co-developers, apart from the live site. Each version gets its own path,
#   /TinkerGlassModTangzlolFPV/test/<version>/   (Thai; English under .../en/)
# and its own Worker, so a test page never changes the live site or another test page; removing one is
# `wrangler delete --config <its wrangler.jsonc>`. Those routes are more specific than the live site's
# /TinkerGlassModTangzlolFPV/*, so Cloudflare sends only them to the test Worker. Nothing links to a test page,
# and it asks search engines not to list it; anyone with the link can still open it.
# Run from the repository root in Git Bash, on a clean commit that is pushed to the public source:
#   VITE_TZ_REPO=<public source URL> sh host/web/build-tangzlol-test.sh <version> "<label>"
# e.g. sh host/web/build-tangzlol-test.sh 0.3.6-1 "analog 0.3.6-1.native"
# It writes host/web/deploy-test/<version>/ (assets and wrangler.jsonc) and deploys nothing:
#   (cd host/web/deploy-test/<version> && wrangler deploy)
set -eu
cd "$(dirname "$0")/../.."
VER=${1:-}
LABEL=${2:-$VER}
case "$VER" in ""|*[!0-9A-Za-z.-]*|.*) echo "usage: build-tangzlol-test.sh <version: letters, digits, . and -> [label]"; exit 1;; esac
[ -n "${VITE_TZ_REPO:-}" ] || { echo "VITE_TZ_REPO is not set (AGPL: the page must link its source)"; exit 1; }
[ -z "$(git status --porcelain)" ] || { echo "the working tree is not clean"; exit 1; }
HEAD=$(git rev-parse HEAD)
# AGPL: the page links the source of this very commit, so it must be on the public remote before the build
[ -n "$(git branch -r --contains "$HEAD")" ] || { echo "commit $HEAD is not pushed"; exit 1; }
MAIN=/TinkerGlassModTangzlolFPV
BASE=$MAIN/test/$VER
DIR=host/web/deploy-test/$VER
export VITE_TZ_TEST="$LABEL"
export VITE_TZ_TEST_SOURCE="${VITE_TZ_REPO%/}/tree/$HEAD"
TZ_BASE=$BASE TZ_OUT=$DIR/assets TZ_API= TZ_MAIN=https://tangzlol-fpv.com$MAIN sh host/web/build-tangzlol.sh
# a Worker name: lower case, digits and -
NAME=tinkerglass-mod-tangzlol-fpv-test-$(printf %s "$VER" | tr 'A-Z.' 'a-z-')
cat > "$DIR/wrangler.jsonc" <<EOF
// test page $LABEL at $BASE (written by host/web/build-tangzlol-test.sh from $HEAD; static assets only)
{
  "name": "$NAME",
  "compatibility_date": "2026-12-03",
  "assets": { "directory": "./assets" },
  "workers_dev": false,
  "preview_urls": false,
  "routes": [
    { "pattern": "tangzlol-fpv.com$BASE", "zone_name": "tangzlol-fpv.com" },
    { "pattern": "tangzlol-fpv.com$BASE/*", "zone_name": "tangzlol-fpv.com" }
  ]
}
EOF
echo "test page in $DIR; deploy: (cd $DIR && wrangler deploy)"
