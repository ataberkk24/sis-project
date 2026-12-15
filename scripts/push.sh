#!/usr/bin/env bash
#
# push.sh - build the application image and push it to Docker Hub.
#
#   ./scripts/push.sh v1.0             push APP_IMAGE:v1.0 and APP_IMAGE:latest
#   ./scripts/push.sh v1.0 --dry-run   build and test only, push nothing
#
# Steps:
#   1. check the version tag (vMAJOR.MINOR or vMAJOR.MINOR.PATCH)
#   2. build the image with both tags (version and latest)
#   3. smoke test: run 'sis-app --version' in a throwaway container
#   4. push both tags and print the pushed digest
#
# Requires 'docker login' as the owner of APP_IMAGE (see .env).
# Pushing the same version again is safe: the tags are overwritten.

set -euo pipefail

# shellcheck source=common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

trap 'on_error $LINENO $?' ERR

readonly VERSION_PATTERN='^v[0-9]+\.[0-9]+(\.[0-9]+)?$'

usage() {
    sed -n '3,6p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
}

warn_if_dirty() {
    if command -v git >/dev/null 2>&1 && git -C "$PROJECT_ROOT" rev-parse --git-dir >/dev/null 2>&1 \
        && [[ -n "$(git -C "$PROJECT_ROOT" status --porcelain --untracked-files=no)" ]]; then
        warn "the working tree has uncommitted changes - the image will contain them"
    fi
}

build_image() {
    local version="$1"
    log "building $APP_IMAGE:$version and $APP_IMAGE:latest"
    docker build --quiet --provenance=false \
        --label "org.opencontainers.image.version=$version" \
        --tag "$APP_IMAGE:$version" --tag "$APP_IMAGE:latest" \
        "$PROJECT_ROOT" >/dev/null
}

smoke_test() {
    local version="$1" output
    output="$(docker run --rm "$APP_IMAGE:$version" sis-app --version)"
    log "smoke test: $output"
    [[ "$output" == sis\ * ]] || die "unexpected output from the image: '$output'"
}

push_image() {
    local version="$1" tag
    for tag in "$version" latest; do
        log "pushing $APP_IMAGE:$tag"
        docker push --quiet "$APP_IMAGE:$tag" >/dev/null \
            || die "push of $APP_IMAGE:$tag failed - are you logged in? (docker login)"
    done
    local digest
    digest="$(docker image inspect --format '{{join .RepoDigests " "}}' "$APP_IMAGE:$version")"
    log "pushed: $digest"
    log "https://hub.docker.com/r/$APP_IMAGE/tags"
}

main() {
    local version="" dry_run=false arg
    for arg in "$@"; do
        case "$arg" in
            --dry-run) dry_run=true ;;
            -h|--help) usage; exit 0 ;;
            -*) die "unknown option '$arg' (see --help)" ;;
            *)
                [[ -z "$version" ]] || die "only one version may be given"
                version="$arg"
                ;;
        esac
    done
    [[ -n "$version" ]] || { usage >&2; die "missing version, e.g. v1.0"; }
    [[ "$version" =~ $VERSION_PATTERN ]] || die "invalid version '$version' (expected e.g. v1.0 or v1.0.1)"

    cd "$PROJECT_ROOT"
    require_docker
    load_env
    warn_if_dirty

    build_image "$version"
    smoke_test "$version"
    if [[ "$dry_run" == true ]]; then
        log "dry run - nothing was pushed"
        return 0
    fi
    push_image "$version"
    log "done"
}

main "$@"
