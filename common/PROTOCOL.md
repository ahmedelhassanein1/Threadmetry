# Threadmetry wire protocol (v1)

All multi-byte integers are **big-endian** (network byte order).

## Frame layout (42 bytes total)

| Offset | Size | Field |
|--------|------|-------|
| 0 | 1 | `version` — must be `1` |
| 1 | 1 | `msg_type` — `0x01` telemetry, `0x02` heartbeat (optional) |
| 2 | 2 | `payload_len` — bytes after byte 4; for v1 must be **38** |
| 4 | 16 | `device_id` — opaque 16-byte identifier |
| 20 | 4 | `seq` — `uint32`, monotonic per device |
| 24 | 8 | `timestamp_unix_ms` — `uint64` |
| 32 | 4 | `temperature_milli_c` — `int32` (23500 = 23.5 °C) |
| 36 | 2 | `battery_pct` — `uint16` 0–100 |
| 38 | 4 | `altitude_mm` — `int32` |

The first 4 bytes are the small header; bytes 4–41 are the fixed payload for v1 (`payload_len == 38`).

## Parsing

Feed arbitrary TCP chunks. The parser retains a per-connection **stash** until a full 42-byte frame is available.

## Validation (server)

After a successful parse: telemetry type only, `battery_pct ≤ 100`, timestamp within a clock-skew window.