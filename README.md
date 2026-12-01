
# Real-Time Predictive Traffic Visualization

**C++ · Qt 5 · Python · UDP · Interactive Visualization**

A real-time visualization and simulator integration system developed as part of my master's thesis in Computer Science at TU Darmstadt.

The system integrates independent simulation environments, processes distributed aircraft state data, and transforms complex traffic information into spatially aligned predictive visualization.

![System Overview](docs/images/system-overview.jpeg)

*Predictive traffic visualization integrated into the X-Plane 12 simulator environment.*

## Engineering Challenge

The project addresses three interconnected engineering challenges:

- **System interoperability:** Integrating independent simulation environments with different communication interfaces and update frequencies.
- **Real-time processing:** Maintaining current aircraft states and continuously calculating spatial relationships and potential conflicts.
- **Information visualization:** Transforming multidimensional traffic data into intuitive visual cues while minimizing visual search effort.

The resulting prototype covers the complete workflow from data acquisition and system integration to visualization and experimental validation.

## System Architecture

```mermaid
flowchart TD
    XP["X-Plane 12"]
    BS["BlueSky Traffic Simulation"]

    subgraph Integration["Integration Layer"]
        PB["Python Bridge"]
        XR["XPlaneReceiver"]
        BC["BlueSkyCommunicator"]
    end

    subgraph Application["C++ / Qt Application"]
        AM["AircraftManager"]
        TD["TrafficDisplayWidget"]
        UI["Transparent Traffic Overlay"]
    end

    BS -->|Traffic data| PB
    PB -->|AI aircraft updates| XP
    XP -->|Ownship and camera state| XR
    PB -->|JSON / UDP snapshots| BC
    XR --> AM
    BC --> AM
    AM --> TD
    TD --> UI
```

The architecture separates simulator communication, aircraft state management, and visual presentation. Independent update loops allow components to operate at different frequencies without requiring a single synchronized execution cycle.

See [Architecture Documentation](docs/architecture.md) for component responsibilities and implementation details.

## Core Engineering Features

### 1. Distributed Simulator Integration

- Integration of X-Plane 12 and BlueSky through a Python communication bridge.
- UDP-based state exchange and JSON serialization.
- Dynamic mapping and recycling of simulator AI aircraft slots.
- Batched transmission to control datagram size.

### 2. Real-Time State Management

- Latest-state caching for aircraft data.
- Timestamp-based removal of stale traffic.
- Decoupled communication and presentation update loops.
- Configurable exponential smoothing of mirrored aircraft positions.

### 3. Spatial Projection and Predictive Computation

- Geospatial coordinate transformations.
- Camera-relative projection into screen coordinates.
- Relative-motion analysis using distance and time to closest point of approach (DCPA/tCPA).
- Threat classification based on predicted and current aircraft separation.

### 4. Interactive Traffic Visualization

A transparent Qt overlay presents context-dependent traffic information directly within the simulated external view.

![Multi-aircraft Visualization](docs/images/ConditionC.jpeg)

| Predictive Trackline | Predictive Tunnel |
| --- | --- |
| ![Trackline](docs/images/Trackline_Caution.png) | ![Tunnel](docs/images/Tunnel_Warning.png) |
| Projected traffic movement | Spatial conflict visualization |

Visual representations include traffic symbols, spatial data labels, predictive tracklines, directional indicators and graded threat cues.

## Performance & Validation

The prototype was evaluated through performance measurements, controlled traffic scenarios and a human-in-the-loop user study.

| Metric | Observed Result |
| --- | --- |
| End-to-end latency | ~30.1 ms |
| Rendering performance (20 aircraft) | ~55 FPS |
| Rendering performance (100 aircraft) | ≥30 FPS |
| Human-in-the-loop study | 9 participants |

| Rendering Scalability | Latency Distribution |
| --- | --- |
| ![FPS](docs/images/fps_curve.png) | ![Latency](docs/images/latency_distribution.png) |

These results describe the evaluated research configuration and are not general performance guarantees.

## Engineering Validation

- Repeatable synthetic traffic scenarios
- Automated scenario-generation tests
- Continuous integration for Qt builds
- Python and shell syntax checks
- Local simulator integration testing

The prototype is intended for research and visualization experiments, not operational or safety-certified collision avoidance.

