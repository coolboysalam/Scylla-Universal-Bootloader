"""STM32 USB staging client. Never sends COMMIT or REBOOT."""
import argparse
import pathlib
import secrets
import struct
import time
import zlib
try:
    from .scylla_serial import encode, decode, ports
    from .scylla_package import manifest, MAX_IMAGE
    from .scylla_probe import exchange
except ImportError:
    from scylla_serial import encode, decode, ports
    from scylla_package import manifest, MAX_IMAGE
    from scylla_probe import exchange

def request(stream, cmd, seq, payload=b"", timeout=60):
    frame=encode(cmd,seq,payload)
    if stream.write(frame)!=len(frame):
        raise IOError("Short write")
    deadline=time.monotonic()+timeout
    def read_exact(n):
        b=bytearray()
        while len(b)<n and time.monotonic()<deadline:
            b.extend(stream.read(n-len(b)))
        if len(b)!=n: raise TimeoutError("Response timeout; do not retry an uncertain operation")
        return bytes(b)
    header=read_exact(8)
    if header[:3]!=b"SC\x01" or int.from_bytes(header[6:8],"little")!=6:
        raise ValueError("Unexpected response header")
    command, sequence, p=decode(header+read_exact(10))
    if command!=cmd|128 or sequence!=seq:
        raise ValueError("Response identity mismatch")
    status,phase,received=struct.unpack("<BBI",p)
    if status: raise ValueError(f"Device rejected command {cmd}: {status}, phase {phase}")
    return phase,received

def transfer(stream,data,seq=0,progress=lambda done,total:None):
    manifest(data)
    def send(cmd,p=b""):
        nonlocal seq
        seq=(seq+1)&65535
        return request(stream,cmd,seq,p)
    if send(2)!=(0,0): raise ValueError("Device session is not idle")
    if send(3,struct.pack("<II",len(data),zlib.crc32(data)))!=(1,0):
        raise ValueError("BEGIN state mismatch")
    for off in range(0,len(data),512):
        chunk=data[off:off+512]
        if send(4,struct.pack("<I",off)+chunk)!=(1,off+len(chunk)):
            raise ValueError("WRITE state mismatch")
        progress(off+len(chunk),len(data))
    if send(5)!=(2,len(data)): raise ValueError("VERIFY state mismatch")
    # Explicit cleanup: validation only, not a persistent pending installation.
    if send(7)!=(0,0): raise ValueError("ABORT cleanup not confirmed")
    return {"bytes":len(data),"crc32":f"{zlib.crc32(data):08X}","verified":True,"installed":False}

def run(port,vid,pid,path):
    if not 1<=vid<=65535 or not 1<=pid<=65535:
        raise ValueError("Authorized nonzero USB identity required")
    if not any(p["port"]==port and p["vid"]==vid and p["pid"]==pid for p in ports()):
        raise ValueError("Port identity mismatch")
    with pathlib.Path(path).open("rb") as f:data=f.read(MAX_IMAGE+1)
    manifest(data)
    import serial
    s=serial.Serial(port=None,baudrate=115200,timeout=.1,write_timeout=5)
    s.port=port;s.dtr=False;s.rts=False
    try:
        s.open()
        exchange(s,secrets.randbelow(65536))
        return transfer(s,data,secrets.randbelow(65536))
    finally:s.close()

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("port");p.add_argument("firmware")
    p.add_argument("--vid",type=lambda x:int(x,0),required=True)
    p.add_argument("--pid",type=lambda x:int(x,0),required=True)
    p.add_argument("--isolated-recovery-confirmed",action="store_true")
    a=p.parse_args()
    if not a.isolated_recovery_confirmed:p.error("Physically isolate actuator power; use a dedicated recovery SD card")
    print(run(a.port,a.vid,a.pid,a.firmware))
