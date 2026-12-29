"""Read-only INFO probe for an explicitly selected Scylla USB identity."""
import argparse
import json
import secrets
import time
try:
    from .scylla_serial import encode,decode,ports
except ImportError:
    from scylla_serial import encode,decode,ports

def exchange(stream,seq,timeout=3.0):
    request=encode(1,seq)
    if stream.write(request)!=len(request):raise ValueError("Short serial write")
    deadline=time.monotonic()+timeout
    def read_exact(n):
        data=bytearray()
        while len(data)<n and time.monotonic()<deadline:
            data.extend(stream.read(n-len(data)))
        if len(data)!=n:raise TimeoutError("INFO response timed out")
        return bytes(data)
    header=read_exact(8)
    if header[:3]!=b"SC\x01":raise ValueError("Unexpected response header")
    size=int.from_bytes(header[6:8],"little")
    if size>516:raise ValueError("Response too long")
    cmd,returned,payload=decode(header+read_exact(size+4))
    if cmd!=0x81 or returned!=seq or not payload or payload[0]!=0:
        raise ValueError("Unexpected INFO response")
    info=payload[1:].decode("ascii")
    if not info.startswith("SCYLLA-V1;STM32H723;"):
        raise ValueError("Unexpected board identity")
    return {"info":info,"sequence":seq}
def probe(port,vid,pid):
    if not 1<=vid<=65535 or not 1<=pid<=65535:raise ValueError("Explicit nonzero VID/PID required")
    if not any(p["port"]==port and p["vid"]==vid and p["pid"]==pid for p in ports()):
        raise ValueError("Selected port does not match expected USB identity")
    import serial
    stream=serial.Serial(port=None,baudrate=115200,timeout=.1,write_timeout=1)
    stream.dtr=False;stream.rts=False;stream.port=port
    try:
        stream.open()
        return exchange(stream,secrets.randbelow(65536))
    finally:stream.close()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("port");p.add_argument("--vid",required=True,type=lambda x:int(x,0));p.add_argument("--pid",required=True,type=lambda x:int(x,0))
    a=p.parse_args()
    print(json.dumps(probe(a.port,a.vid,a.pid),indent=2))
if __name__=="__main__":main()
