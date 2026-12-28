#!/bin/sh
# Tangzlol-FPV Mod: builds the site as it is deployed (wrangler.tangzlol.jsonc) into host/web/deploy:
# the Thai edition under /TinkerGlassModTangzlolFPV and the English one under /TinkerGlassModTangzlolFPV/en,
# both with the same mod bundle. Run from the repository root in Git Bash, on a clean, pushed commit:
#   VITE_TZ_REPO=<public source URL> sh host/web/build-tangzlol.sh
# It deploys nothing. build-tangzlol-test.sh sets TZ_BASE, TZ_OUT and TZ_API (empty: no tester count) for a test page,
# and TZ_MAIN, the live site's path, which each edition's test banner links back to (its own language).
set -eu
# Git Bash: keep the base paths (arguments and VITE_TZ_* variables) as written (not turned into C:/Program Files/Git/...), but convert the rest, such as the
# path of the script node starts (MSYS_NO_PATHCONV=1 broke that: node got /c/Users/...)
cd "$(dirname "$0")/../.."
BASE=${TZ_BASE:-/TinkerGlassModTangzlolFPV}
# the tester count's API (worker/testers.ts), one for both editions
export VITE_TZ_API=${TZ_API-$BASE/api}
[ -n "${VITE_TZ_REPO:-}" ] || { echo "VITE_TZ_REPO is not set (AGPL: the site must link its source)"; exit 1; }
[ -z "$(git status --porcelain)" ] || { echo "the working tree is not clean"; exit 1; }
WEB=host/web
OUT=${TZ_OUT:-$WEB/deploy}
ZIP=$WEB/deploy-bundle.zip   # a path inside the repository: /tmp paths are unusable for the Windows node
trap 'rm -f "$ZIP"' EXIT
rm -rf "$OUT"; mkdir -p "$OUT$BASE/en"
[ -z "${TZ_MAIN:-}" ] || export VITE_TZ_TEST_MAIN=$TZ_MAIN/
MSYS2_ARG_CONV_EXCL="--base=;--lang-other=" MSYS2_ENV_CONV_EXCL=VITE_TZ_ node bin/tg.js web --build --with-mods --base=$BASE --lang=th --lang-other=$BASE/en
cp "$WEB/static/bundle/tinkerglass.zip" "$ZIP"
cp -r "$WEB/build/." "$OUT$BASE/"
mv "$OUT$BASE/_headers" "$OUT/_headers"
mv "$OUT$BASE/_redirects" "$OUT/_redirects"
[ -z "${TZ_MAIN:-}" ] || export VITE_TZ_TEST_MAIN=$TZ_MAIN/en/
MSYS2_ARG_CONV_EXCL="--base=;--lang-other=" MSYS2_ENV_CONV_EXCL=VITE_TZ_ node bin/tg.js web --build --with-mods --bundle="$ZIP" --base=$BASE/en --lang=en --lang-other=$BASE
cp -r "$WEB/build/." "$OUT$BASE/en/"
cat "$OUT$BASE/en/_redirects" >> "$OUT/_redirects"
rm "$OUT$BASE/en/_headers" "$OUT$BASE/en/_redirects"   # /TinkerGlassModTangzlolFPV/* in _headers covers /en
cmp "$OUT$BASE/bundle/tinkerglass.zip" "$OUT$BASE/en/bundle/tinkerglass.zip"
echo "both editions in $OUT"
[ -n "${TZ_OUT:-}" ] || echo "deploy: (cd $WEB && wrangler deploy --config wrangler.tangzlol.jsonc)"
