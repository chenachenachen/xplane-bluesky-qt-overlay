#!/usr/bin/env python3
"""Generate synthetic BlueSky encounters around the live X-Plane ownship."""

import argparse
import math
import os
import sys
import time
from pathlib import Path

PYTHON_DIR = Path(__file__).resolve().parent
REPO_ROOT = PYTHON_DIR.parents[1]
if str(PYTHON_DIR) not in sys.path:
    sys.path.insert(0, str(PYTHON_DIR))

try:
    import xpc
except ImportError as exc:
    raise SystemExit("Error: cannot import xpc.py from src/python.") from exc


def offset_lat_lon(lat_deg, lon_deg, north_nm, east_nm):
    """Offset a WGS-84 position using the local nautical-mile approximation."""
    lat_rad = math.radians(lat_deg)
    delta_lat = north_nm / 60.0
    delta_lon = 0.0
    if abs(math.cos(lat_rad)) >= 1e-6:
        delta_lon = east_nm / (60.0 * math.cos(lat_rad))
    return lat_deg + delta_lat, lon_deg + delta_lon


def relative_position(base_lat, base_lon, heading_deg, forward_nm, right_nm):
    heading_rad = math.radians(heading_deg)
    north_nm = (
        forward_nm * math.cos(heading_rad)
        - right_nm * math.sin(heading_rad)
    )
    east_nm = (
        forward_nm * math.sin(heading_rad)
        + right_nm * math.cos(heading_rad)
    )
    return offset_lat_lon(base_lat, base_lon, north_nm, east_nm)


def write_scenario(path, title, ownship, targets):
    """Write a minimal BlueSky scenario file."""
    own_lat, own_lon, own_heading, own_alt_ft = ownship
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8") as scenario:
        scenario.write("# {}\n".format(title))
        scenario.write("00:00:00.00>DEL *\n")
        scenario.write("00:00:00.00>HOLD\n")
        scenario.write(
            "00:00:00.00>PAN {:.6f} {:.6f}\n".format(own_lat, own_lon)
        )
        scenario.write("00:00:00.00>ZOOM 2.0\n")
        scenario.write("00:00:00.00>ASAS ON\n")
        scenario.write(
            "00:00:00.00>CRE OWN001,B744,{:.6f},{:.6f},{:.1f},{:.0f},150\n".format(
                own_lat, own_lon, own_heading, own_alt_ft
            )
        )
        for target in targets:
            scenario.write(
                "00:00:00.00>CRE {callsign},{model},{lat:.6f},{lon:.6f},"
                "{heading:.1f},{altitude:.0f},{speed:.0f}\n".format(**target)
            )
        scenario.write("00:00:00.00>OP\n")


def make_target(ownship, callsign, model, forward_nm, right_nm,
                heading_offset, speed, altitude_offset):
    own_lat, own_lon, own_heading, own_alt_ft = ownship
    lat, lon = relative_position(
        own_lat, own_lon, own_heading, forward_nm, right_nm
    )
    return {
        "callsign": callsign,
        "model": model,
        "lat": lat,
        "lon": lon,
        "heading": (own_heading + heading_offset) % 360.0,
        "altitude": own_alt_ft + altitude_offset,
        "speed": speed,
    }


def generate_scenarios(client, output_dir):
    position = client.getPOSI(0)
    if not position:
        return False

    lat, lon, altitude_m, _, _, heading, _ = position
    ownship = (lat, lon, heading, altitude_m * 3.28084)

    head_on = [
        make_target(ownship, "TFC01", "A320", 5.5, 0.1, 178, 240, 400),
        make_target(ownship, "HELI1", "R44", 3.0, 0.7, 0, 90, 1200),
    ]
    crossing = [
        make_target(ownship, "TFC02", "B738", 4.2, -1.0, 90, 210, 500),
        make_target(ownship, "UAV01", "MQ9", 3.2, 0.9, 0, 140, 1100),
    ]
    mixed = [
        make_target(ownship, "HEAVY1", "B744", 3.5, 0.8, 195, 250, 400),
        make_target(ownship, "HELI2", "R44", 2.7, -1.0, 0, 90, 1200),
        make_target(ownship, "TFC03", "C172", 3.8, -0.4, 0, 120, 1600),
    ]

    write_scenario(output_dir / "live_head_on.scn", "Live head-on encounter", ownship, head_on)
    write_scenario(output_dir / "live_crossing.scn", "Live crossing encounter", ownship, crossing)
    write_scenario(output_dir / "live_mixed.scn", "Live mixed-traffic encounter", ownship, mixed)
    return True


def parse_args():
    default_output = Path(
        os.environ.get(
            "BLUESKY_SCENARIO_DIR", REPO_ROOT / "scenarios" / "generated"
        )
    )
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=default_output)
    parser.add_argument("--interval", type=float, default=1.0)
    parser.add_argument("--once", action="store_true")
    return parser.parse_args()


def main():
    args = parse_args()
    output_dir = args.output.expanduser().resolve()
    with xpc.XPlaneConnect() as client:
        while True:
            if generate_scenarios(client, output_dir):
                print("Updated live scenarios in {}".format(output_dir))
            else:
                print("Waiting for X-Plane/XPlaneConnect...")
            if args.once:
                break
            time.sleep(max(args.interval, 0.1))


if __name__ == "__main__":
    main()

