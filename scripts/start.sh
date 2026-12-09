#!/usr/bin/env bash
#
# start.sh - start the Student Information System.
#
# Steps:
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

# On failure: show the last database log lines to help with debugging.
cleanup() {
    local status=$?
    if [[ $status -ne 0 ]]; then
        if [[ -n "${DB_CONTAINER:-}" ]] && container_exists "$DB_CONTAINER"; then
            warn "last log lines of '$DB_CONTAINER':"
            docker logs --tail 15 "$DB_CONTAINER" 2>&1 | sed 's/^/    /' >&2 || true
        fi
        warn "start-up aborted (exit code $status); run ./scripts/stop.sh to clean up"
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

    if ! image_exists "$POSTGRES_IMAGE"; then
        log "pulling $POSTGRES_IMAGE (first run only)"
        docker pull --quiet "$POSTGRES_IMAGE" >/dev/null
    fi

    log "starting database container '$DB_CONTAINER' ($POSTGRES_IMAGE)"
    # Credentials are passed by name (-e VAR) so they do not appear in
    # the process list; values come from .env via load_env.
    docker run --detach         --name "$DB_CONTAINER"         --network "$NETWORK_NAME"         --restart unless-stopped         -e POSTGRES_DB -e POSTGRES_USER -e POSTGRES_PASSWORD         --volume "$VOLUME_NAME:/var/lib/postgresql"         "$POSTGRES_IMAGE" >/dev/null
}

# Waits until PostgreSQL accepts TCP connections. Checking 127.0.0.1
# (not the Unix socket) skips the temporary server the image runs
# while it initialises a new database.
wait_for_db() {
    local waited=0
    log "waiting for PostgreSQL to be ready (timeout ${DB_READY_TIMEOUT}s)"
    until docker exec "$DB_CONTAINER"             pg_isready -q -h 127.0.0.1 -U "$POSTGRES_USER" -d "$POSTGRES_DB"; do
        container_running "$DB_CONTAINER"             || die "database container '$DB_CONTAINER' stopped unexpectedly"
        if (( waited >= DB_READY_TIMEOUT )); then
            die "PostgreSQL was not ready after ${DB_READY_TIMEOUT}s"
        fi
        sleep 1
        waited=$((waited + 1))
    done
    log "PostgreSQL is ready (after ${waited}s)"
}

# Builds the application image from the project Dockerfile. Docker's
# layer cache makes repeated builds fast when nothing has changed.
# --provenance=false: the provenance attestation contains a timestamp,
# which would give every build a new image ID even when nothing changed
# (and make run_app recreate the container on every start).
build_image() {
    local image="$APP_IMAGE:$APP_TAG"
    log "building application image '$image'"
    docker build --quiet --provenance=false --tag "$image" "$PROJECT_ROOT" >/dev/null
    log "image '$image' is up to date"
}

# Runs the application container on the private network. It stays up
# (sleep infinity) so CLI commands can be executed in it with docker exec.
# The container is recreated only when the image has changed.
run_app() {
    local image="$APP_IMAGE:$APP_TAG"
    local image_id current_id
    image_id="$(docker image inspect -f '{{.Id}}' "$image")"

    if container_running "$APP_CONTAINER"; then
        current_id="$(docker container inspect -f '{{.Image}}' "$APP_CONTAINER")"
        if [[ "$current_id" == "$image_id" ]]; then
            log "application container '$APP_CONTAINER' is already running"
            return 0
        fi
        log "image changed - recreating '$APP_CONTAINER'"
    fi
    if container_exists "$APP_CONTAINER"; then
        docker rm -f "$APP_CONTAINER" >/dev/null
    fi

    log "starting application container '$APP_CONTAINER'"
    # libpq reads the PG* variables, so the app needs no config file.
    PGHOST="$DB_CONTAINER" PGDATABASE="$POSTGRES_DB"     PGUSER="$POSTGRES_USER" PGPASSWORD="$POSTGRES_PASSWORD"     docker run --detach --init         --name "$APP_CONTAINER"         --network "$NETWORK_NAME"         --restart unless-stopped         -e PGHOST -e PGDATABASE -e PGUSER -e PGPASSWORD         "$image" sleep infinity >/dev/null
}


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
    log "done - try: docker exec $APP_CONTAINER sis-app --help"
}

main "$@"
