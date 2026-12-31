# Threadmetry

A **C++20 telemetry ingestion project**: many simulated devices send sensor-style data over **TCP**. A multi-threaded **server** reads each connection, checks the bytes, and hands work to a **single background thread** that saves it (in memory for now; PostgreSQL later).

**Repo layout:** `common/` (protocol + parser), `server/`, `simulator/`, `tests/`.

## Tech stack

| Area | Details |
|------|---------|
| Language | C++20 |
| Build & tests | CMake (3.20+) and CTest; optional AddressSanitizer / ThreadSanitizer builds |
| Networking | TCP/IP sockets |
| Concurrency | `std::thread` (one thread per connection + a single writer thread), a bounded blocking queue built on `std::mutex` / `std::condition_variable`, and atomics for shared counters |
| CI | GitHub Actions |

## Demo

<!-- Add the demo video/GIF here (upload it in the GitHub web editor and paste the generated link on this line). Keep the on-screen labels for the three phases below. -->

**In the demo:**

1. **Baseline** — 20 devices × 2 msg/s each → `queue_depth` stays 0
2. **Alerts** — dev-000003 goes silent, dev-000007 reports 5% battery → `silent_device` + `low_battery` alerts
3. **Backpressure** — 150 devices × 20 msg/s each → `queue_depth` 50/50 (full), then drains when the simulator stops

Exact commands for each phase are in [Quick try](#quick-try-no-database) and [Manual scenarios](#manual-scenarios-beyond-ctest) below.

## Build and unit tests

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
ctest --test-dir build --output-on-failure
```

Programs end up in `build/bin/`:

| Binary | Role |
|--------|------|
| `threadmetry_server` | Accepts TCP connections, parses messages, runs alert rules |
| `threadmetry_sim` | Pretends to be many devices sending messages on a schedule |

## Quick try (no database)

Use **two terminals**. Start the server first, then the simulator.

**Terminal 1 — server**

```bash
./build/bin/threadmetry_server --port 9000 --queue-capacity 10000
```

**Terminal 2 — simulator** (20 fake devices, each sends **2 messages per second**)

```bash
./build/bin/threadmetry_sim --server 127.0.0.1:9000 --devices 20 --rate-hz 2
```

Every ~5 seconds the server prints one status line, for example:

```text
[threadmetry] telemetry/s=40.1 queue_depth=0 total_telemetry=1205 total_alerts=0
```

| Field | Plain meaning |
|-------|----------------|
| `telemetry/s` | Messages processed in the last window (per second) |
| `queue_depth` | How many messages are **waiting in the queue** right now (see below) |
| `total_telemetry` | Messages processed since the server started |
| `total_alerts` | Alert events processed since the server started |

At this light load, `queue_depth` should stay **0**. When you are done, stop the simulator (Ctrl+C), then stop the server.

**More detail:** wire format in `common/PROTOCOL.md`. All flags: `./build/bin/threadmetry_server --help` and `./build/bin/threadmetry_sim --help`.

### What is “queue depth”?

Connection threads are **fast at receiving**; the writer thread is **one thread** doing the next step (save + stats). Between them sits a **fixed-size queue** (max size = `--queue-capacity`).

- **Queue depth** = number of items currently in that queue (not “messages per second”).
- **Depth 0** — the writer is keeping up; nothing is backed up.
- **Depth near capacity** — the queue is full. New messages **block** until the writer frees a slot. Senders slow down; that is **backpressure**.

## Manual scenarios (beyond `ctest`)

These are short **end-to-end** runs: real TCP, many threads, same as a mini integration test. Use a **different port** per scenario so you do not clash with an old server process.

### 1. Alerts — device went quiet + low battery

**Goal:** See the server raise warnings when a device stops sending or reports low battery.

**Terminal 1**

```bash
./build/bin/threadmetry_server --port 9001 --queue-capacity 10000
```

**Terminal 2** (~30 seconds is enough)

```bash
./build/bin/threadmetry_sim --server 127.0.0.1:9001 --devices 20 --rate-hz 2 \
  --silent-device 3 --low-battery-device 7
```

**What the flags do**

- `--silent-device 3` — device index **3** (`dev-000003`) sends **one** message, then goes quiet.
- `--low-battery-device 7` — device index **7** (`dev-000007`) always reports **5%** battery (not “battery level 7”). The server’s default “low” threshold is **15%**.

**What you should see on the server**

- After ~5 s: one line like `[alert] type=silent_device` for `dev-000003` (the server does not spam the same silent alert forever).
- Steady stream of `[alert] type=low_battery` for `dev-000007` (once per message from that device).
- Status lines still show `queue_depth=0` at this load.

### 2. Backpressure — overload the small queue

**Goal:** Stress the server so the queue fills up and senders have to wait.

**Terminal 1** — only **50** slots in the queue (on purpose)

```bash
./build/bin/threadmetry_server --port 9002 --queue-capacity 50
```

**Terminal 2** — **150** devices × **20** messages/s each ⇒ **3,000** messages/s **offered** to the server

```bash
timeout 40s ./build/bin/threadmetry_sim --server 127.0.0.1:9002 --devices 150 --rate-hz 20
```

(`timeout` stops the simulator after 40 s; then stop the server.)

**What you should see**

- `queue_depth` often **50** (or close) — the queue is full.
- `telemetry/s` in the **thousands** — the writer still processes many messages per second. **Capacity 50 does not mean “50 msg/s”**; it only limits how many can wait at once.
- `queue_depth` may bounce between snapshots; look for **sustained** high depth under this load.

If you only run the light quick-start (big queue, ~40 msg/s), depth will almost always stay **0**. Use this scenario when you want to **see** the queue matter.