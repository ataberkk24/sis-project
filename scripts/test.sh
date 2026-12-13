#!/usr/bin/env bash
#
# test.sh - build the project and run all tests.
#
#   ./scripts/test.sh               unit + integration tests
#   ./scripts/test.sh --unit-only   unit tests only (no Docker needed)
#
# Integration tests run against a temporary PostgreSQL container that is
# published on 127.0.0.1 only and removed again on exit (trap). The
# system started by start.sh and its data volume are not touched.

set -euo pipefail

# shellcheck source=common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

readonly BUILD_DIR="$PROJECT_ROOT/build"
readonly TEST_DB_CONTAINER="sis-test-db"
readonly TEST_DB_PORT="${SIS_TEST_DB_PORT:-55432}"
readonly TEST_DB_PASSWORD="sis-test"

cleanup() {
    local status=$?
    if docker container inspect "$TEST_DB_CONTAINER" >/dev/null 2>&1; then
        docker rm -f "$TEST_DB_CONTAINER" >/dev/null 2>&1 || true
        log "removed temporary database '$TEST_DB_CONTAINER'"
    fi
    if [[ $status -ne 0 ]]; then
        warn "tests failed (exit code $status)"
    fi
}

trap 'on_error $LINENO $?' ERR
trap cleanup EXIT

build() {
    log "building with tests"
    cmake -S "$PROJECT_ROOT" -B "$BUILD_DIR" -DSIS_BUILD_TESTS=ON >/dev/null
    cmake --build "$BUILD_DIR" --parallel
}

start_test_database() {
    require_docker
    docker rm -f "$TEST_DB_CONTAINER" >/dev/null 2>&1 || true
    log "starting temporary PostgreSQL on 127.0.0.1:$TEST_DB_PORT"
    docker run --detach --rm \
        --name "$TEST_DB_CONTAINER" \
        --publish "127.0.0.1:$TEST_DB_PORT:5432" \
        -e POSTGRES_USER=sis -e POSTGRES_DB=sis_test \
        -e POSTGRES_PASSWORD="$TEST_DB_PASSWORD" \
        postgres:latest >/dev/null

    local waited=0
    until docker exec "$TEST_DB_CONTAINER" pg_isready -q -h 127.0.0.1 -U sis -d sis_test; do
        (( waited < 60 )) || die "temporary PostgreSQL did not become ready"
        sleep 1
        waited=$((waited + 1))
    done
}

main() {
    local unit_only=false
    case "${1:-}" in
        "") ;;
        --unit-only) unit_only=true ;;
        *) die "unknown argument '$1' (use --unit-only or nothing)" ;;
    esac

    build

    if [[ "$unit_only" == true ]]; then
        ctest --test-dir "$BUILD_DIR" --output-on-failure -R '^unit\.'
    else
        start_test_database
        PGHOST=127.0.0.1 PGPORT="$TEST_DB_PORT" PGUSER=sis PGDATABASE=sis_test \
        PGPASSWORD="$TEST_DB_PASSWORD" \
            ctest --test-dir "$BUILD_DIR" --output-on-failure
    fi
    log "all tests passed"
}

main "$@"
