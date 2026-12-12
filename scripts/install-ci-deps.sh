#!/usr/bin/env bash
# GitHub Ubuntu runners include unrelated third-party package repositories.
# Use Ubuntu's signed sources for this project's distribution dependencies.
set -euo pipefail
if (( $# == 0 )); then
    echo 'Usage: install-ci-deps.sh PACKAGE...' >&2
    exit 2
fi
if [[ -f /etc/apt/sources.list.d/ubuntu.sources ]]; then
    mirror_sources=/etc/apt/sources.list.d/ubuntu.sources
elif [[ -f /etc/apt/sources.list ]]; then
    mirror_sources=/etc/apt/sources.list
else
    echo 'Ubuntu package sources were not found.' >&2
    exit 1
fi
mirror_apt=(apt-get
    -o "Dir::Etc::sourcelist=$mirror_sources"
    -o 'Dir::Etc::sourceparts=-'
    -o 'APT::Update::Error-Mode=any'
    -o 'Acquire::Retries=3')
if (( EUID != 0 )); then
    mirror_apt=(sudo "${mirror_apt[@]}")
fi
"${mirror_apt[@]}" update
"${mirror_apt[@]}" install -y --no-install-recommends "$@"
