#!/usr/bin/env bash
# A corrupt download must never be published; a draft must remain retryable.
set -euo pipefail
mirror_root=$(cd "$(dirname "$0")/.." && pwd)
mirror_test=$(mktemp -d)
trap 'rm -rf "$mirror_test"' EXIT
mkdir -p "$mirror_test/app/scripts" "$mirror_test/app/dist/dist" "$mirror_test/bin" "$mirror_test/remote"
cp "$mirror_root/scripts/publish-release.sh" "$mirror_test/app/scripts/"
printf '1.6.0\n' > "$mirror_test/app/VERSION"
printf 'Release notes\n' > "$mirror_test/app/RELEASE_NOTES.md"
for mirror_asset in MyMirror.exe MyMirror-Linux-x86_64 MyMirror-Linux-x86_64.flatpak; do
    printf '%s\n' "$mirror_asset" > "$mirror_test/app/dist/$mirror_asset"
done
printf 'installer\n' > "$mirror_test/app/dist/dist/MyMirror-Setup-x64.exe"
cat > "$mirror_test/bin/gh" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
case "$1 $2" in
    'release view')
        test -f "$MIRROR_TEST_REMOTE/draft" || exit 1
        case "$*" in
            *'--json isDraft'*) echo true;;
            *'--json apiUrl'*) echo 'https://api.github.com/repos/example/mirror/releases/1';;
            *) exit 1;;
        esac;;
    'release create') touch "$MIRROR_TEST_REMOTE/draft";;
    'release upload')
        for value in "$@"; do
            if [[ "$value" == dist/* ]]; then cp "$value" "$MIRROR_TEST_REMOTE/"; fi
        done;;
    'release download')
        while [[ "$1" != --dir ]]; do shift; done
        mirror_output=$2
        for value in "$MIRROR_TEST_REMOTE/"*; do
            [[ "$value" == */draft ]] || cp "$value" "$mirror_output/"
        done
        if [[ "${MIRROR_TEST_CORRUPT:-0}" == 1 ]]; then echo corrupt >> "$mirror_output/MyMirror.exe"; fi;;
    'api '*)
        [[ "$2" == https://api.github.com/repos/example/mirror/releases/1 ]]
        printf 'sha256:%s\n' "$(sha256sum "$MIRROR_TEST_REMOTE/MyMirror.exe" | cut -d ' ' -f 1)";;
    'release edit') touch "$MIRROR_TEST_REMOTE/published";;
    *) echo "Unexpected gh call: $*" >&2; exit 1;;
esac
MOCK
chmod +x "$mirror_test/bin/gh"
export PATH="$mirror_test/bin:$PATH" RELEASE_TAG=v1.6.0 GITHUB_REPOSITORY=example/mirror
export MIRROR_TEST_REMOTE="$mirror_test/remote"
if MIRROR_TEST_CORRUPT=1 bash "$mirror_test/app/scripts/publish-release.sh" > "$mirror_test/corrupt.log" 2>&1; then
    echo 'Corrupt release incorrectly accepted' >&2
    exit 1
fi
grep -Fq "MyMirror.exe: FAILED" "$mirror_test/corrupt.log"
test -f "$mirror_test/remote/draft"
test ! -f "$mirror_test/remote/published"
RELEASE_SOURCE_DIR="$mirror_test/app" bash "$mirror_root/scripts/publish-release.sh"
test -f "$mirror_test/remote/published"
echo 'Release staging, integrity failure and draft retry OK'
