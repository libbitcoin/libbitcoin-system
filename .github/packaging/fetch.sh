#!/bin/bash
# Download the named release files with their signatures and verify each.
# usage: fetch.sh <tag> <directory> <file>...
# environment: GH_TOKEN, PGP_PUBLIC_KEY, REPOSITORY (default GITHUB_REPOSITORY)
set -euo pipefail

TAG="$1"
DIRECTORY="$2"
REPOSITORY="${REPOSITORY:-${GITHUB_REPOSITORY}}"
shift 2

PATTERNS=()
for FILE in "$@"; do
    PATTERNS+=(--pattern "${FILE}" --pattern "${FILE}.asc")
done

gh release download "${TAG}" --repo "${REPOSITORY}" --dir "${DIRECTORY}" "${PATTERNS[@]}"

echo "${PGP_PUBLIC_KEY}" | gpg --batch --import
for FILE in "$@"; do
    gpg --batch --verify "${DIRECTORY}/${FILE}.asc" "${DIRECTORY}/${FILE}"
done
