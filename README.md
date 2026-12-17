# Student Information System (SIS) on Docker

[![CI](https://github.com/ataberkk24/sis-project/actions/workflows/ci.yml/badge.svg?branch=develop)](https://github.com/ataberkk24/sis-project/actions/workflows/ci.yml)
[![Docker Hub](https://img.shields.io/badge/Docker%20Hub-ataberk24%2Fsis--project--app-blue?logo=docker)](https://hub.docker.com/r/ataberk24/sis-project-app)

A C++ command-line Student Information System that stores student records in
PostgreSQL. The system runs as two Docker containers (PostgreSQL + the C++
application) on a private Docker network and is orchestrated with Bash scripts
(no Docker Compose).

> System Programming term project (individual).

## Features

- **CRUD from the command line**: `add`, `list`, `update`, `delete` students
  (ID, name, surname, department, e-mail)
- **PostgreSQL via libpqxx**: every change runs in a transaction (commit / rollback),
  only parameterised queries
- **Input validation** (UTF-8 names, department, e-mail format) and clear exit codes
- **Logging** of every operation and error, without personal data
- **Docker**: multi-stage image (non-root), private bridge network, named volume,
  no published database port
- **Bash orchestration**: `start.sh`, `stop.sh`, `status.sh`, `reset.sh`, `push.sh`,
  `test.sh` – idempotent, `set -euo pipefail`, traps, ShellCheck clean
- **52 tests** (GoogleTest): 43 unit tests + 9 integration tests against PostgreSQL
- **GitHub Actions CI**: ShellCheck, build with `-Werror`, tests, end-to-end run of the
  real system

## Architecture

```
 host                                    private network sis-net
┌──────────────┐  docker exec   ┌───────────────────┐  SQL (libpqxx)  ┌──────────────────┐
│ ./sis <cmd>  │ ─────────────▶ │ sis-app container │ ──────────────▶ │ sis-db container │
│ scripts/*.sh │                │ C++ CLI (sis-app) │                 │ PostgreSQL       │
└──────────────┘                └───────────────────┘                 └────────┬─────────┘
                                                                               │
                                                                     volume sis-db-data
```

## Quick start

Requirements: Docker and Bash (details in [INSTALL.md](INSTALL.md)).

```bash
git clone https://github.com/ataberkk24/sis-project.git && cd sis-project
cp .env.example .env              # change POSTGRES_PASSWORD
./scripts/start.sh                # network, volume, PostgreSQL, image, app container

./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --dept EEE
./sis delete --id 1001

./scripts/status.sh               # what is running
./scripts/stop.sh                 # stop (data is kept)
./scripts/reset.sh                # remove everything including the data
```

Full usage, input rules, exit codes and logging: [MANUAL.md](MANUAL.md).

## Documentation

| Document | Content |
|---|---|
| [INSTALL.md](INSTALL.md) | requirements, configuration (`.env`), local build and tests, troubleshooting |
| [MANUAL.md](MANUAL.md) | scripts, CLI commands, input rules, exit codes, logging, data and security |
| [CHANGELOG.md](CHANGELOG.md) | changes per version |
| [Presentation](docs/presentation/) | slides (PPTX/PDF), [demo script](docs/presentation/DEMO.md), [Q&A](docs/presentation/QA.md) |
| [Wiki](../../wiki) | weekly progress notes and design decisions |
| [Projects board](https://github.com/users/ataberkk24/projects/1) | task tracking |

## Project structure

```
├── include/sis/          headers (Student, StudentRepository, Cli, Validator, Logger, ...)
├── src/                  C++ sources and main.cpp
├── tests/unit/           GoogleTest unit tests (in-memory repository)
├── tests/integration/    tests against a real PostgreSQL
├── scripts/              start / stop / status / reset / push / test + common.sh
├── sis                   wrapper: runs the CLI inside the app container
├── Dockerfile            multi-stage build (ubuntu:24.04, libpqxx)
├── CMakeLists.txt        C++17 build, options SIS_BUILD_TESTS, SIS_PQXX_STATIC
├── docs/presentation/    slides, demo script, Q&A
├── .github/workflows/    CI pipeline
└── .env.example          configuration template (copy to .env)
```

## Testing

```bash
./scripts/test.sh               # build + all 52 tests (temporary PostgreSQL container)
./scripts/test.sh --unit-only   # 43 unit tests, no Docker needed
shellcheck scripts/*.sh sis
```

The same checks run in [GitHub Actions](../../actions) on every push and pull request.

## Docker Hub

Application image (public): **[ataberk24/sis-project-app](https://hub.docker.com/r/ataberk24/sis-project-app)**

| Tag | Description |
|---|---|
| `latest` | most recent release |
| `v1.0` | release 1.0.0: complete system (CRUD, validation, logging, tests, CI) |
| `v0.1` | week 2: orchestration scripts and multi-stage image (CLI skeleton) |

```bash
docker pull ataberk24/sis-project-app:latest
docker run --rm ataberk24/sis-project-app:latest            # prints the CLI help
```

New versions are published with `./scripts/push.sh vX.Y`. The database uses the
official [`postgres`](https://hub.docker.com/_/postgres) image.

## Development workflow

`main` (releases) ← `develop` (integration) ← `feature/*` branches. Every change has an
issue, is developed on a feature branch and merged into `develop` through a
self-reviewed pull request with a green CI run.

## References

All code in this repository was written for this project; no code was copied
from other projects. The following documentation and tools were used as
references:

| Topic | Source |
|---|---|
| PostgreSQL C++ client | libpqxx documentation: <https://pqxx.org/libpqxx/> and <https://github.com/jtv/libpqxx> |
| SQL, constraints, transactions | PostgreSQL documentation: <https://www.postgresql.org/docs/> |
| Database container | Official `postgres` image: <https://hub.docker.com/_/postgres> |
| Images, networks, volumes, multi-stage builds | Docker documentation: <https://docs.docker.com/> |
| Build system | CMake documentation: <https://cmake.org/cmake/help/latest/> |
| Unit and integration tests | GoogleTest: <https://google.github.io/googletest/> |
| Shell scripts | GNU Bash manual: <https://www.gnu.org/software/bash/manual/> |
| Script linting | ShellCheck: <https://www.shellcheck.net/> |
| CI pipeline | GitHub Actions documentation: <https://docs.github.com/en/actions> |
| Commit messages | Conventional Commits: <https://www.conventionalcommits.org/> |
| Versioning and changelog | Semantic Versioning: <https://semver.org/>, Keep a Changelog: <https://keepachangelog.com/> |
| UTF-8 character counting | RFC 3629 (UTF-8): <https://www.rfc-editor.org/rfc/rfc3629> |

## License

[MIT](LICENSE) © 2026 Ataberk Alkan
