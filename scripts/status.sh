#!/usr/bin/env bash
#
# status.sh - show the state of the Student Information System:
# containers, network, volume, application image and database readiness.
# Read-only: it never changes anything.

set -euo pipefail

# shellcheck source=common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

trap 'on_error $LINENO $?' ERR

row() { printf '  %-10s %-34s %s\n' "$1" "$2" "$3"; }

# Joins words with single spaces and drops the trailing one.
join_words() { tr -s ' \n' ' ' | sed 's/ $//'; }

container_status() {
    local name="$1" state image
    if container_exists "$name"; then
        state="$(docker container inspect -f '{{.State.Status}}' "$name")"
        image="$(docker container inspect -f '{{.Config.Image}}' "$name")"
        row "container" "$name" "$state ($image)"
    else
        row "container" "$name" "not created"
    fi
}

network_status() {
    local members
    if network_exists "$NETWORK_NAME"; then
        members="$(docker network inspect -f '{{range .Containers}}{{.Name}} {{end}}' "$NETWORK_NAME" | join_words)"
        row "network" "$NETWORK_NAME" "present (members: ${members:-none})"
    else
        row "network" "$NETWORK_NAME" "not created"
    fi
}

volume_status() {
    local users
    if volume_exists "$VOLUME_NAME"; then
        users="$(docker ps -a --filter "volume=$VOLUME_NAME" --format '{{.Names}}' | join_words)"
        row "volume" "$VOLUME_NAME" "present (used by: ${users:-none})"
    else
        row "volume" "$VOLUME_NAME" "not created"
    fi
}

image_status() {
    local image="$APP_IMAGE:$APP_TAG" created
    if image_exists "$image"; then
        created="$(docker image inspect -f '{{.Created}}' "$image" | cut -c1-19 | tr 'T' ' ')"
        row "image" "$image" "built $created"
    else
        row "image" "$image" "not built"
    fi
}

database_status() {
    if container_running "$DB_CONTAINER" &&
       docker exec "$DB_CONTAINER" \
           pg_isready -q -h 127.0.0.1 -U "$POSTGRES_USER" -d "$POSTGRES_DB"; then
        row "database" "$POSTGRES_DB" "accepting connections"
    else
        row "database" "$POSTGRES_DB" "not available"
    fi
}

main() {
    cd "$PROJECT_ROOT"
    require_docker
    load_env
    log "Student Information System status"
    container_status "$DB_CONTAINER"
    container_status "$APP_CONTAINER"
    network_status
    volume_status
    image_status
    database_status
}

main "$@"
