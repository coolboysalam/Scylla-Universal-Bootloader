"""ESP32 bench backup/restore using esptool 4.8.1 and a direct UART.
The Scylla USB bridge is not yet enabled. No automatic reset or erase.
"""
import argparse
import hashlib
import json
import pathlib
import subprocess
import sys
import tempfile

SIZE=0x400000

def command(port, operation, path):
    if not port or operation not in ("backup","restore"):
        raise ValueError("Invalid port or operation")
    base=[sys.executable,"-m","esptool","--chip","esp32","--port",port,
          "--baud","115200","--before","no_reset","--after","no_reset"]
    if operation=="backup":
        return base+["read_flash","0x0","0x400000",str(path)]
    return base+["write_flash","0x0",str(path)]

def digest(path):
    data=path.read_bytes()
    if len(data)!=SIZE:
        raise ValueError("Expected exactly 4 MiB")
    return hashlib.sha256(data).hexdigest()

def backup(port, destination, runner=subprocess.run):
    destination=pathlib.Path(destination)
    destination.mkdir(exist_ok=False)
    image=destination/"esp32-backup.bin"
    runner(command(port,"backup",image),check=True,timeout=900)
    sha=digest(image)
    (destination/"backup.json").write_text(json.dumps({"chip":"esp32","size":SIZE,"sha256":sha},indent=2),encoding="utf-8")
    return sha

def restore(port, directory, runner=subprocess.run):
    root=pathlib.Path(directory)
    source=root/"esp32-backup.bin"
    meta=json.loads((root/"backup.json").read_text(encoding="utf-8"))
    if meta.get("chip")!="esp32" or meta.get("size")!=SIZE:
        raise ValueError("Incompatible backup metadata")
    with tempfile.TemporaryDirectory() as temp:
        image=pathlib.Path(temp)/"restore.bin"
        with source.open("rb") as f:
            data=f.read(SIZE+1)
        if len(data)!=SIZE or hashlib.sha256(data).hexdigest()!=meta.get("sha256"):
            raise ValueError("Backup integrity check failed")
        image.write_bytes(data)
        runner(command(port,"restore",image),check=True,timeout=900)
        readback=pathlib.Path(temp)/"readback.bin"
        runner(command(port,"backup",readback),check=True,timeout=900)
        if digest(readback)!=meta["sha256"]:
            raise ValueError("Restore readback mismatch")
    return meta["sha256"]

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("operation",choices=["backup","restore"])
    parser.add_argument("port")
    parser.add_argument("directory",type=pathlib.Path)
    parser.add_argument("--bench-confirmed",action="store_true",help="Actuator power disconnected; direct UART and ESP ROM download mode confirmed")
    parser.add_argument("--restore-same-module",action="store_true",help="Confirm backup belongs to this physical ESP32 and flash encryption is not enabled")
    args=parser.parse_args()
    if not args.bench_confirmed or (args.operation=="restore" and not args.restore_same_module):
        parser.error("Explicit bench and same-module confirmation required")
    try:
        fn=backup if args.operation=="backup" else restore
        print("SHA256:",fn(args.port,args.directory))
    except (OSError,ValueError,subprocess.SubprocessError) as exc:
        parser.exit(1,f"ESP operation failed: {exc}\n")

if __name__=="__main__":
    main()
