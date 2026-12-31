#!/usr/bin/env bash
set -euo pipefail

# Require the latest published stable ESPHome release (GitHub latest release;
# drafts and prereleases are excluded by that endpoint).
# Example: ESPHOME_BIN=/path/to/venv/bin/esphome ./scripts/validate-stable.sh
ESPHOME_BIN=${ESPHOME_BIN:-esphome}
actual=$("$ESPHOME_BIN" version | awk '{print $NF}')
if ! [[ "$actual" =~ ^[0-9]{4}\.[0-9]{1,2}\.[0-9]+$ ]]; then
  echo "Installed ESPHome is not a stable release: $actual" >&2
  exit 1
fi
latest=$(python3 -c 'import json, urllib.request; r=json.load(urllib.request.urlopen("https://api.github.com/repos/esphome/esphome/releases/latest", timeout=15)); print(r["tag_name"] if not r["draft"] and not r["prerelease"] else "")')
if ! [[ "$latest" =~ ^[0-9]{4}\.[0-9]{1,2}\.[0-9]+$ ]]; then
  echo "Could not resolve latest published stable ESPHome release" >&2
  exit 1
fi
if [[ "$actual" != "$latest" ]]; then
  echo "Expected latest stable ESPHome $latest, got $actual" >&2
  exit 1
fi
if [[ -n "${EXPECTED_ESPHOME_VERSION:-}" && "$EXPECTED_ESPHOME_VERSION" != "$latest" ]]; then
  echo "EXPECTED_ESPHOME_VERSION=$EXPECTED_ESPHOME_VERSION is stale; latest stable is $latest" >&2
  exit 1
fi

repo=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
cd "$repo"
echo "Validating mpi15k with ESPHome $actual"
"$ESPHOME_BIN" config tests/configs/minimal-esp32-idf.yaml >/dev/null
"$ESPHOME_BIN" config tests/configs/full-esp32-idf.yaml >/dev/null
"$ESPHOME_BIN" compile tests/configs/minimal-esp32-idf.yaml >/dev/null
"$ESPHOME_BIN" compile tests/configs/full-esp32-idf.yaml >/dev/null
printf 'Stable ESPHome %s: both configurations and ESP32/ESP-IDF builds passed\n' "$actual"
