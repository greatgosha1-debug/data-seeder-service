# data-seeder-service

A small, standalone C++17 portfolio example that seeds synthetic user records into PostgreSQL. It initializes an isolated schema, validates every CSV row, and can be run repeatedly without creating duplicates.

The sample contains no production data, private endpoints, bundled credentials, submodules, or CI workflows.

## Safety properties

- Accepts only reserved `.invalid` email domains.
- Reads the database connection string from `DATA_SEEDER_CONNECTION`.
- Uses parameterized SQL inside a transaction.
- Uses `INSERT ... ON CONFLICT DO NOTHING` for idempotent seeding.
- Creates only the `portfolio_seed` schema and its `users` table.
- Contains no destructive SQL statements.

## Prerequisites

- CMake 3.20 or newer
- A C++17 compiler
- PostgreSQL client development files (`libpq`)
- A local PostgreSQL database for an integration run

## Build and test

On Windows with PostgreSQL installed in the default version 18 location:

```powershell
cmake -S . -B C:\Projects\data-seeder-build -DPostgreSQL_ROOT="C:\Program Files\PostgreSQL\18"
cmake --build C:\Projects\data-seeder-build --config Release
ctest --test-dir C:\Projects\data-seeder-build -C Release --output-on-failure
```

Keep the build path short on Windows to avoid generated MSBuild paths exceeding legacy path limits.

## Run against a local database

Create an empty local database, then provide its connection string through the environment. Use only local test credentials; do not commit them.

```powershell
$env:DATA_SEEDER_CONNECTION = "host=127.0.0.1 port=5432 dbname=portfolio_seed user=<local-user> password=<local-password>"
.\build\Release\data_seeder_service.exe .\data\users.csv
```

Expected first run:

```text
inserted=3 skipped=0
```

Expected second run:

```text
inserted=0 skipped=3
```

## License

Licensed under the MIT License. See `LICENSE`.

