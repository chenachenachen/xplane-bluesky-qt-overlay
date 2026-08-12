"""Minimal UDP adapter for the XPlaneConnect protocol used by this prototype.

The XPlaneConnect plugin is an external NASA dependency and is not distributed
in this repository. See THIRD_PARTY_NOTICES.md for the upstream project.
"""

import socket
import struct

class XPlaneConnect:
    def __init__(self, xpHost='127.0.0.1', xpPort=49009, port=0, timeout=100):
        self.xpIp = xpHost
        self.xpPort = xpPort
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.settimeout(timeout / 1000.0)
        self.sock.bind(('', port))

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_value, traceback):
        self.close()

    def close(self):
        self.sock.close()

    def sendUDP(self, cmd, body):
        if not isinstance(cmd, bytes): cmd = cmd.encode('utf-8')
        # Four-byte command plus the protocol's null padding byte.
        msg = struct.pack('<4sB', cmd, 0) + body
        self.sock.sendto(msg, (self.xpIp, self.xpPort))

    def readUDP(self):
        try: return self.sock.recv(16384)
        except socket.timeout: return None

    def getPOSI(self, ac=0):
        """Read position using the X-Plane 12 mixed-precision payload."""
        self.sendUDP(b'GETP', struct.pack('<B', ac))
        buffer = self.readUDP()
        if not buffer: return None
        # Aircraft ID + 3 doubles + 4 floats.
        if len(buffer) == 46:
            try:
                return struct.unpack('<dddffff', buffer[6:46])
            except struct.error:
                pass
        # Fallback used by older all-float packets.
        elif len(buffer) >= 34:
            try:
                return struct.unpack('<fffffff', buffer[6:34])
            except struct.error:
                pass
        return None

    def sendDREF(self, dref, values):
        """Write a DataRef and one or more float values."""
        if not isinstance(values, (list, tuple)): values = [values]
        if len(values) > 255: values = values[:255]
        
        float_values = [float(v) for v in values]
        
        if not isinstance(dref, bytes): dref = dref.encode('utf-8')
        if len(dref) > 255: dref = dref[:255]

        # NameLen + Name + Count + FloatArray
        fmt = '<B%dsB%df' % (len(dref), len(float_values))
        body = struct.pack(fmt, len(dref), dref, len(float_values), *float_values)
        
        self.sendUDP(b'DREF', body)

    def sendPOSI(self, values, ac=0):
        """Write an aircraft position with double-precision coordinates."""
        data = list(values) + [-998] * (7 - len(values))
        lat, lon, alt, pitch, roll, hdg, gear = data
        idx = int(ac)
        
        # ID + latitude/longitude/altitude doubles + attitude/gear floats.
        try:
            body = struct.pack('<Bdddffff', idx, float(lat), float(lon), float(alt), 
                               float(pitch), float(roll), float(hdg), float(gear))
            self.sendUDP(b'POSI', body)
        except Exception as e:
            print(f"XPC Error: {e}")
