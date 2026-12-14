#!/usr/bin/env bash
# Scans the files of a GitHub release with VirusTotal and writes a table with the results and links into the
# release notes (between the markers below, so a second run replaces the table instead of adding one).
#
# Usage: tools/virustotal_scan.sh <release id> [only] [update notes: true|false]
#   only          scan only assets whose name contains this text (empty = Setup .exe, zip and the .asi from the zip)
#   update notes  false = print the table to the run summary only, leave the release untouched
# Needs: VT_API_KEY (free VirusTotal key), GH_TOKEN and GITHUB_REPOSITORY (owner/name), gh, curl, jq, unzip.
#
# A scan problem never fails the release: without a key the script does nothing, and errors end as warnings.
set -uo pipefail

release_id="${1:?release id}"
only="${2:-}"
update_notes="${3:-true}"
repo="${GITHUB_REPOSITORY:?owner/name}"
api="https://www.virustotal.com/api/v3"
direct_upload_limit=$((32 * 1024 * 1024))
poll_seconds=20     # the free key allows 4 requests a minute
max_wait_seconds=900
marker_start="<!-- virustotal -->"
marker_end="<!-- /virustotal -->"

warn() { echo "::warning::VirusTotal: $*"; }
summary() { [[ -n "${GITHUB_STEP_SUMMARY:-}" ]] && echo "$*" >> "$GITHUB_STEP_SUMMARY"; echo "$*"; }

if [[ -z "${VT_API_KEY:-}" ]]; then
    echo "::notice::VT_API_KEY is not set, no VirusTotal scan."
    exit 0
fi

vt() { curl -sS --fail-with-body --retry 3 -H "x-apikey: $VT_API_KEY" "$@"; }

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

download_assets() {
    local assets name id
    assets="$(gh api "repos/$repo/releases/$release_id/assets" --jq '.[] | "\(.id) \(.name)"')" || return 1
    while read -r id name; do
        [[ -z "$id" || "$name" == *.sha256 ]] && continue
        if [[ -n "$only" ]]; then
            [[ "$name" == *"$only"* ]] || continue
        else
            [[ "$name" == *.exe || "$name" == *.zip ]] || continue
        fi
        gh api -H "Accept: application/octet-stream" "repos/$repo/releases/assets/$id" > "$work/$name" || return 1
    done <<< "$assets"
}

# The .asi is what scanners look at most, so it gets its own line next to the zip that carries it.
add_asi_from_zip() {
    local zip
    for zip in "$work"/*.zip; do
        [[ -f "$zip" ]] || continue
        unzip -q -j -o "$zip" '*/bin/plugins/ExtendedShops.asi' -d "$work" 2> /dev/null || true
    done
}

# Prints the analysis id of an upload.
upload() {
    local file="$1" url="$api/files"
    if (($(stat -c %s "$file") > direct_upload_limit)); then
        url="$(vt "$api/files/upload_url" | jq -r .data)" || return 1
    fi
    vt -X POST -F "file=@$file" "$url" | jq -r .data.id
}

# Prints "malicious suspicious engines" once the analysis is done.
wait_for_analysis() {
    local id="$1" waited=0 answer
    while ((waited < max_wait_seconds)); do
        sleep "$poll_seconds"
        waited=$((waited + poll_seconds))
        answer="$(vt "$api/analyses/$id")" || continue
        if [[ "$(jq -r .data.attributes.status <<< "$answer")" == "completed" ]]; then
            jq -r '.data.attributes.stats | "\(.malicious) \(.suspicious) \(.malicious + .suspicious + .undetected + .harmless)"' <<< "$answer"
            return 0
        fi
    done
    return 1
}

scan_file() {
    local file="$1" name sha id result malicious suspicious engines
    name="$(basename "$file")"
    sha="$(sha256sum "$file" | cut -d' ' -f1)"
    if ! id="$(upload "$file")" || [[ -z "$id" || "$id" == null ]]; then
        warn "upload of $name failed"
        rows+=("| \`$name\` | upload failed | |")
        return
    fi
    if ! result="$(wait_for_analysis "$id")"; then
        warn "no result for $name after $max_wait_seconds s"
        rows+=("| \`$name\` | still running | [report](https://www.virustotal.com/gui/file/$sha) |")
        return
    fi
    read -r malicious suspicious engines <<< "$result"
    local hits=$((malicious + suspicious))
    rows+=("| \`$name\` | $hits / $engines | [report](https://www.virustotal.com/gui/file/$sha) |")
    echo "$name: $hits of $engines engines report it (sha256 $sha)"
}

write_notes() {
    local table="$1" body new_body
    body="$(gh api "repos/$repo/releases/$release_id" --jq '.body // ""')" || return 1
    # Drop an older table, then add the new one at the end.
    new_body="$(awk -v s="$marker_start" -v e="$marker_end" '$0==s{skip=1} !skip{print} $0==e{skip=0}' <<< "$body")"
    new_body="$(printf '%s\n\n%s\n%s\n%s\n' "$new_body" "$marker_start" "$table" "$marker_end")"
    gh api -X PATCH "repos/$repo/releases/$release_id" -f body="$new_body" > /dev/null
}

if ! download_assets; then
    warn "could not download the assets of release $release_id"
    exit 0
fi
[[ -z "$only" ]] && add_asi_from_zip

rows=()
for file in "$work"/*; do
    [[ -f "$file" ]] && scan_file "$file"
done
if ((${#rows[@]} == 0)); then
    warn "no files to scan in release $release_id"
    exit 0
fi

table="$(printf '%s\n' "### VirusTotal" "" "| File | Engines reporting it | |" "|---|---|---|" "${rows[@]}" "" \
    "_Hits from a few engines are usually heuristic (the setup carries programs inside and is not code-signed)._")"
summary "$table"
if [[ "$update_notes" == "true" ]]; then
    write_notes "$table" || warn "could not write the table into the release notes"
fi
exit 0
