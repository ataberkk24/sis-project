#!/usr/bin/env bash
#
# common.sh - helpers shared by the orchestration scripts.
#
# Usage (from another script in scripts/):
#     source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
#
# Provides: logging, error trap, .env loading and small Docker helpers.

# Guard against being sourced twice.
if [[ -n "${SIS_COMMON_LOADED:-}" ]]; then
    return 0
fi
SIS_COMMON_LOADED=1

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SCRIPT_NAME="$(basename "${BASH_SOURCE[1]:-$0}" .sh)"
readonly PROJECT_ROOT SCRIPT_NAME
export PROJECT_ROOT

# ---------------------------------------------------------------- logging
log()  { printf '[%s] %s\n' "$SCRIPT_NAME" "$*"; }
warn() { printf '[%s] WARNING: %s\n' "$SCRIPT_NAME" "$*" >&2; }
die()  { printf '[%s] ERROR: %s\n' "$SCRIPT_NAME" "$*" >&2; exit 1; }

# Reports the failing line; installed as the ERR trap by each script.
on_error() {
    printf '[%s] ERROR: command failed (line %s, exit code %s)\n' \
        "$SCRIPT_NAME" "$1" "$2" >&2
}

# ------------------------------------------------------------ environment
REQUIRED_VARS=(
    POSTGRES_IMAGE POSTGRES_DB POSTGRES_USER POSTGRES_PASSWORD
    NETWORK_NAME VOLUME_NAME DB_CONTAINER APP_CONTAINER
    APP_IMAGE APP_TAG DB_READY_TIMEOUT
)

# Loads PROJECT_ROOT/.env. On the first run the file is created from
# .env.example so the system starts with default values.
load_env() {
    local env_file="$PROJECT_ROOT/.env"
    local example="$PROJECT_ROOT/.env.example"

    if [[ ! -f "$env_file" ]]; then
        [[ -f "$example" ]] || die ".env and .env.example are both missing"
        cp "$example" "$env_file"
        chmod 600 "$env_file"
        warn ".env not found - created it from .env.example (change POSTGRES_PASSWORD)"
    fi

    set -a
    # shellcheck source=/dev/null
    source "$env_file"
    set +a

    local var
    for var in "${REQUIRED_VARS[@]}"; do
        [[ -n "${!var:-}" ]] || die "variable $var is not set in .env"
    done
    [[ "$DB_READY_TIMEOUT" =~ ^[0-9]+$ ]] || die "DB_READY_TIMEOUT must be a number"
}

# ----------------------------------------------------------------- docker
require_docker() {
    command -v docker >/dev/null 2>&1 || die "docker is not installed"
    docker info >/dev/null 2>&1 || die "docker daemon is not running"
}

container_exists()  { docker container inspect "$1" >/dev/null 2>&1; }
container_running() { [[ "$(docker container inspect -f '{{.State.Running}}' "$1" 2>/dev/null)" == "true" ]]; }
network_exists()    { docker network inspect "$1" >/dev/null 2>&1; }
volume_exists()     { docker volume inspect "$1" >/dev/null 2>&1; }
image_exists()      { docker image inspect "$1" >/dev/null 2>&1; }
