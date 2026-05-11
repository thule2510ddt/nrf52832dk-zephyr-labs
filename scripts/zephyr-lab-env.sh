#!/usr/bin/env bash

set -euo pipefail

LABS_REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

: "${ZEPHYR_BASE:=$HOME/zephyrproject/zephyr}"
: "${ZEPHYR_VENV:=$HOME/zephyrproject/.venv}"
: "${BOARD:=nrf52dk/nrf52832}"
: "${BUILD_ROOT:=/tmp/nrf52-labs}"

export ZEPHYR_BASE
export BOARD
export BUILD_ROOT

if [[ -f "$ZEPHYR_VENV/bin/activate" ]]; then
	# shellcheck disable=SC1090
	source "$ZEPHYR_VENV/bin/activate"
fi

export PATH="$HOME/.local/bin:$HOME/.nrfutil/bin:$PATH"

lab_list() {
	find "$LABS_REPO_ROOT" -mindepth 2 -maxdepth 2 -name CMakeLists.txt \
		-printf '%h\n' | sed "s#^$LABS_REPO_ROOT/##" | sort
}

lab_require_west() {
	if ! command -v west >/dev/null 2>&1; then
		echo "error: west not found. Check Zephyr venv: $ZEPHYR_VENV" >&2
		exit 127
	fi
}

lab_resolve_app() {
	local app="$1"

	if [[ ! -d "$LABS_REPO_ROOT/$app" || ! -f "$LABS_REPO_ROOT/$app/CMakeLists.txt" ]]; then
		echo "error: '$app' is not a buildable lab." >&2
		echo "available labs:" >&2
		lab_list >&2
		exit 2
	fi

	printf '%s\n' "$app"
}

lab_build_dir() {
	local app="$1"

	printf '%s/%s\n' "$BUILD_ROOT" "$app"
}
