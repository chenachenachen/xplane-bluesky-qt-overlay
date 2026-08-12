#!/usr/bin/env bash
# Start BlueSky, the Python bridge, the live scenario generator, and the Qt app.
# Start X-Plane separately with the XPlaneConnect plugin enabled.

set -Eeuo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
BLUESKY_DIR="${BLUESKY_HOME:-${REPO_ROOT}/third_party/bluesky}"
PYTHON="${PYTHON:-${REPO_ROOT}/.venv/bin/python}"
QT_EXEC="${QT_EXEC:-${REPO_ROOT}/build/XPlaneBlueSkyOverlay.app/Contents/MacOS/XPlaneBlueSkyOverlay}"
PIDS=()

cleanup() {
  local pid
  for pid in "${PIDS[@]:-}"; do
    kill "${pid}" 2>/dev/null || true
  done
  wait 2>/dev/null || true
}
trap cleanup EXIT INT TERM

if [[ ! -x "${PYTHON}" ]]; then
  echo "Error: Python environment not found at ${PYTHON}"
  echo "Run scripts/setup_dependencies.sh first."
  exit 1
fi

if [[ ! -f "${BLUESKY_DIR}/BlueSky.py" ]]; then
  echo "Error: BlueSky checkout not found at ${BLUESKY_DIR}"
  exit 1
fi

mkdir -p "${BLUESKY_DIR}/scenario/portfolio"
cp "${REPO_ROOT}"/scenarios/*.scn "${BLUESKY_DIR}/scenario/portfolio/"

echo "[1/3] Starting BlueSky"
(
  cd "${BLUESKY_DIR}"
  exec "${PYTHON}" BlueSky.py
) &
PIDS+=("$!")
sleep 3
if ! kill -0 "${PIDS[0]}" 2>/dev/null; then
  echo "Error: BlueSky exited during startup."
  exit 1
fi

echo "[2/3] Starting bridge and live scenario generator"
BLUESKY_HOME="${BLUESKY_DIR}" \
  "${PYTHON}" "${REPO_ROOT}/src/python/bluesky_bridge.py" &
PIDS+=("$!")
BLUESKY_SCENARIO_DIR="${BLUESKY_DIR}/scenario/portfolio/generated" \
  "${PYTHON}" "${REPO_ROOT}/src/python/generate_collision_scn_from_xplane.py" &
PIDS+=("$!")

echo "[3/3] Starting Qt overlay"
if [[ -x "${QT_EXEC}" ]]; then
  "${QT_EXEC}" &
  PIDS+=("$!")
else
  echo "Qt executable not found: ${QT_EXEC}"
  echo "Build it first, or run with QT_EXEC=/absolute/path/to/executable."
fi

echo "Stack running. In BlueSky, try: IC portfolio/Act_02_HeadOn.scn"
echo "Press Ctrl-C to stop only the processes started by this script."
wait
