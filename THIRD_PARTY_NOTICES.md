# Third-party notices

This repository contains only the portfolio project's integration code. It
does not redistribute the simulators, plugins, frameworks, virtual
environments, or binary packages listed below.

## BlueSky Open Air Traffic Simulator

- Upstream: <https://github.com/TUDelft-CNS-ATM/bluesky>
- Reproducible revision used by this project:
  `1c7c16382ddb183455a8d58cc219112e38a8c36b`
- The upstream `LICENSE` at that revision identifies BlueSky as MIT-licensed.

The dependency setup script checks out this exact revision under the ignored
`third_party/` directory. BlueSky source is not committed here.

## NASA XPlaneConnect

- Upstream: <https://github.com/nasa/XPlaneConnect>
- License and notices: see the upstream `license.pdf` and README.

XPlaneConnect is an external research tool and X-Plane plugin. The plugin and
its binaries are not included. `src/python/xpc.py` is the project's small
interoperability adapter for the subset of the XPlaneConnect UDP protocol used
by the prototype.

## Qt

- Project: <https://www.qt.io/>
- Licensing: <https://www.qt.io/licensing/>

Qt is a build/runtime dependency and is not included in this repository.

## X-Plane

X-Plane is commercial software from Laminar Research and is not included.
X-Plane names and trademarks belong to their respective owners.

