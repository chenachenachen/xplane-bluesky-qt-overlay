[![Build and syntax checks](https://github.com/chenachenachen/xplane-bluesky-qt-overlay/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/chenachenachen/xplane-bluesky-qt-overlay/actions/workflows/build.yml)

**C++ · Qt 5 · Python · UDP · Real-Time Systems · Interactive Visualization**

A research software prototype developed for my master's thesis in Computer Science at TU Darmstadt. It integrates X-Plane 12 and BlueSky to process distributed aircraft state data, predict traffic conflicts and display spatially aligned visual cues in the simulator's out-the-window view.

![Predictive traffic overlay integrated into X-Plane 12](docs/images/ConditionC.jpeg)

*Integrated simulator view with context-dependent traffic symbology and predictive visualization.*

| End-to-end latency | Rendering at 20 aircraft | Rendering at 100 aircraft |
| :---: | :---: | :---: |
| ~30.1 ms | ~55 FPS | ≥30 FPS |

*Measurements from the evaluated research prototype configuration.*

## Engineering Challenge

The project connects three engineering problems: interoperability between independent simulators, real-time processing of aircraft states arriving at different rates, and the conversion of spatial and predictive information into usable visual cues.

My work spans system design, middleware development, C++/Qt application implementation, visualization design, performance profiling and human-in-the-loop evaluation.

## System Architecture

```mermaid
flowchart TD
    subgraph SIM["Simulation Environment"]
        XP["X-Plane 12 / XPlaneConnect"]
        BS["BlueSky Traffic Simulation"]
    end

    PB["Python Bridge<br/>Traffic batching / AI-slot management"]

    subgraph QT["C++ / Qt Application"]
        XR["XPlaneReceiver"]
        BC["BlueSkyCommunicator"]
        AM["AircraftManager"]
        TD["TrafficDisplayWidget"]
        UI["Transparent Overlay"]
        XR --> AM
        BC --> AM
        AM -->|Latest state| TD
        TD -->|QPainter rendering| UI
    end

    BS -->|Client API| PB
    PB -->|AI-slot updates / 20 Hz| XP
    XP -->|Ownship and camera polling / 50 Hz| XR
    PB -->|JSON over UDP / 50 Hz| BC
```

Simulator communication, state storage and presentation are separated into distinct components. The display reads the most recent available state rather than blocking on a synchronized simulator step. Frequencies in the diagram are nominal configuration values, not measurements of fresh simulation data availability.

See [Architecture Documentation](docs/architecture.md) for module responsibilities, communication flow and experimental display modes.

## Core Engineering Features

### 1. Simulator Integration and Communication

- Python middleware connects BlueSky traffic to X-Plane and the Qt visualization client.
- JSON/UDP snapshots are published at a nominal 50 Hz, with traffic grouped into batches of 20 aircraft to limit datagram size.
- X-Plane AI slots are dynamically assigned and reused; mirrored aircraft positions are updated at 20 Hz.
- Configurable exponential smoothing (`BS_SMOOTH_ALPHA`, default `0.35`) reduces visible jumps in mirrored positions.

### 2. Real-Time State Management

- The Qt application polls ownship position, attitude and camera parameters through XPlaneConnect.
- `AircraftManager` maintains a latest-state cache; traffic tracks expire after one second without an update.
- Communication and display updates run on separate cycles, allowing the renderer to work with available state without waiting for every incoming packet.

### 3. Spatial Projection and Predictive Computation

- Aircraft positions are converted from geodetic coordinates into a local North-East-Down (NED) frame.
- Camera orientation and field of view determine screen-space projection.
- Relative horizontal motion is used to estimate time and distance to closest point of approach (tCPA and DCPA).
- Threat styling incorporates predicted separation, current distance and vertical separation, with near-range override logic.

### 4. Real-Time Visualization and Interaction

- Custom rendering using Qt Widgets and QPainter in a frameless, transparent overlay.
- Spatially aligned traffic symbols, dynamic labels and off-screen directional indicators.
- Predictive tracklines and conflict tunnels with advisory, caution and warning styling.
- Local UDP control of experimental display modes for comparative evaluation.

| Predictive Trackline | Predictive Conflict Tunnel |
<table>
  <tr>
    <th width="50%">Predictive Trackline</th>
    <th width="50%">Predictive Conflict Tunnel</th>
  </tr>
  <tr>
    <td align="center">
      <img src="docs/images/Trackline_Caution.png" width="450">
    </td>
    <td align="center">
      <img src="docs/images/Tunnel_Warning.png" width="450">
    </td>
  </tr>
  <tr>
    <td align="center">Visualizes projected aircraft movement.</td>
    <td align="center">Communicates potential conflicts through spatial cues.</td>
  </tr>
</table>
## Performance and Validation

### Technical Performance

| Metric | Observed result |
| --- | ---: |
| End-to-end latency | ~30.1 ms |
| Rendering performance (20 aircraft) | ~55 FPS |
| Rendering performance (100 aircraft) | ≥30 FPS |

| Rendering Scalability | Latency Distribution |
| :---: | :---: |
| ![Rendering performance as aircraft count increases](docs/images/fps-scaling.png) | ![Measured latency distribution](docs/images/latency-distribution.png) |

The figures characterize the tested prototype and simulator configuration; they do not establish performance guarantees on other hardware or operating systems.

### Human-Centered Evaluation

A controlled study with nine participants compared different traffic display conditions. The evaluation examined visual search performance, situation awareness and subjective workload. Results indicated reduced visual search effort with overlay-based presentation and benefits from predictive cues. The small sample and desktop simulator setting limit generalization.

### Engineering Verification

GitHub Actions runs a clean Qt 5 build on Ubuntu 24.04, Python scenario-generation unit tests, Python compilation checks and shell syntax checks. Synthetic encounter scenarios support local integration experiments.

The automated workflow does **not** validate the complete simulator stack, every C++ algorithm or operational collision avoidance. Full integration testing requires a live X-Plane environment.

[View CI workflow and run history](https://github.com/chenachenachen/xplane-bluesky-qt-overlay/actions/workflows/build.yml)

## Repository Structure

```text
.
├── src/
│   ├── qt/                 Application, state management, projection and rendering
│   └── python/             Simulator middleware and experiment utilities
├── config/                 BlueSky connection configuration
├── scenarios/              Synthetic encounter scenarios
├── scripts/                Dependency setup and local stack launcher
├── tests/                  Scenario-generation tests
├── docs/                   Architecture notes and evaluation figures
└── .github/workflows/       Automated build and validation
```

## Build and Run

### 1. Build the Qt Application

Requirements: a C++11-capable compiler, Qt 5 Core/Widgets/Network development libraries, `qmake` and `make`.

From the repository root:

```bash
mkdir -p build
cd build
qmake ../src/qt/xplane-bluesky-qt-overlay.pro
make -j4
cd ..
```

The Qt application can be compiled without the external simulators. On macOS, the expected executable is `build/XPlaneBlueSkyOverlay.app/Contents/MacOS/XPlaneBlueSkyOverlay`.

### 2. Prepare External Dependencies

Install X-Plane 12 and enable the [NASA XPlaneConnect plugin](https://github.com/nasa/XPlaneConnect) in its `Resources/plugins/` directory. These components are not included in this repository.

On macOS or Linux, run from the repository root:

```bash
./scripts/setup_dependencies.sh
```

The setup script checks out a pinned BlueSky revision (`1c7c16382ddb183455a8d58cc219112e38a8c36b`), creates a local Python virtual environment, installs dependencies and copies the example scenarios and configuration.

### 3. Launch the Integrated Prototype

Start X-Plane with XPlaneConnect enabled, then run:

```bash
./scripts/start_collaboration_stack.sh
```

The launcher starts BlueSky, the middleware, the live scenario generator and the Qt overlay if its executable is available. The default executable path is the macOS app bundle. For other build locations, specify the executable explicitly:

```bash
QT_EXEC=/absolute/path/to/XPlaneBlueSkyOverlay \
  ./scripts/start_collaboration_stack.sh
```

In the BlueSky console, load an example scenario:

```text
IC portfolio/Act_02_HeadOn.scn
```

Use `Ctrl+C` to terminate the processes managed by the launcher.

### 4. Run Automated Checks

From the repository root:

```bash
python3 -m unittest discover -s tests -v
python3 -m compileall -q src/python
bash -n scripts/setup_dependencies.sh
bash -n scripts/start_collaboration_stack.sh
```

## Local Communication Interfaces

| Interface | Default port | Purpose |
| --- | --- | --- |
| XPlaneConnect UDP | `49009` | Ownship polling and AI-slot updates |
| Python bridge to Qt UDP | `49004` | JSON traffic-state batches |
| BlueSky client channels | `11000`, `11001` | Event and streaming communication |
| Experiment controller UDP | `8888` | Local display control |

The default configuration uses local communication and requires no cloud service or account credentials.

## Scope and Limitations

- This repository contains a curated research prototype, not a production-ready avionics product or certified collision-avoidance system.
- The current implementation assumes local communication and a configured set of X-Plane AI slots. The latest-state approach does not guarantee delivery or ordering of UDP packets.
- Threat thresholds are experimental parameters rather than operational guidance.
- Integration testing focused on macOS; Linux CI verifies the Qt build and automated checks, not simulator integration or overlay behavior on every platform.
- Third-party simulator binaries, private research materials and participant records are excluded.

## Documentation and License

- [Architecture Documentation](docs/architecture.md)
- [Third-Party Notices](THIRD_PARTY_NOTICES.md)
- [License](LICENSE)

The original source and documentation are publicly visible for portfolio review and technical evaluation under the repository's license. Third-party components remain subject to their own terms.
- Local simulator integration testing

The prototype is intended for research and visualization experiments, not operational or safety-certified collision avoidance.

