# Student Information System (SIS) on Docker

[![CI](https://github.com/ataberkk24/sis-project/actions/workflows/ci.yml/badge.svg?branch=develop)](https://github.com/ataberkk24/sis-project/actions/workflows/ci.yml)
[![Docker Hub](https://img.shields.io/badge/Docker%20Hub-ataberk24%2Fsis--project--app-blue?logo=docker)](https://hub.docker.com/r/ataberk24/sis-project-app)

A C++ command-line Student Information System that stores student records in
PostgreSQL. The system runs as two Docker containers (PostgreSQL + the C++
application) on a private Docker network and is orchestrated with Bash scripts
(no Docker Compose).

> System Programming term project (individual).

## Status

Work in progress. See the [Projects board](../../projects), [Issues](../../issues)
and the [Wiki](../../wiki) for planning and weekly progress notes.

## Planned features

- Add, list, update and delete students (ID, name, surname, department, email)
- PostgreSQL access through libpqxx with transactions (commit/rollback)
- Input validation, error handling and logging
- Unit and integration tests, GitHub Actions CI
- Bash orchestration: `start.sh`, `stop.sh`, `reset.sh`, `status.sh`, `push.sh`

## Docker Hub

Application image (public): **[ataberk24/sis-project-app](https://hub.docker.com/r/ataberk24/sis-project-app)**

| Tag | Description |
|---|---|
| `latest` | Most recent build of `develop` |
| `v0.1` | Week 2: orchestration scripts and multi-stage image (CLI skeleton) |

```bash
docker pull ataberk24/sis-project-app:latest
docker run --rm ataberk24/sis-project-app:latest            # prints the CLI help
```

The PostgreSQL container uses the official [`postgres`](https://hub.docker.com/_/postgres) image.

## Quick start

```bash
cp .env.example .env        # adjust POSTGRES_PASSWORD
./scripts/start.sh          # network, volume, PostgreSQL, image build, app container
./scripts/status.sh         # show containers, network, volume and DB readiness
./scripts/stop.sh           # stop and remove containers and network (data is kept)
```

## License

[MIT](LICENSE)
