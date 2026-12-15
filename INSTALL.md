# Installation Guide

This guide sets up the Student Information System (SIS) from a fresh machine.
The system itself only needs **Docker** and **Bash**; a local C++ toolchain is
needed only if you want to build and test outside Docker.

## 1. Requirements

| Tool | Version | Needed for |
|---|---|---|
| Docker Engine or Docker Desktop | 20.10+ (tested with 29.x) | running the system |
| Bash | 4+ | the scripts in `scripts/` |
| Git | any | cloning the repository |
| g++ / CMake / pkg-config | g++ 9+ (C++17), CMake 3.16+ | local build *(optional)* |
| libpqxx-dev, libgtest-dev | libpqxx 7.x, GoogleTest 1.10+ | local build and tests *(optional)* |
| ShellCheck | any | linting the scripts *(optional)* |

Tested on Ubuntu 24.04 / 26.04 (also under WSL2 on Windows 11) and on the
GitHub Actions `ubuntu-latest` runner.

### Windows (WSL2)

1. Install WSL2 with Ubuntu: `wsl --install -d Ubuntu` (PowerShell as administrator).
2. Install Docker Desktop and enable *Settings → Resources → WSL integration → Ubuntu*.
3. Run every command below inside the Ubuntu terminal, in the Linux file system
   (for example `~/sis-project`), not under `/mnt/c`.

### Ubuntu / Debian

```bash
# Docker: https://docs.docker.com/engine/install/ubuntu/
sudo usermod -aG docker "$USER"      # log out and in again afterwards

# Optional: local build, tests and linting
sudo apt-get update
sudo apt-get install -y build-essential cmake pkg-config libpqxx-dev libgtest-dev shellcheck
```

Check Docker:

```bash
docker --version
docker info >/dev/null && echo "docker is running"
```

## 2. Get the code

```bash
git clone https://github.com/ataberkk24/sis-project.git
cd sis-project
```

## 3. Configure

```bash
cp .env.example .env
chmod 600 .env
nano .env            # at least change POSTGRES_PASSWORD
```

If `.env` is missing, `start.sh` creates it from `.env.example` and prints a warning.
`.env` is listed in `.gitignore` and must never be committed.

| Variable | Default | Meaning |
|---|---|---|
| `POSTGRES_IMAGE` | `postgres:latest` | official PostgreSQL image |
| `POSTGRES_DB` / `POSTGRES_USER` | `sis` / `sis` | database and user created on first start |
| `POSTGRES_PASSWORD` | `change-me` | database password – **change it** |
| `NETWORK_NAME` | `sis-net` | private bridge network |
| `VOLUME_NAME` | `sis-db-data` | named volume holding the data |
| `DB_CONTAINER` / `APP_CONTAINER` | `sis-db` / `sis-app` | container names |
| `APP_IMAGE` / `APP_TAG` | `ataberk24/sis-project-app` / `latest` | application image |
| `DB_READY_TIMEOUT` | `60` | seconds to wait for PostgreSQL |

> The password is used when the volume is created for the first time. To change
> it later, run `./scripts/reset.sh` (this deletes the data) and start again.

## 4. Start and verify

```bash
./scripts/start.sh
./scripts/status.sh
./sis --version
./sis list            # "No students found." on a new system
```

`start.sh` creates the network and volume, starts PostgreSQL, waits until
`pg_isready` succeeds, builds the application image and starts the application
container. Running it again changes nothing (idempotent).

Instead of building, you can use the published image:

```bash
docker pull ataberk24/sis-project-app:latest
```

## 5. Build and test locally (optional)

```bash
./scripts/test.sh              # build + 52 unit and integration tests
./scripts/test.sh --unit-only  # unit tests only, no Docker needed
```

`test.sh` starts a temporary PostgreSQL container (`sis-test-db`, bound to
`127.0.0.1:55432`) and removes it afterwards; the running system is not touched.

Manual build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/sis-app --help
```

> On Ubuntu 26.04 the shared libpqxx 7.10 library crashes at program exit
> (`free(): double free detected`). CMake detects version 7.10 and links
> libpqxx statically (`SIS_PQXX_STATIC=ON`), which avoids the problem.
> libpqxx 7.8 (Ubuntu 24.04, Docker image, CI) is linked normally.

## 6. Uninstall

```bash
./scripts/reset.sh --images    # containers, network, volume (data!) and app image
cd .. && rm -rf sis-project
```

## Troubleshooting

| Problem | Solution |
|---|---|
| `docker daemon is not running` | start Docker Desktop / `sudo systemctl start docker` |
| `permission denied ... docker.sock` | add your user to the `docker` group and log in again |
| `PostgreSQL did not become ready` | increase `DB_READY_TIMEOUT`; `start.sh` prints the last database log lines |
| `the application container 'sis-app' is not running` | run `./scripts/start.sh` first |
| `password authentication failed` | the volume was created with another password: `./scripts/reset.sh`, then start again |
| `GoogleTest not found - tests are not built` | `sudo apt-get install libgtest-dev` |
