# Q&A preparation

Expected questions about the project and short answers.

## Docker

**What is the difference between an image and a container?**
An image is a read-only template; a container is a running instance of it. Many
containers can run from one image.

**Why is the data not lost when the containers are removed?**
PostgreSQL stores its files in the named volume `sis-db-data`, which is mounted at
`/var/lib/postgresql`. The volume lives independently of the containers; only
`reset.sh` deletes it.

**How do the two containers find each other?**
Both are attached to the user-defined bridge network `sis-net`. Docker's embedded
DNS resolves container names on such networks, so the application connects with
`PGHOST=sis-db`.

**Why is the database port not published?**
Only the application container needs the database, and it reaches it through the
private network. Not publishing 5432 keeps the attack surface small.

**Why a multi-stage Dockerfile?**
The compiler, CMake and headers stay in the build stage. The runtime image only has
the binary and the libpqxx runtime library (about 123 MB) and runs as the
non-root user `sis` (uid 10001).

**Why does the application container run `sleep infinity`?**
The container stays up with the network and `PG*` variables configured; `./sis`
runs each command inside it with `docker exec`. This is faster than starting a new
container per command. `--init` makes sure signals stop it cleanly.

**Why no Docker Compose?**
It is not allowed by the project rules. The scripts do what Compose would do:
network, volume, start order, readiness check and environment variables.

## Bash

**What does `set -euo pipefail` do?**
`-e` stops on the first failing command, `-u` treats unset variables as errors,
`pipefail` makes a pipeline fail if any command in it fails.

**What does idempotent mean here?**
Running a script again does not change the result. `start.sh` checks every
resource first: an existing network or volume is reused, a running container is
left alone, and the app container is only recreated when the image ID changed.

**Why `trap`?**
To run cleanup code on error or exit: `start.sh` prints the database logs when
something fails, `test.sh` always removes its temporary database.

**Why wait with `pg_isready` when the container is already running?**
A running container does not mean the database accepts connections; on the first
start PostgreSQL initialises its data directory first. `start.sh` polls
`pg_isready` until it succeeds or `DB_READY_TIMEOUT` (from `.env`) expires.

**Where is the password stored?**
In `.env`, which is git-ignored and docker-ignored and has mode 600. It is passed
to the containers by name (`-e POSTGRES_PASSWORD`), so the value does not appear
on the command line. `.env.example` documents the variables with a placeholder.

**What is the difference between `stop.sh` and `reset.sh`?**
`stop.sh` removes the containers and the network and keeps the volume.
`reset.sh` also removes the volume, i.e. all data, so it asks for confirmation
(`--yes` skips the question).

## Database

**Where do you use transactions?**
Every repository operation runs in `inTransaction`: it commits on success and
rolls back on any exception. A test inserts a name longer than `VARCHAR(50)` and
checks that the table stays empty and the connection is still usable.

**How do you prevent SQL injection?**
All values are sent as parameters (`$1`, `$2`, ...), separately from the SQL text,
so they are never executed as SQL. The validator also rejects unexpected characters
in names. An integration test stores a string containing `DROP TABLE` as plain text.

**What happens when the same e-mail is added twice?**
The `UNIQUE` constraint raises `unique_violation`; the repository maps it to
`DuplicateStudentError` and the CLI exits with code 3. E-mails are lower-cased
first, so `ALI@school.edu` and `ali@school.edu` are the same.

**Why validate in C++ and also in the database?**
C++ validation gives clear messages and avoids useless round trips. Database
constraints (`PRIMARY KEY`, `CHECK`, `NOT NULL`, `UNIQUE`, lengths) are the last
line of defence for any other client.

## C++

**Why the `StudentRepository` interface?**
The CLI depends only on the interface (dependency inversion). The program uses the
PostgreSQL implementation; the unit tests use an in-memory one, so they run in
milliseconds without a database.

**Why `std::optional`?**
In `StudentUpdate` it separates "field not given" from "empty value"; `find`
returns `std::nullopt` when there is no student.

**How are errors handled?**
Custom exceptions (`UsageError`, `ValidationError`, `DuplicateStudentError`,
`DatabaseError`) are caught in one place, `Cli::run`, ordered from specific to
general, and mapped to exit codes 0-5 and a log line. Anything unexpected ends
in `catch (const std::exception&)` with exit code 5.

**Why does `--help` work when the database is down?**
The connection is created lazily: `main` passes a provider function, and the
connection is opened only when a command needs data.

**What does the logger write?**
UTC timestamp, level and the operation with the student ID (no names or
e-mails) to `SIS_LOG_FILE` (default `logs/sis.log`), appended and flushed per line.

## Tests, CI, GitHub

**Unit vs. integration tests?**
43 unit tests check single parts in isolation (validator, option parser, CLI with
an in-memory repository, logger). 9 integration tests run against a real PostgreSQL
in their own `sis_test` schema, so they never touch real data.

**What does the CI pipeline do?**
On every push and pull request: ShellCheck; build with `-Werror` and run all 52
tests against a PostgreSQL service container; then an end-to-end job that starts
the system with the scripts, runs CRUD, checks idempotency, persistence, the
`push.sh` dry run and `reset.sh`.

**Why `main` and `develop`?**
`main` only holds releases (tag `v1.0`). Work is integrated on `develop`; every
change comes from a `feature/*` branch through a pull request with a self-review
checklist. A ruleset blocks direct pushes to both branches.

**What was the hardest problem?**
On Ubuntu 26.04 every program crashed at exit with "double free". With gdb the
cause was a global object in the shared libpqxx 7.10 library being destroyed twice.
CMake now links libpqxx 7.10 statically; the Docker image uses 7.8 and is not affected.

**What would you improve next?**
Search and filtering (`list --dept CSE`), paging, a Docker health check on the
database container, schema migrations, and a small race in `status.sh` when a
container disappears while it is being inspected.
