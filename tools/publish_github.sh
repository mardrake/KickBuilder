#!/usr/bin/env bash
# Publishes the Kick Builder repository to GitHub.
#
#   GITHUB_TOKEN=ghp_xxx GITHUB_OWNER=my-account tools/publish_github.sh [name] [public|private]
#
# The token needs the "repo" scope. It is only used inside this shell, nothing is
# written to disk. The script creates the repository, sets the description and the
# topics, pushes the main branch and (optionally) publishes a release with the
# prebuilt Windows binaries.
#
# Environment:
#   GITHUB_TOKEN   token with the repo scope (required)
#   GITHUB_OWNER   the GitHub account that owns the repository (required)
#   GITHUB_EMAIL   commit author mail (optional, defaults to the noreply address)
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
NAME="${1:-KickBuilder}"
VISIBILITY="${2:-public}"
RELEASE="${3:-auto}"

: "${GITHUB_TOKEN:?set GITHUB_TOKEN to a GitHub token with the repo scope}"
: "${GITHUB_OWNER:?set GITHUB_OWNER to the GitHub account name}"

DESCRIPTION="Open source techno kick generator for DAWs (VST3, JUCE, AGPLv3): 9 sub-genre styles, 6 kick part slots, a 9 module FX rack, chaos layers, rule based randomiser and a live visualiser."
TOPICS="vst3 juce audio-plugin dsp techno kick-drum synthesizer cmake c++"

PRIVATE=false
if [ "${VISIBILITY}" = "private" ]; then PRIVATE=true; fi

api () {
    curl -sS -X "$1" "https://api.github.com$2" \
         -H "Authorization: Bearer ${GITHUB_TOKEN}" \
         -H "Accept: application/vnd.github+json" \
         -H "Content-Type: application/json" \
         "${@:3}"
}

echo "== creating the repository ${GITHUB_OWNER}/${NAME} (${VISIBILITY})"
api POST /user/repos \
    -d "{\"name\":\"${NAME}\",\"description\":\"${DESCRIPTION}\",\"private\":${PRIVATE},\"has_wiki\":false,\"has_issues\":true,\"auto_init\":false}" \
    > /tmp/kb_repo.json

if grep -q '"message"' /tmp/kb_repo.json; then
    echo "repository creation failed:"
    cat /tmp/kb_repo.json
    exit 1
fi

echo "== setting the topics"
api PUT "/repos/${GITHUB_OWNER}/${NAME}/topics" \
    -d "{\"names\":[$(echo ${TOPICS} | sed 's/ /\",\"/g; s/^/\"/; s/$/\"/')]}" \
    > /dev/null

echo "== setting the description"
api PATCH "/repos/${GITHUB_OWNER}/${NAME}" -d "{\"description\":\"${DESCRIPTION}\"}" > /dev/null

cd "${ROOT}"

if ! git remote get-url origin > /dev/null 2>&1; then
    git remote add origin "https://${GITHUB_OWNER}:${GITHUB_TOKEN}@github.com/${GITHUB_OWNER}/${NAME}.git"
fi

git config user.email "${GITHUB_EMAIL:-${GITHUB_OWNER}@users.noreply.github.com}"
git config user.name "${GITHUB_OWNER}"

echo "== pushing main"
git push -u origin main

if [ "${RELEASE}" = "auto" ] || [ "${RELEASE}" = "yes" ]; then
    if [ -f "/workspace/deliver/KickBuilder-Windows-x64.zip" ]; then
        echo "== creating the release v1.0.0"
        api POST "/repos/${GITHUB_OWNER}/${NAME}/releases" \
            -d "{\"tag_name\":\"v1.0.0\",\"name\":\"Kick Builder 1.0.0\",\"body\":\"Windows x64: VST3 bundle and standalone app. Source code is included in the repository.\",\"draft\":false,\"prerelease\":false}" \
            > /tmp/kb_release.json

        UPLOAD_URL=$(python3 -c "import json;print(json.load(open('/tmp/kb_release.json')).get('upload_url',''))")
        if [ -n "${UPLOAD_URL}" ]; then
            echo "== uploading the assets"
            curl -sS -X POST "${UPLOAD_URL}?name=KickBuilder-Windows-x64.zip&label=Windows+x64+(VST3+and+standalone)" \
                 -H "Authorization: Bearer ${GITHUB_TOKEN}" \
                 -H "Content-Type: application/zip" \
                 --data-binary @/workspace/deliver/KickBuilder-Windows-x64.zip > /dev/null
            curl -sS -X POST "${UPLOAD_URL}?name=kickbuilder-source.zip&label=Source+code" \
                 -H "Authorization: Bearer ${GITHUB_TOKEN}" \
                 -H "Content-Type: application/zip" \
                 --data-binary @/workspace/deliver/kickbuilder-source.zip > /dev/null
        fi
    else
        echo "== no release assets found in /workspace/deliver, skipping the release"
    fi
fi

echo
echo "done: https://github.com/${GITHUB_OWNER}/${NAME}"
