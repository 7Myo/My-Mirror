#!/usr/bin/env bash
# Run only after all build and validation jobs succeed.
set -euo pipefail
cd "${RELEASE_SOURCE_DIR:-$(dirname "$0")/..}"
mirror_tag=${RELEASE_TAG:?RELEASE_TAG is required}
mirror_repo=${GITHUB_REPOSITORY:?GITHUB_REPOSITORY is required}
[[ "$mirror_tag" == "v$(tr -d '\r\n' < VERSION)" ]]
mirror_assets=(MyMirror.exe MyMirror-Setup-x64.exe MyMirror-Linux-x86_64 MyMirror-Linux-x86_64.flatpak)
if [[ -f dist/dist/MyMirror-Setup-x64.exe ]]; then
    mv dist/dist/MyMirror-Setup-x64.exe dist/MyMirror-Setup-x64.exe
    rmdir dist/dist
fi
for mirror_asset in "${mirror_assets[@]}"; do
    test -s "dist/$mirror_asset"
done
(cd dist && sha256sum "${mirror_assets[@]}" > SHA256SUMS)
# Keep a partial upload private; a failed upload can be retried on this draft.
if mirror_draft=$(gh release view "$mirror_tag" --repo "$mirror_repo" --json isDraft --jq .isDraft 2>/dev/null); then
    if [[ "$mirror_draft" != true ]]; then
        echo "Release $mirror_tag is already public; refusing to replace its assets." >&2
        exit 1
    fi
else
    gh release create "$mirror_tag" --repo "$mirror_repo" --verify-tag --draft \
        --title "My Mirror ${mirror_tag#v}" --notes-file RELEASE_NOTES.md
fi
mirror_uploads=()
for mirror_asset in "${mirror_assets[@]}" SHA256SUMS; do
    mirror_uploads+=("dist/$mirror_asset")
done
gh release upload "$mirror_tag" "${mirror_uploads[@]}" --repo "$mirror_repo" --clobber
mirror_verify=$(mktemp -d)
trap 'rm -rf "$mirror_verify"' EXIT
gh release download "$mirror_tag" --repo "$mirror_repo" --dir "$mirror_verify"
(cd "$mirror_verify" && sha256sum -c SHA256SUMS)
# The Windows updater requires GitHub's SHA-256 asset digest.
mirror_expected="sha256:$(sha256sum dist/MyMirror.exe | cut -d ' ' -f 1)"
mirror_release_api=$(gh release view "$mirror_tag" --repo "$mirror_repo" --json apiUrl --jq .apiUrl)
mirror_digest=$(gh api "$mirror_release_api" --jq '.assets[] | select(.name == "MyMirror.exe") | .digest')
[[ "$mirror_digest" == "$mirror_expected" ]]
gh release edit "$mirror_tag" --repo "$mirror_repo" --draft=false --latest
