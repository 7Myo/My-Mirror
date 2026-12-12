#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mirror_version=$(tr -d '\r\n' < VERSION)
[[ "$mirror_version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
grep -Fq "public const string Current = \"$mirror_version\";" AppUpdate.cs
grep -Fxq "#define AppVersion \"$mirror_version\"" installer/MyMirror.iss
printf 'Release versions agree: %s\n' "$mirror_version"
