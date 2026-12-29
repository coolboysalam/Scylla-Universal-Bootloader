"""Inspect two independently read STM32H723 1 MiB flash dumps without modifying them."""
import argparse
import hashlib
import json
import pathlib
import struct
SIZE=0x100000
BASE=0x08000000
def read_dump(path):
    with pathlib.Path(path).open("rb") as f:
        data=f.read(SIZE+1)
    if len(data)!=SIZE:
        raise ValueError("Expected exactly 1048576 bytes")
    return data
def sha(data):
    return hashlib.sha256(data).hexdigest()
def vectors(data,offset):
    sp,pc=struct.unpack_from("<II",data,offset)
    stack=sp%8==0 and (0x20000000<sp<=0x20020000 or 0x24000000<sp<=0x24050000)
    target=bool(pc&1) and BASE+offset+8<=(pc&~1)<BASE+SIZE
    return {"address":hex(BASE+offset),"msp":hex(sp),"reset":hex(pc),"plausible":bool(stack and target)}
def inspect(first,second):
    a=read_dump(first);b=read_dump(second)
    if a!=b:raise ValueError("Independent dumps differ")
    return {"size":SIZE,"sha256":sha(a),"identical":True,
            "vectors":[vectors(a,0),vectors(a,0x20000)],
            "sectors":[{"start":hex(BASE+i),"sha256":sha(a[i:i+0x20000]),"all_ff":a[i:i+0x20000]==b"\xff"*0x20000} for i in range(0,SIZE,0x20000)],
            "warning":"Vector plausibility does not establish bootability or NVS location. No option bytes or external flash included."}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("first");p.add_argument("second")
    args=p.parse_args()
    try:print(json.dumps(inspect(args.first,args.second),indent=2))
    except (OSError,ValueError) as e:p.exit(1,f"Backup validation failed: {e}\n")
if __name__=="__main__":main()
