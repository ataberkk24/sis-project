#!/usr/bin/env bash
#
# stop.sh - stop the Student Information System.
#
# Steps:
#   1. stop and remove the application container (if present)
#   2. stop and remove the PostgreSQL container  (if present)
#   3. remove the private Docker network          (if present)
#
# Data in the named volume is kept; use reset.sh to delete it.
# The script is idempotent: running it when nothing is running is safe.

set -euo pipefail

# shellcheck source=common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

trap 'on_error $LINENO $?' ERR

# Seconds docker waits for a clean shutdown before killing a container.
readonly STOP_TIMEOUT=20

# Stops a container gracefully (SIGTERM) and removes it.
remove_container() {
    local name="$1"
    if ! container_exists "$name"; then
        log "container '$name' is not present"
        return 0
    fi
    if container_running "$name"; then
        log "stopping container '$name'"
        docker stop --time "$STOP_TIMEOUT" "$name" >/dev/null
    fi
    docker rm "$name" >/dev/null
    log "removed container '$name'"
}

remove_network() {
    if ! network_exists "$NETWORK_NAME"; then
        log "network '$NETWORK_NAME' is not present"
        return 0
    fi
    docker network rm "$NETWORK_NAME" >/dev/null
    log "removed network '$NETWORK_NAME'"
}

main() {
    cd "$PROJECT_ROOT"
    require_docker
    load_env
    remove_container "$APP_CONTAINER"   # application first: it uses the database
    remove_container "$DB_CONTAINER"
    remove_network
    log "done - data volume '$VOLUME_NAME' was kept"
}

main "$@"
