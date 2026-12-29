"""Validate bootloader BIN, Intel HEX and linked interrupt vectors."""
import argparse
import pathlib
import struct
import subprocess
BASE=0x08000000
LIMIT=0x08020000

def parse_hex(text):
    data={}; upper=0; eof=False
    for line in text.splitlines():
        if eof or not line.startswith(":"):
            raise ValueError("Invalid HEX record sequence")
        record=bytes.fromhex(line[1:])
        if len(record)<5 or len(record)!=record[0]+5 or sum(record)&255:
            raise ValueError("Invalid HEX checksum or length")
        n=record[0]; offset=int.from_bytes(record[1:3],"big"); typ=record[3]; p=record[4:-1]
        if typ==0:
            for i,b in enumerate(p):
                a=upper+offset+i
                if not BASE<=a<LIMIT or a in data:
                    raise ValueError("HEX address outside boot sector or duplicate")
                data[a]=b
        elif typ==4 and n==2 and offset==0:
            upper=int.from_bytes(p,"big")<<16
        elif typ==5 and n==4 and offset==0:
            pass
        elif typ==1 and n==0 and offset==0:
            eof=True
        else:
            raise ValueError("Unsupported HEX record")
    if not eof or not data or min(data)!=BASE:
        raise ValueError("Missing EOF or incorrect origin")
    return bytes(data.get(a,0) for a in range(BASE,max(data)+1))

def validate(binary, hextext, symbols, irq=77):
    if not 1024<=len(binary)<=LIMIT-BASE:
        raise ValueError("Invalid bootloader size")
    if parse_hex(hextext)!=binary:
        raise ValueError("BIN and HEX mismatch")
    sp=struct.unpack_from("<I",binary)[0]
    if sp!=0x20020000:
        raise ValueError("Unexpected initial stack pointer")
    for slot,name in ((1,"Reset_Handler"),(15,"SysTick_Handler"),(16+irq,"OTG_HS_IRQHandler")):
        v=struct.unpack_from("<I",binary,4*slot)[0]
        if not v&1 or not BASE+1024<=(v&~1)<BASE+len(binary) or (v&~1)!=(symbols[name]&~1):
            raise ValueError("Invalid vector: "+name)
    if len({symbols[n]&~1 for n in ("Reset_Handler","SysTick_Handler","OTG_HS_IRQHandler")})!=3:
        raise ValueError("Interrupt vector alias")
    for forbidden in ("scylla_flash_erase_app_sector","scylla_flash_program_word","scylla_try_launch","scylla_update_image"):
        if forbidden in symbols:
            raise ValueError("Forbidden bench symbol: "+forbidden)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("prefix",type=pathlib.Path)
    args=p.parse_args()
    base=str(args.prefix)
    output=subprocess.check_output(["arm-none-eabi-nm","--defined-only",base+".elf"],text=True)
    symbols={}
    for line in output.splitlines():
        parts=line.split()
        if len(parts)==3:symbols[parts[2]]=int(parts[0],16)
    validate(pathlib.Path(base+".bin").read_bytes(),pathlib.Path(base+".hex").read_text(),symbols)
    print("PASS: BIN/HEX, boot range, stack, linked IRQ vectors, forbidden symbols")

if __name__=="__main__":
    main()
