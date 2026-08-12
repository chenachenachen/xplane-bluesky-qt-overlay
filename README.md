# X-Plane–BlueSky Qt Overlay

A curated portfolio version of my master's thesis prototype for predictive
air-traffic visualization. The system combines X-Plane 12 ownship state,
BlueSky traffic simulation, a Python/UDP synchronization layer, and a
transparent C++/Qt overlay.

![Predictive traffic overlay rendered over X-Plane](docs/images/overlay-glow-tunnel.png)

The project demonstrates real-time simulator integration, UDP state handling,
geospatial projection, DCPA/tCPA-based threat assessment, and interactive
traffic visualization. It is a research prototype—not a complete avionics
product, a flight-certified warning system, or an autonomous
collision-avoidance solution.

## What I built

- A transparent, always-on-top Qt 5 overlay that keeps input focused on the
  simulator while rendering traffic symbology over the out-the-window view.
- Direct XPlaneConnect polling for ownship position, attitude, camera pose, and
  field of view at a nominal 50 Hz.
- A Python bridge that reads BlueSky traffic, batches JSON/UDP snapshots for the
  Qt client at 50 Hz, and mirrors simulated traffic into X-Plane AI slots at
  20 Hz.
- A latest-state aircraft cache with stale-track cleanup and separate update
  rates for simulator I/O and presentation.
- Relative-motion threat assessment using time to closest point of approach
  (tCPA), distance at closest point of approach (DCPA), vertical separation,
  and near-range override thresholds.
- Predictive tunnel cues, off-screen warnings, target-category symbology, and
  experimental display modes controlled over a small local UDP interface.

## Architecture

![System architecture](docs/images/architecture.png)

The Qt application reads ownship state directly from X-Plane and receives
traffic snapshots from the bridge. The bridge obtains BlueSky traffic through
BlueSky's client API and optionally mirrors those aircraft into X-Plane for a
consistent visual scene. Details are in [docs/architecture.md](docs/architecture.md).

## Repository contents

```text
.
├── src/qt/                 C++/Qt overlay, state model, projection, rendering
├── src/python/             BlueSky/X-Plane bridge and experiment utilities
├── scenarios/              Representative BlueSky scenarios only
├── config/                 Reproducible BlueSky network configuration
├── scripts/                Dependency setup and safe local launcher
├── tests/                  Small unit tests for scenario generation
├── docs/                   Architecture notes and author-generated figures
└── .github/workflows/      Clean Linux build and syntax checks
```

Generated files, virtual environments, logs, raw evaluation data, the thesis
PDF, participant data, and third-party source/binaries are intentionally
excluded.

## Build the Qt overlay

Requirements:

- A C++ compiler
- Qt 5 development tools with `core`, `widgets`, and `network`
- `qmake` and `make`

From the repository root:

```bash
mkdir build
cd build
qmake ../src/qt/xplane-bluesky-qt-overlay.pro
make -j4
```

On macOS, the executable is normally created at:

```text
build/XPlaneBlueSkyOverlay.app/Contents/MacOS/XPlaneBlueSkyOverlay
```

The Qt overlay can be compiled without X-Plane or BlueSky. Full integration
requires the external software below.

## Run the full prototype

### 1. Install the external simulators

- Install X-Plane 12 separately.
- Install and enable the official
  [NASA XPlaneConnect plugin](https://github.com/nasa/XPlaneConnect) in
  `X-Plane 12/Resources/plugins/`.

Neither X-Plane nor XPlaneConnect is distributed in this repository.

### 2. Set up the pinned BlueSky checkout

On macOS or Linux:

```bash
./scripts/setup_dependencies.sh
```

The script clones BlueSky revision
`1c7c16382ddb183455a8d58cc219112e38a8c36b` into the ignored
`third_party/bluesky` directory, creates `.venv`, installs dependencies, and
copies the portfolio scenarios and configuration into the local checkout.

### 3. Build and launch

Start X-Plane with XPlaneConnect enabled, build the Qt application as shown
above, then run:

```bash
./scripts/start_collaboration_stack.sh
```

The launcher tracks and stops only the processes it starts. It does not issue
broad process-kill commands. If the Qt executable is elsewhere, supply it
explicitly:

```bash
QT_EXEC=/absolute/path/to/XPlaneBlueSkyOverlay \
  ./scripts/start_collaboration_stack.sh
```

In the BlueSky console, load a representative encounter such as:

```text
IC portfolio/Act_02_HeadOn.scn
```

## Local interfaces

| Interface | Default | Purpose |
|---|---:|---|
| XPlaneConnect UDP | `49009` | Ownship polling and AI-aircraft state updates |
| Bridge → Qt UDP | `49004` | Batched JSON traffic snapshots |
| BlueSky client ports | `11000` / `11001` | BlueSky event and stream channels |
| Experiment control UDP | `8888` | Display-mode and screenshot commands |

All interfaces bind to or target the local machine by default. There are no
credentials, cloud services, or telemetry integrations in the project.

## Evaluation snapshots

The repository includes two author-generated plots from local prototype tests.
They document the behavior of the evaluated setup; they are not general
performance claims for other hardware or simulator configurations.

![Frame rate as traffic count increases](docs/images/fps-scaling.png)

![Measured end-to-end latency distributions](docs/images/latency-distribution.png)

## Validation

The GitHub Actions workflow is configured to perform a clean Qt 5 build on
Ubuntu, run the scenario-generator unit tests, and check Python and shell
syntax. Running the complete system is necessarily a local integration test
because X-Plane is commercial desktop software and the overlay depends on a
live simulator view.

## Scope, authorship, and limitations

This repository is a source-only, recruiter-facing snapshot of the integration
and visualization work from my master's thesis. It intentionally avoids
claiming production readiness. The scenarios are synthetic, and no
research-participant records or confidential university material are included.

The prototype assumes localhost communication and a fixed X-Plane AI-slot
mapping. Threat thresholds are research parameters, not operational guidance.
The macOS overlay behavior received the most integration testing; Linux CI
verifies that the portable Qt code still compiles.

Third-party projects are referenced but not vendored. See
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The original material in this
repository is visible for portfolio review under the terms in [LICENSE](LICENSE).
