#!/usr/bin/env bash
#
# start.sh - start the Student Information System.
#
# Planned steps (implemented in Week 2):
#   1. create the private Docker network      (if missing)
#   2. create the named volume for PostgreSQL  (if missing)
#   3. start the PostgreSQL container          (if not running)
#   4. wait until PostgreSQL is ready (pg_isready)
#   5. build the C++ application image
#   6. run the application container on the same network
#
# The script must be idempotent: running it twice is safe.

set -euo pipefail

# shellcheck source=common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

cleanup() {
    local status=$?
    if [[ $status -ne 0 ]]; then
        log "start-up aborted (exit code $status)"
    fi
}

trap 'on_error $LINENO $?' ERR
trap cleanup EXIT

# Private bridge network shared by the database and the application.
create_network() {
    if network_exists "$NETWORK_NAME"; then
        log "network '$NETWORK_NAME' already exists"
    else
        docker network create --driver bridge "$NETWORK_NAME" >/dev/null
        log "created network '$NETWORK_NAME'"
    fi
}

# Named volume that keeps the PostgreSQL data between restarts.
create_volume() {
    if volume_exists "$VOLUME_NAME"; then
        log "volume '$VOLUME_NAME' already exists"
    else
        docker volume create "$VOLUME_NAME" >/dev/null
        log "created volume '$VOLUME_NAME'"
    fi
}

# Official PostgreSQL container on the private network (no published port).
# PostgreSQL 18+ images keep their data under /var/lib/postgresql.
start_database() {
    if container_running "$DB_CONTAINER"; then
        log "database container '$DB_CONTAINER' is already running"
        return 0
    fi
    if container_exists "$DB_CONTAINER"; then
        # A stopped container may point to an old network; recreate it.
        # The data is safe because it lives in the named volume.
        log "removing stopped database container '$DB_CONTAINER'"
        docker rm "$DB_CONTAINER" >/dev/null
    fi

    log "starting database container '$DB_CONTAINER' ($POSTGRES_IMAGE)"
    # Credentials are passed by name (-e VAR) so they do not appear in
    # the process list; values come from .env via load_env.
    docker run --detach         --name "$DB_CONTAINER"         --network "$NETWORK_NAME"         --restart unless-stopped         -e POSTGRES_DB -e POSTGRES_USER -e POSTGRES_PASSWORD         --volume "$VOLUME_NAME:/var/lib/postgresql"         "$POSTGRES_IMAGE" >/dev/null
}

wait_for_db()    { log "TODO: wait for pg_isready"; }
build_image()    { log "TODO: build application image"; }
run_app()        { log "TODO: run application container"; }

main() {
    cd "$PROJECT_ROOT"
    require_docker
    load_env
    create_network
    create_volume
    start_database
    wait_for_db
    build_image
    run_app
    log "done"
}

main "$@"
