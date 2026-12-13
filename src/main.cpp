// Student Information System - command-line entry point.
//
// Connects to PostgreSQL only when a command needs data. Connection
// settings come from the standard libpq variables (PGHOST, PGDATABASE,
// PGUSER, PGPASSWORD), which start.sh passes to the container.

#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "sis/Cli.hpp"
#include "sis/PostgresStudentRepository.hpp"

int main(int argc, char* argv[]) {
    std::unique_ptr<sis::PostgresStudentRepository> repository;

    const auto provider = [&repository]() -> sis::StudentRepository& {
        if (!repository) {
            repository = std::make_unique<sis::PostgresStudentRepository>();
            repository->ensureSchema();
        }
        return *repository;
    };

    sis::Cli cli(provider, SIS_VERSION, std::cout, std::cerr);
    return cli.run(std::vector<std::string>(argv + 1, argv + argc));
}
