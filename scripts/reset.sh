#!/usr/bin/env bash
#
# reset.sh - remove the Student Information System completely.
#
#   ./scripts/reset.sh            asks for confirmation
#   ./scripts/reset.sh --yes      no question (for scripts and CI)
#   ./scripts/reset.sh --images   also remove the local application image
#
# Steps:
#   1. stop.sh: remove both containers and the private network
#   2. remove the named data volume  -> ALL STUDENT RECORDS ARE DELETED
#   3. (--images) remove the local application image
#
# The PostgreSQL image and .env are kept. The script is idempotent:
# running it on an already clean system is safe. Run start.sh afterwards
# for a fresh, empty system.

set -euo pipefail

# shellcheck source=common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

trap 'on_error $LINENO $?' ERR

usage() {
    sed -n '3,7p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
}

# Asks before deleting data; refuses when there is nobody to ask.
confirm() {
    if [[ ! -t 0 ]]; then
        die "not running in a terminal - pass --yes to confirm the reset"
    fi
    local answer
    read -r -p "This deletes ALL student data in volume '$VOLUME_NAME'. Type 'yes' to continue: " answer
    [[ "$answer" == "yes" ]] || { log "cancelled - nothing was changed"; exit 0; }
}

remove_volume() {
    if ! volume_exists "$VOLUME_NAME"; then
        log "volume '$VOLUME_NAME' is not present"
        return 0
    fi
    docker volume rm "$VOLUME_NAME" >/dev/null
    log "removed volume '$VOLUME_NAME' (all student data deleted)"
}

remove_app_images() {
    local ids
    ids="$(docker image ls --quiet "$APP_IMAGE" | sort -u)"
    if [[ -z "$ids" ]]; then
        log "no local '$APP_IMAGE' images"
        return 0
    fi
    # shellcheck disable=SC2086  # one image ID per word
    docker image rm --force $ids >/dev/null
    log "removed local '$APP_IMAGE' images"
}

main() {
    local assume_yes=false remove_images=false arg
    for arg in "$@"; do
        case "$arg" in
            -y|--yes) assume_yes=true ;;
            --images) remove_images=true ;;
            -h|--help) usage; exit 0 ;;
            *) die "unknown argument '$arg' (see --help)" ;;
        esac
    done

    cd "$PROJECT_ROOT"
    require_docker
    load_env

    [[ "$assume_yes" == true ]] || confirm

    "$PROJECT_ROOT/scripts/stop.sh"
    remove_volume
    if [[ "$remove_images" == true ]]; then
        remove_app_images
    fi
    log "done - run ./scripts/start.sh for a fresh system"
}

main "$@"
