# User Manual

How to operate the Student Information System (SIS) once it is installed
(see [INSTALL.md](INSTALL.md)).

## 1. Overview

```
 host                                    private network sis-net
┌──────────────┐  docker exec   ┌───────────────────┐  SQL (libpqxx)  ┌──────────────────┐
│ ./sis <cmd>  │ ─────────────▶ │ sis-app container │ ──────────────▶ │ sis-db container │
│ scripts/*.sh │                │ C++ CLI (sis-app) │                 │ PostgreSQL       │
└──────────────┘                └───────────────────┘                 └────────┬─────────┘
                                                                               │
                                                                     volume sis-db-data
```

- **sis-db** – official PostgreSQL image; data lives in the named volume, no port is published.
- **sis-app** – the C++ application image; it stays running and each `./sis` call runs
  the CLI inside it with `docker exec`.
- **scripts/** – Bash scripts that create, inspect, stop, reset and publish the system.

## 2. Managing the system

| Command | What it does | Data |
|---|---|---|
| `./scripts/start.sh` | creates network and volume, starts PostgreSQL, waits for `pg_isready`, builds the image, starts the app | kept |
| `./scripts/status.sh` | shows containers, network, volume, image and database readiness (read-only) | – |
| `./scripts/stop.sh` | stops and removes both containers and the network | **kept** |
| `./scripts/reset.sh` | `stop.sh` + deletes the volume; asks for `yes` (`--yes` to skip, `--images` to also remove the app image) | **deleted** |
| `./scripts/push.sh vX.Y` | builds, smoke-tests and pushes `vX.Y` and `latest` to Docker Hub (`--dry-run` pushes nothing) | – |
| `./scripts/test.sh` | builds and runs all tests against a temporary database (`--unit-only` without Docker) | – |

All scripts use `set -euo pipefail` and error traps, read settings from `.env`,
and are **idempotent**: running them twice is safe.

Example status of a running system (resources that do not exist are shown as
`not created`, a stopped database as `not available`):

```
[status] Student Information System status
  container  sis-db                             running (postgres:latest)
  container  sis-app                            running (ataberk24/sis-project-app:latest)
  network    sis-net                            present (members: sis-app sis-db)
  volume     sis-db-data                        present (used by: sis-db)
  image      ataberk24/sis-project-app:latest   built 2026-12-15 13:17:36
  database   sis                                accepting connections
```

## 3. Student commands

```
./sis <command> [options]
```

Options can be written as `--id 1001` or `--id=1001`. Values with spaces must be quoted.

### add

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
# Student 1001 added.
```

All five options are required.

### list

```bash
./sis list
# ID    NAME   SURNAME       DEPT  EMAIL
# 1001  Ali    Yilmaz        CSE   ali@school.edu
# 1002  Şükrü  Öztürk-Çelik  EEE   sukru@school.edu
# 2 students
```

Students are sorted by ID. An empty table prints `No students found.`

### update

```bash
./sis update --id 1001 --dept EEE --email ali.yilmaz@school.edu
# Student 1001 updated.
```

`--id` plus at least one of `--name`, `--surname`, `--dept`, `--email`. Only the
given fields change.

### delete

```bash
./sis delete --id 1001
# Student 1001 deleted.
```

### help and version

```bash
./sis --help        # or -h, help
./sis --version     # or -v  ->  e.g. sis 1.0.0
```

These work without a database connection.

## 4. Input rules

Input is checked before it reaches the database. Invalid input prints
`Invalid input: <reason>` and exits with code 1.

| Field | Rule | Stored as |
|---|---|---|
| `id` | whole number 1 – 2147483647, unique | as given |
| `name`, `surname` | 1–50 characters; letters (also Turkish: ç ğ ı ö ş ü …), spaces, `'`, `-`, `.`; must start with a letter | surrounding spaces removed |
| `dept` | 2–20 letters or digits | upper case (`cse` → `CSE`) |
| `email` | `name@domain.tld`, max. 100 characters, unique | lower case |

Because e-mails are stored in lower case, `ALI@school.edu` and `ali@school.edu`
count as the same address.

## 5. Exit codes and messages

| Code | Meaning | Example message |
|---|---|---|
| 0 | success | `Student 1001 added.` |
| 1 | usage error or invalid input | `Error: missing required option --email` / `Invalid input: ...` |
| 2 | student not found | `Error: no student with ID 9999` |
| 3 | already exists | `Error: a student with this e-mail already exists` |
| 4 | database error | `Database error: cannot connect to the database: ...` |
| 5 | unexpected error | `Unexpected error: ...` |

Exit codes make the CLI scriptable:

```bash
if ./sis delete --id 1001; then echo "deleted"; else echo "failed with $?"; fi
```

## 6. Logging

Every command writes one line to the log file inside the application container:

```bash
docker exec sis-app cat logs/sis.log
# 2026-12-15T10:15:02Z INFO  add id=1001: ok
# 2026-12-15T10:15:09Z ERROR add: a student with this e-mail already exists
# 2026-12-15T10:15:20Z ERROR delete id=9999: not found
```

- Time stamps are UTC (ISO 8601); levels are `INFO` and `ERROR`.
- Only IDs are logged – no names or e-mail addresses.
- The path can be changed with `SIS_LOG_FILE` (default `logs/sis.log`, i.e.
  `/home/sis/logs/sis.log` in the container). The log is recreated together with
  the application container.

## 7. Data and security

- Data survives `stop.sh`, container removal and image updates because it is stored
  in the named volume. Only `reset.sh` deletes it.
- Every database change runs in a transaction; on any error it is rolled back.
- All SQL uses parameters, so input such as `x'); DROP TABLE students; --` is stored
  as plain text.
- The database port is not published; only containers on `sis-net` can connect.
- Credentials come from `.env` (mode 600, git-ignored) and are passed to containers
  as environment variables. The application runs as a non-root user.

Backup and restore (optional):

```bash
docker exec sis-db pg_dump -U sis sis > backup.sql
docker exec -i sis-db psql -U sis sis < backup.sql
```

## 8. Common problems

| Message | Cause / solution |
|---|---|
| `the application container 'sis-app' is not running` | run `./scripts/start.sh` |
| `Database error: cannot connect to the database` | the database is stopped: `./scripts/status.sh`, then `./scripts/start.sh` |
| `Error: unknown option --idd` | typo; see `./sis --help` |
| `reset.sh: not running in a terminal - pass --yes` | `reset.sh` never deletes data without confirmation |
