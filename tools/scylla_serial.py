"""Enumerate serial ports and encode experimental protocol frames. No device writes."""
import struct
import zlib

def encode(command, sequence, payload=b""):
    if not 0 <= command <= 255 or not 0 <= sequence <= 65535 or len(payload)>516:
        raise ValueError("Invalid frame")
    body=struct.pack("<2sBBHH",b"SC",1,command,sequence,len(payload))+payload
    return body+struct.pack("<I",zlib.crc32(body))

def decode(frame):
    if len(frame)<12:
        raise ValueError("Short frame")
    magic,ver,cmd,seq,size=struct.unpack_from("<2sBBHH",frame)
    if magic!=b"SC" or ver!=1 or size>516 or len(frame)!=size+12 or zlib.crc32(frame[:-4])!=struct.unpack_from("<I",frame,len(frame)-4)[0]:
        raise ValueError("Invalid frame or CRC")
    return cmd,seq,frame[8:-4]

def ports():
    from serial.tools import list_ports
    return [{"port":p.device,"description":p.description,"vid":p.vid,"pid":p.pid} for p in list_ports.comports()]
