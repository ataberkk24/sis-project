# Dockerfile for the SIS C++ application (multi-stage build).
#
#   build   : compiler, CMake and libpqxx headers; compiles sis-app
#   runtime : only the shared libraries needed at run time + the binary
#
# Build:  docker build -t ataberk24/sis-project-app:latest .
# Run:    docker run --rm ataberk24/sis-project-app sis-app --help

ARG UBUNTU_VERSION=24.04

# ------------------------------------------------------------------ build
FROM ubuntu:${UBUNTU_VERSION} AS build

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential cmake pkg-config libpqxx-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt ./
COPY include/ include/
COPY src/ src/

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSIS_BUILD_TESTS=OFF \
    && cmake --build build --parallel \
    && cmake --install build --prefix /opt/sis --strip

# ---------------------------------------------------------------- runtime
FROM ubuntu:${UBUNTU_VERSION} AS runtime

LABEL org.opencontainers.image.title="sis-project-app" \
      org.opencontainers.image.description="C++ CLI Student Information System (PostgreSQL + libpqxx)" \
      org.opencontainers.image.source="https://github.com/ataberkk24/sis-project" \
      org.opencontainers.image.licenses="MIT"

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
    && apt-get install -y --no-install-recommends libpqxx-7.8t64 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --create-home --uid 10001 sis \
    && install -d -o sis -g sis /home/sis/logs

COPY --from=build /opt/sis/bin/sis-app /usr/local/bin/sis-app

USER sis
WORKDIR /home/sis

# One-off use prints the help text. start.sh keeps the container running
# (sleep infinity) and the CLI is executed inside it with docker exec.
CMD ["sis-app", "--help"]
