# Architecture notes

## Data flow

```text
X-Plane 12 + XPlaneConnect
   │                       ▲
   │ ownship GETD/RESP     │ AI-slot POSI/DREF updates (20 Hz)
   ▼                       │
Qt XPlaneReceiver     Python BlueSky bridge
   │                       ▲
   │ latest ownship state  │ BlueSky Client / TrafficProxy
   ▼                       │
AircraftManager       BlueSky traffic simulation
   ▲
   │ batched JSON/UDP traffic snapshots (50 Hz)
   │
BlueSkyCommunicator ◄──────── Python bridge
   │
   ▼
TrafficDisplayWidget ──► transparent predictive overlay (50 Hz)
```

The integration uses separate update loops because the simulator, traffic
model, and display have different timing requirements. The renderer consumes
the latest available state rather than forcing the three applications into one
blocking step.

## C++/Qt components

| Component | Responsibility |
|---|---|
| `XPlaneReceiver` | Polls position, attitude, speed, camera pose, and field of view from XPlaneConnect. |
| `BlueSkyCommunicator` | Receives batched JSON/UDP traffic snapshots and updates the shared model. |
| `AircraftManager` | Stores the latest ownship and traffic states and removes stale traffic after one second. |
| `TrafficDisplayWidget` | Projects 3D relative position into screen coordinates, evaluates threat levels, and renders overlay cues. |
| `MainWindow` | Configures the frameless overlay, focus behavior, status indicators, and macOS window level. |

## Python components

| Component | Responsibility |
|---|---|
| `bluesky_bridge.py` | Connects to BlueSky, maps traffic to X-Plane AI slots, smooths updates, and publishes traffic snapshots to Qt. |
| `generate_collision_scn_from_xplane.py` | Generates repeatable encounter scenarios around the live ownship position. |
| `ui_controller.py` | Switches experimental overlay modes through local UDP commands. |
| `global_hotkey_screenshot.py` | Optional global hotkey helper used when collecting UI screenshots. |
| `xpc.py` | Minimal protocol adapter used by the Python integration layer. |

## Threat-assessment pipeline

For every visible traffic aircraft, the renderer:

1. Converts latitude, longitude, and altitude differences into a local
   north/east/down vector.
2. Rotates that vector by the current camera attitude and projects it through
   the X-Plane field of view.
3. Computes horizontal relative velocity from ownship and traffic speed and
   heading.
4. Estimates tCPA and DCPA, then combines them with current range and vertical
   separation.
5. Assigns advisory, caution, or warning styling and renders an on-screen cue
   or an off-screen direction indicator.

The warning logic is deliberately simple and deterministic so it can support
controlled visualization experiments. It is not a certified collision-
avoidance algorithm.

## State freshness and packet size

- BlueSky traffic is split into batches of 20 aircraft before JSON/UDP
  transmission to avoid oversized datagrams.
- Every traffic update refreshes a local timestamp; tracks that have not been
  updated for one second are removed from the Qt state cache.
- The bridge recycles X-Plane AI slots when a BlueSky callsign disappears and
  moves inactive slots out of view to avoid stale simulator models.
- A configurable exponential smoothing factor (`BS_SMOOTH_ALPHA`, default
  `0.35`) reduces visual jumps in mirrored AI positions.

## Research display modes

The optional controller sends `SYS_MODE:<n>` to local UDP port `8888`:

| Mode | Display |
|---:|---|
| 1 | Hidden baseline |
| 2 | Target symbols and labels without a predictive tunnel |
| 3 | Glow/core predictive tunnel |
| 4 | Ribbed predictive tunnel variant |

These modes were created to compare visualization conditions, not to define an
operational interface standard.

