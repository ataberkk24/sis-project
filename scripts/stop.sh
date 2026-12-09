#!/usr/bin/env bash
#
# stop.sh - stop the Student Information System.
#
# Planned steps (implemented in Week 2):
#   1. stop and remove the application container (if present)
#   2. stop and remove the PostgreSQL container  (if present)
#   3. remove the private Docker network          (if present)
#
# Data in the named volume is kept; use reset.sh to delete it.

set -euo pipefail

# shellcheck source=scripts/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

trap 'on_error $LINENO $?' ERR


remove_app_container() { log "TODO: remove application container"; }
remove_db_container()  { log "TODO: remove PostgreSQL container"; }
remove_network()       { log "TODO: remove network"; }

main() {
    cd "$PROJECT_ROOT"
    require_docker
    load_env
    remove_app_container
    remove_db_container
    remove_network
    log "done"
}

main "$@"
