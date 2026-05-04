#!/usr/bin/env bash
# =============================================================================
# test.sh — End-to-end integration tests for the C++ File Server.
#
# Starts the server, runs all acceptance-criteria tests, then stops it.
# Exit code is 0 if all tests pass, 1 otherwise.
# =============================================================================

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BINARY="$PROJECT_ROOT/build/fileserver"
BASE_URL="http://localhost:8080"
PASS=0; FAIL=0

# ── Colours ───────────────────────────────────────────────────────────────────
GREEN="\033[0;32m"; RED="\033[0;31m"; RESET="\033[0m"; BOLD="\033[1m"

pass() { echo -e "${GREEN}  ✔ PASS${RESET}  $*"; PASS=$((PASS+1)); }
fail() { echo -e "${RED}  ✗ FAIL${RESET}  $*"; FAIL=$((FAIL+1)); }
header() { echo -e "\n${BOLD}── $* ──${RESET}"; }

# ── Helpers ───────────────────────────────────────────────────────────────────
assert_status() {
  local label="$1" expected="$2" actual="$3"
  [[ "$actual" == "$expected" ]] \
    && pass "$label (HTTP $actual)" \
    || fail "$label (expected HTTP $expected, got $actual)"
}

assert_contains() {
  local label="$1" needle="$2" haystack="$3"
  echo "$haystack" | grep -q "$needle" \
    && pass "$label" \
    || fail "$label (expected '$needle' in response)"
}

# ── Startup ───────────────────────────────────────────────────────────────────
[[ -x "$BINARY" ]] || { echo "Binary not found. Run ./scripts/build.sh first."; exit 1; }

echo -e "${BOLD}Starting test server…${RESET}"
cd "$PROJECT_ROOT"
rm -f data/metadata.json           # clean slate for test run
rm -f data/uploads/test_*          # remove previous test uploads
mkdir -p data/uploads

"$BINARY" > /dev/null 2>&1 &
SERVER_PID=$!
sleep 0.8

cleanup() {
  kill "$SERVER_PID" 2>/dev/null || true
  wait "$SERVER_PID" 2>/dev/null || true
}
trap cleanup EXIT

# ── Tests ─────────────────────────────────────────────────────────────────────

header "AC-1 & AC-2: Upload"

# Valid upload
echo "Hello, FileServer!" > /tmp/fs_test.txt
RESP=$(curl -sw "\n%{http_code}" -X POST "$BASE_URL/upload" -F "file=@/tmp/fs_test.txt" -s)
HTTP=$(echo "$RESP" | tail -1); BODY=$(echo "$RESP" | head -1)
assert_status "Valid upload returns 201" "201" "$HTTP"
assert_contains "Response contains 'id'" '"id"' "$BODY"
FILE_ID=$(echo "$BODY" | python3 -c "import sys,json; print(json.load(sys.stdin)['id'])" 2>/dev/null)

# Empty upload
echo -n "" > /tmp/fs_empty.txt
RESP=$(curl -sw "\n%{http_code}" -X POST "$BASE_URL/upload" -F "file=@/tmp/fs_empty.txt" -s)
HTTP=$(echo "$RESP" | tail -1)
assert_status "Empty upload returns 400" "400" "$HTTP"

# Missing file field
RESP=$(curl -sw "\n%{http_code}" -X POST "$BASE_URL/upload" -d "notafile=x" -s)
HTTP=$(echo "$RESP" | tail -1)
assert_status "No file field returns 400" "400" "$HTTP"

header "AC-3: List files"
RESP=$(curl -sw "\n%{http_code}" "$BASE_URL/files" -s)
HTTP=$(echo "$RESP" | tail -1); BODY=$(echo "$RESP" | head -1)
assert_status "List returns 200" "200" "$HTTP"
assert_contains "List contains original name" "fs_test.txt" "$BODY"
assert_contains "List contains sizeBytes" '"sizeBytes"' "$BODY"
assert_contains "List contains uploadTime" '"uploadTime"' "$BODY"

header "AC-4: Download"
RESP=$(curl -sw "\n%{http_code}" "$BASE_URL/files/$FILE_ID" -s)
HTTP=$(echo "$RESP" | tail -1); BODY=$(echo "$RESP" | head -1)
assert_status "Download existing file returns 200" "200" "$HTTP"
assert_contains "Downloaded content is correct" "Hello, FileServer!" "$BODY"

header "AC-5: Download / Delete non-existent"
RESP=$(curl -sw "\n%{http_code}" "$BASE_URL/files/no-such-id" -s)
HTTP=$(echo "$RESP" | tail -1)
assert_status "Download missing file returns 404" "404" "$HTTP"

RESP=$(curl -sw "\n%{http_code}" -X DELETE "$BASE_URL/files/no-such-id" -s)
HTTP=$(echo "$RESP" | tail -1)
assert_status "Delete missing file returns 404" "404" "$HTTP"

header "AC-6: Metadata"
RESP=$(curl -sw "\n%{http_code}" "$BASE_URL/files/$FILE_ID/meta" -s)
HTTP=$(echo "$RESP" | tail -1); BODY=$(echo "$RESP" | head -1)
assert_status "Metadata returns 200" "200" "$HTTP"
assert_contains "Metadata has storedPath" '"storedPath"' "$BODY"
assert_contains "Metadata has uploadTime" '"uploadTime"' "$BODY"

header "AC-7: Delete"
RESP=$(curl -sw "\n%{http_code}" -X DELETE "$BASE_URL/files/$FILE_ID" -s)
HTTP=$(echo "$RESP" | tail -1)
assert_status "Delete returns 200" "200" "$HTTP"

# Confirm it's gone
RESP=$(curl -sw "\n%{http_code}" "$BASE_URL/files/$FILE_ID" -s)
HTTP=$(echo "$RESP" | tail -1)
assert_status "Deleted file returns 404 on download" "404" "$HTTP"

RESP=$(curl -sw "\n%{http_code}" "$BASE_URL/files/$FILE_ID/meta" -s)
HTTP=$(echo "$RESP" | tail -1)
assert_status "Deleted file returns 404 on metadata" "404" "$HTTP"

header "AC-8: Persistence across restart"
# Upload a file, stop server, restart, verify it's still listed
echo "persistence check" > /tmp/fs_persist.txt
RESP=$(curl -sw "\n%{http_code}" -X POST "$BASE_URL/upload" -F "file=@/tmp/fs_persist.txt" -s)
P_ID=$(echo "$RESP" | head -1 | python3 -c "import sys,json; print(json.load(sys.stdin)['id'])" 2>/dev/null)

kill "$SERVER_PID" 2>/dev/null; wait "$SERVER_PID" 2>/dev/null; sleep 0.5
"$BINARY" > /dev/null 2>&1 & SERVER_PID=$!; sleep 0.8

RESP=$(curl -sw "\n%{http_code}" "$BASE_URL/files/$P_ID/meta" -s)
HTTP=$(echo "$RESP" | tail -1)
assert_status "File still accessible after server restart" "200" "$HTTP"

# ── Summary ───────────────────────────────────────────────────────────────────
echo ""
echo -e "${BOLD}═══════════════════════════════════${RESET}"
TOTAL=$((PASS + FAIL))
echo -e "  Results: ${GREEN}$PASS passed${RESET} / ${RED}$FAIL failed${RESET} / $TOTAL total"
echo -e "${BOLD}═══════════════════════════════════${RESET}"
echo ""
[[ "$FAIL" -eq 0 ]] && echo -e "${GREEN}All tests passed.${RESET}" && exit 0
echo -e "${RED}Some tests failed.${RESET}" && exit 1
