#!/usr/bin/env bash
# Install the pinned BlueSky revision and Python dependencies locally.

set -Eeuo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
BLUESKY_DIR="${REPO_ROOT}/third_party/bluesky"
BLUESKY_COMMIT="1c7c16382ddb183455a8d58cc219112e38a8c36b"
VENV_DIR="${REPO_ROOT}/.venv"

if [[ ! -d "${BLUESKY_DIR}/.git" ]]; then
  mkdir -p "$(dirname "${BLUESKY_DIR}")"
  git clone --filter=blob:none --no-checkout \
    https://github.com/TUDelft-CNS-ATM/bluesky.git "${BLUESKY_DIR}"
fi

git -C "${BLUESKY_DIR}" fetch --depth 1 origin "${BLUESKY_COMMIT}"
git -C "${BLUESKY_DIR}" checkout --detach "${BLUESKY_COMMIT}"

python3 -m venv "${VENV_DIR}"
PYTHON="${VENV_DIR}/bin/python"
"${PYTHON}" -m pip install --upgrade pip
"${PYTHON}" -m pip install -e "${BLUESKY_DIR}[full]"
"${PYTHON}" -m pip install -r "${REPO_ROOT}/requirements.txt"

cp "${REPO_ROOT}/config/bluesky-settings.cfg" "${BLUESKY_DIR}/settings.cfg"
mkdir -p "${BLUESKY_DIR}/scenario/portfolio"
cp "${REPO_ROOT}"/scenarios/*.scn "${BLUESKY_DIR}/scenario/portfolio/"

echo "Dependencies are ready. BlueSky revision: ${BLUESKY_COMMIT}"
