# Changelog

All notable changes to this project. Versions follow [Semantic Versioning](https://semver.org/).

## [1.0.0] - 2026-12-15

First release of the Student Information System.

### Added
- C++17 CLI with `add`, `list`, `update`, `delete`, `--help`, `--version` and exit codes 0–5
- PostgreSQL access through libpqxx: one transaction per operation, parameterised queries,
  duplicate ID / e-mail detection
- Input validation (UTF-8 names, department, e-mail) with normalisation
- Log file of all operations and errors (no personal data)
- Multi-stage Docker image running as a non-root user
- Bash scripts: `start.sh`, `stop.sh`, `status.sh`, `reset.sh`, `push.sh`, `test.sh`
  and the `./sis` wrapper; private network, named volume, `pg_isready` wait
- 52 GoogleTest tests (43 unit, 9 integration)
- GitHub Actions CI: ShellCheck, build with `-Werror`, tests, end-to-end Docker run
- README, INSTALL.md, MANUAL.md

### Fixed
- Crash at exit with the shared libpqxx 7.10 library (linked statically on that version)
- Misaligned `list` output for names with non-ASCII letters

## [0.1] - 2026-12-09

- Orchestration scripts and multi-stage image with a CLI skeleton (Docker Hub `v0.1`)
