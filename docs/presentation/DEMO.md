# Demo script

Steps for the live demo on presentation day (about 5 minutes). Every command is
run from the repository root in a Bash shell (WSL Ubuntu).

## Before the presentation

```bash
docker info >/dev/null && echo "Docker is running"
git switch develop && git pull
./scripts/reset.sh --yes        # start from an empty system (deletes all student data)
./scripts/start.sh              # first run pulls/builds the images; the demo run is then fast
./scripts/stop.sh
```

Keep these pages open in the browser: the GitHub repository (Actions tab, latest
green run), the Projects board, the `v1.0` release and the Docker Hub page
<https://hub.docker.com/r/ataberk24/sis-project-app>.

## 1. Start the system and show it is idempotent

```bash
./scripts/start.sh              # creates network + volume, starts PostgreSQL, waits with pg_isready, builds, runs the app
./scripts/start.sh              # second run: "already exists" / "already running" - nothing is recreated
./scripts/status.sh             # containers, network members, volume, image, database readiness
```

Say: *"start.sh checks the current state before every step, so it is safe to run twice."*

## 2. One CRUD cycle

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept cse --email Ali@School.edu
./sis add --id 1002 --name "Şükrü" --surname "Öztürk-Çelik" --dept EEE --email sukru@school.edu
./sis list                      # dept upper-cased, e-mail lower-cased, Turkish names aligned
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis list
./sis delete --id 1002
./sis list
```

Say: *"Input is validated and normalised in C++, then written with a parameterised
INSERT inside a transaction."*

## 3. Errors and exit codes

```bash
./sis add --id 1003 --name Ali3 --surname X --dept CSE --email x@school.edu;          echo "exit $?"   # 1 invalid name
./sis add --id 1003 --name Veli --surname X --dept CSE --email ALI.YILMAZ@school.edu; echo "exit $?"   # 3 e-mail already used
./sis delete --id 9999;                                                                echo "exit $?"   # 2 not found
./sis update --id abc --name X;                                                        echo "exit $?"   # 1 invalid ID
```

## 4. Logs and the database

```bash
docker exec sis-app tail -n 5 logs/sis.log                                   # IDs only, no personal data
docker exec sis-db psql -U sis -d sis -c "SELECT id, name, department, email FROM students;"
docker exec sis-db psql -U sis -d sis -c "\d students"                       # constraints: PK, CHECK, UNIQUE
```

## 5. Persistence: stop and start again

```bash
./scripts/stop.sh               # containers and network removed, volume kept
./scripts/status.sh
./scripts/start.sh
./sis list                      # student 1001 is still there
```

Say: *"The containers are gone, but the data lives in the named volume sis-db-data."*

## 6. Tests and quality checks

```bash
./scripts/test.sh               # 52 tests: 43 unit + 9 integration against a temporary PostgreSQL
shellcheck scripts/*.sh && echo "shellcheck clean"
ls docker-compose.yml 2>/dev/null || echo "no docker-compose.yml"
```

## 7. Clean up (optional)

```bash
./scripts/reset.sh              # asks for confirmation, then removes containers, network and volume
```

## If something goes wrong

| Symptom | Fix |
|---|---|
| `docker daemon is not running` | Start Docker Desktop and wait a few seconds |
| `application container 'sis-app' is not running` | `./scripts/start.sh` |
| `Database error: ...` | `./scripts/status.sh`, then `./scripts/start.sh` |
| No internet connection | Works offline if the images were pulled/built beforehand |
