# Threadmetry

Multi-threaded C++20 telemetry ingestion: simulated devices send fixed binary frames over TCP; the server parses, validates, and drains a bounded queue via a dedicated writer thread (in-memory sink for now; PostgreSQL later).

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
ctest --test-dir build --output-on-failure
```

Binaries: `build/bin/threadmetry_server`, `build/bin/threadmetry_sim`.

## Quick run (no database)

```bash
./build/bin/threadmetry_server --port 9000 --queue-capacity 10000
./build/bin/threadmetry_sim --server 127.0.0.1:9000 --devices 20 --rate-hz 1
```

See `common/PROTOCOL.md` for the wire format.