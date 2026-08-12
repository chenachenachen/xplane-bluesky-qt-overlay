#!/usr/bin/env python3
"""Synchronize BlueSky traffic with X-Plane and the Qt overlay."""

import sys
import json
import socket
import time
import os
import math
import copy
from pathlib import Path

try:
    import xpc
except ImportError as exc:
    raise SystemExit("Error: xpc.py is missing from src/python.") from exc

# BlueSky is an external dependency and is intentionally not vendored. The
# setup script installs the pinned checkout in third_party/bluesky. Override
# this location with BLUESKY_HOME when using another checkout.
REPO_ROOT = Path(__file__).resolve().parents[2]
bluesky_path = Path(
    os.environ.get("BLUESKY_HOME", REPO_ROOT / "third_party" / "bluesky")
).expanduser().resolve()
if bluesky_path.exists() and str(bluesky_path) not in sys.path:
    sys.path.insert(0, str(bluesky_path))

try:
    import bluesky as bs
    from bluesky import stack
    import importlib
    Client = importlib.import_module("bluesky.network.client").Client
    TrafficProxy = importlib.import_module("bluesky.core.trafficproxy").TrafficProxy
except ImportError as exc:
    raise SystemExit(
        "Error: BlueSky is unavailable. Run scripts/setup_dependencies.sh "
        "or set BLUESKY_HOME to a compatible checkout."
    ) from exc

# =========================================================================
#  X-Plane AI slots configuration
# =========================================================================
XP_SLOT_CONFIG = {
    "ROTOR": [1, 2],           # Sikorsky S-76C
    "UAV": [3, 4],             # Cirrus Vision SF50 as a small-aircraft proxy
    "HEAVY": [5, 6],           # Airbus A330-300
    "DEFAULT": [7, 8, 9, 10],  # Boeing 737-800
    "EXTRA": list(range(11, 20)),
}

class BlueSkyBridge:
    def __init__(self, qt_host='127.0.0.1', qt_port=49004):
        self.qt_host = qt_host
        self.qt_port = qt_port
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.client = Client()
        self.xp_client = xpc.XPlaneConnect()
        
        self.ai_mapping = {} 
        self.slots_pool = copy.deepcopy(XP_SLOT_CONFIG)
        self.traf_proxy = None
        self.last_sent_state = {}  
        self.smooth_alpha = float(os.getenv("BS_SMOOTH_ALPHA", "0.35"))
        
        self.connect_to_bluesky()

    def connect_to_bluesky(self):
        try:
            self.client.connect(hostname='127.0.0.1', recv_port=11000, send_port=11001)
            time.sleep(0.5)
            self.traf_proxy = TrafficProxy()
            self.client.subscribe(b'ACDATA', actonly=True)
        except Exception as exc:
            print("BlueSky connection failed: {}".format(exc))

    def assign_slot(self, callsign, model):
        if callsign in self.ai_mapping:
            return self.ai_mapping[callsign]
        
        m = model.upper()
        c = callsign.upper()
        needed_type = "DEFAULT"
        
        # Match the model families used by the scenario generator.
        if "R44" in m or "HELI" in m or "HELI" in c: 
            needed_type = "ROTOR"
        elif "MQ" in m or "UAV" in m or "UAV" in c: 
            needed_type = "UAV"
        elif "B74" in m or "A33" in m or "HEAVY" in m or "HEAVY" in c: 
            needed_type = "HEAVY"
        else:
            needed_type = "DEFAULT"
            
        slot = -1
        if len(self.slots_pool[needed_type]) > 0:
            slot = self.slots_pool[needed_type].pop(0)
        elif len(self.slots_pool["DEFAULT"]) > 0:
            slot = self.slots_pool["DEFAULT"].pop(0)
        elif len(self.slots_pool["EXTRA"]) > 0:
            slot = self.slots_pool["EXTRA"].pop(0)
            
        if slot != -1:
            self.ai_mapping[callsign] = slot
            print(f"Assigned {callsign} ({model}) to X-Plane slot {slot} [{needed_type}]")
        return slot

    def get_traffic_list(self):
        self.client.update()
        data = []
        current_callsigns = set()

        if self.traf_proxy and self.traf_proxy.ntraf > 0:
            for i in range(self.traf_proxy.ntraf):
                cs = str(self.traf_proxy.id[i])

                hdg = float(getattr(self.traf_proxy, 'trk', [0.0])[i]) if hasattr(self.traf_proxy, 'trk') else 0.0
                if hasattr(self.traf_proxy, 'hdg'):
                    hdg = float(self.traf_proxy.hdg[i])

                if cs in ["OWN001", "OWN"]:
                    continue

                current_callsigns.add(cs)
                gs_ms = float(self.traf_proxy.gs[i])
                speed_kts = gs_ms * 1.94384

                model = ""
                raw_model = getattr(self.traf_proxy, 'type', getattr(self.traf_proxy, 'actype', None))
                if raw_model is not None:
                    if isinstance(raw_model, list) and i < len(raw_model): raw_model = raw_model[i]
                    if isinstance(raw_model, bytes): model = raw_model.decode('utf-8', errors='ignore').strip()
                    else: model = str(raw_model).strip()

                if not model or model == "B744":
                    c_up = cs.upper()
                    if "HELI" in c_up or "R44" in c_up: model = "R44"
                    elif "UAV" in c_up or "MQ" in c_up: model = "MQ9"
                    elif "HEAVY" in c_up: model = "B744"
                    elif "TFC" in c_up: model = "A320"
                    else: model = "A320"

                self.assign_slot(cs, model)

                lat = float(self.traf_proxy.lat[i])
                lon = float(self.traf_proxy.lon[i])
                alt_ft = float(self.traf_proxy.alt[i]) * 3.28084

                data.append({
                    'callsign': cs,
                    'latitude': lat,
                    'longitude': lon,
                    'altitude': alt_ft,
                    'heading': hdg,
                    'speed': speed_kts,
                    'isOwnship': False,
                    'model': model
                })

        # Release simulator slots and smoothing state for disappeared tracks.
        dead_callsigns = [c for c in self.ai_mapping.keys() if c not in current_callsigns]
        for c in dead_callsigns:
            freed_slot = self.ai_mapping.pop(c)
            self.last_sent_state.pop(c, None)
            for cat, slots_list in XP_SLOT_CONFIG.items():
                if freed_slot in slots_list:
                    self.slots_pool[cat].append(freed_slot)
                    self.slots_pool[cat].sort()
                    print(f"Recycled slot {freed_slot} from deleted aircraft {c}")
                    break

        return data

    def update_xplane(self, traffic):
        if not self.xp_client: return
        
        try:
            overrides = [0] + [1] * 19
            self.xp_client.sendDREF("sim/operation/override/override_planepath", overrides)
        except OSError:
            pass
        
        active_slots = set()
        
        for ac in traffic:
            cs = ac['callsign']
            if cs in self.ai_mapping:
                slot = self.ai_mapping[cs]
                active_slots.add(slot)
                
                target_alt_m = ac['altitude'] / 3.28084
                target_lat = ac['latitude']
                target_lon = ac['longitude']
                target_hdg = ac['heading']

                prev = self.last_sent_state.get(cs)
                if prev is not None:
                    dlat = target_lat - prev['lat']
                    dlon = target_lon - prev['lon']
                    dalt = target_alt_m - prev['alt_m']

                    deg_3nm = 3.0 / 60.0
                    if abs(dlat) > deg_3nm or abs(dlon) > deg_3nm:
                        smooth_lat = target_lat
                        smooth_lon = target_lon
                        smooth_alt_m = target_alt_m
                    else:
                        a = self.smooth_alpha
                        smooth_lat = prev['lat'] + a * dlat
                        smooth_lon = prev['lon'] + a * dlon
                        smooth_alt_m = prev['alt_m'] + a * dalt
                else:
                    smooth_lat = target_lat
                    smooth_lon = target_lon
                    smooth_alt_m = target_alt_m

                self.last_sent_state[cs] = {
                    'lat': smooth_lat,
                    'lon': smooth_lon,
                    'alt_m': smooth_alt_m,
                    'hdg': target_hdg,
                }

                self.xp_client.sendPOSI([
                    smooth_lat, smooth_lon, smooth_alt_m,
                    0, 0, target_hdg, 1.0
                ], slot)

        # Move inactive X-Plane AI slots out of view to avoid stale models.
        for s in range(1, 20):
            if s not in active_slots:
                try:
                    self.xp_client.sendPOSI([-89.0, 0.0, -5000.0, 0, 0, 0, 0], s)
                except OSError:
                    pass

    def run(self):
        print("Bridge Running (20Hz XP / 50Hz Qt)...")
        next_qt = time.time()
        next_xp = time.time()
        
        while True:
            now = time.time()
            traffic = self.get_traffic_list()
            
            # Publish small batches to Qt at 50 Hz.
            if now >= next_qt:
                current_time_ms = int(time.time() * 1000)
                
                chunk_size = 20
                total_ac = len(traffic)
                
                if total_ac == 0:
                    # An empty snapshot tells Qt to clear stale traffic.
                    msg = {
                        'type': 'aircraft_data', 
                        'data': [], 
                        'timestamp_ms': current_time_ms,
                        'batch_index': 0,
                        'total_batches': 1
                    }
                    self.sock.sendto(json.dumps(msg).encode(), (self.qt_host, self.qt_port))
                else:
                    chunks = [traffic[i:i + chunk_size] for i in range(0, total_ac, chunk_size)]
                    total_batches = len(chunks)
                    
                    for idx, chunk in enumerate(chunks):
                        msg = {
                            'type': 'aircraft_data', 
                            'data': chunk, 
                            'timestamp_ms': current_time_ms,
                            'batch_index': idx,
                            'total_batches': total_batches
                        }
                        self.sock.sendto(json.dumps(msg).encode(), (self.qt_host, self.qt_port))
                
                next_qt += 0.02
            
            # Mirror traffic into X-Plane at 20 Hz.
            if now >= next_xp:
                self.update_xplane(traffic) 
                next_xp += 0.05
            
            time.sleep(0.001)

if __name__ == '__main__':
    BlueSkyBridge().run()
