# PRIVA MQTT HOME — Topic Contract (v1)

All topics shown below are relative to the single **local** broker running on S3, TCP 1883.

| Purpose | MQTT topic | Example payload | Retain? |
|---|---|---|---|
| Switch node 1 relay 1 | `priva/node/1/relay/1/set` | `ON` or `OFF` | **No** |
| Node 1 relay 1 reported state | `priva/node/1/relay/1/state` | `ON` or `OFF` | Yes |
| Node 1 online/offline | `priva/node/1/availability` | `online` / `offline` | Yes |
| Node 1 heartbeat | `priva/node/1/heartbeat` | Seconds since boot | No |

- Allowed Node IDs: 1..8, Relay IDs: 1..4.
- Node IDs must be unique. C3 default = 1, DevKit V1 default = 2.
- Only exact `ON` or `OFF` payloads trigger the relay.
- **Never retain `/set` commands** (could replay old commands on reconnect).
- `/state` is reported after GPIO is written, but does not verify the physical load.
- Heartbeat and availability need freshness handling in the Android app.
- This prototype does not include authenticated enrolment or command-specific correlation IDs; those are required before any internet gateway.
- Remote broker exposure is prohibited: this interface is LAN-only until authenticated encrypted gateway is implemented.
