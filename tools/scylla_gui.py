"""Experimental offline SD package creator and GitHub release browser."""
import json
import pathlib
import tempfile
import threading
import queue
import tkinter as tk
from tkinter import ttk, filedialog, messagebox
from scylla_package import package, MAX_IMAGE
from scylla_serial import ports
from scylla_probe import probe
from scylla_transfer import run as validate_transfer
from tkinter import simpledialog
from scylla_release import REPO, fetch, inspect_release, checked_download

class Updater:
    def __init__(self, root):
        self.root=root
        self.results=queue.Queue()
        self.candidate=None
        self.checked_version=None
        self.busy=False
        root.title("Scylla Universal Updater - Experimental")
        root.geometry("760x580")
        frame=ttk.Frame(root,padding=20)
        frame.pack(fill="both",expand=True)
        ttk.Label(frame,text="Scylla Universal Updater",font=("Segoe UI",20,"bold")).pack(anchor="w")
        ttk.Label(frame,text="Voron Cascade | BTT Scylla V1.0 | STM32H723").pack(anchor="w")
        ttk.Label(frame,text="SD package and read-only USB diagnostics. No hardware flashing.").pack(anchor="w",pady=8)
        row=ttk.Frame(frame);row.pack(fill="x",pady=8)
        ttk.Label(row,text="Installed release version (manual):").pack(side="left")
        self.current=tk.StringVar()
        self.entry=ttk.Entry(row,textvariable=self.current,width=18);self.entry.pack(side="left",padx=8)
        self.current.trace_add("write",self.invalidate)
        self.check=ttk.Button(row,text="Check GitHub",command=self.check_release);self.check.pack(side="left")
        self.download=ttk.Button(frame,text="Download verified SD package",command=self.download_release,state="disabled");self.download.pack(fill="x",pady=4)
        self.local=ttk.Button(frame,text="Create SD package from local BIN",command=self.local_package);self.local.pack(fill="x",pady=4)
        self.scan=ttk.Button(frame,text="List COM ports (no connection)",command=self.scan_ports);self.scan.pack(fill="x",pady=4)
        self.probe_button=ttk.Button(frame,text="Probe Scylla USB INFO (read-only)",command=self.probe_port);self.probe_button.pack(fill="x",pady=4)
        self.transfer_button=ttk.Button(frame,text="Validate USB firmware transfer (no install)",command=self.transfer_file);self.transfer_button.pack(fill="x",pady=4)
        self.progress=ttk.Progressbar(frame,mode="indeterminate");self.progress.pack(fill="x",pady=8)
        self.status=tk.StringVar(value="Ready")
        ttk.Label(frame,textvariable=self.status).pack(anchor="w")
        self.log=tk.Text(frame,wrap="word",height=14,state="disabled");self.log.pack(fill="both",expand=True,pady=8)
        ttk.Label(frame,text="USB flashing / ESP32 bridge / self-update: not yet enabled").pack(anchor="w")
        root.after(100,self.poll)

    def invalidate(self,*args):
        self.candidate=None
        self.download.configure(state="disabled")

    def append(self,text):
        self.log.configure(state="normal");self.log.insert("end",str(text)+"\n");self.log.see("end");self.log.configure(state="disabled")

    def start(self,label,work):
        if self.busy:return
        self.busy=True
        for widget in (self.entry,self.check,self.download,self.local,self.scan,self.probe_button,self.transfer_button):widget.configure(state="disabled")
        self.progress.start(12);self.status.set(label)
        def run():
            try:self.results.put((True,work()))
            except Exception as exc:self.results.put((False,str(exc)))
        threading.Thread(target=run,daemon=True).start()

    def poll(self):
        try:ok,result=self.results.get_nowait()
        except queue.Empty:pass
        else:
            self.busy=False;self.progress.stop()
            for widget in (self.entry,self.check,self.local,self.scan):widget.configure(state="normal")
            if ok:
                kind,value=result
                if kind=="release":
                    self.candidate,self.checked_version,notes=value
                    self.append(notes)
                else:self.append(json.dumps(value,indent=2))
                self.status.set("Completed")
            else:self.append("ERROR: "+result);self.status.set("Failed")
            if self.candidate and self.checked_version==self.current.get().strip():self.download.configure(state="normal")
        self.root.after(100,self.poll)

    def scan_ports(self):
        self.start("Enumerating COM ports...",lambda:("ports",ports()))

    def transfer_file(self):
        source=filedialog.askopenfilename(filetypes=[("Firmware binary","*.bin")])
        if not source:return
        if not messagebox.askyesno("Recovery validation","Confirm motor/VFD power is physically disconnected, a dedicated recovery SD card is installed, and this BIN is for the exact board profile. No Flash installation will occur."):return
        port=simpledialog.askstring("Scylla","Exact COM port:",parent=self.root)
        if not port:return
        ids=simpledialog.askstring("USB identity","Authorized VID:PID in hex:",parent=self.root)
        if not ids:return
        try:vid,pid=(int(x,16) for x in ids.split(":"))
        except ValueError:
            messagebox.showerror("USB identity","Enter VID:PID.");return
        self.start("Validating USB transfer...",lambda:("transfer",validate_transfer(port.strip(),vid,pid,source)))

    def probe_port(self):
        port=simpledialog.askstring("Scylla INFO","Exact COM port (isolated bench only):",parent=self.root)
        if not port:return
        ids=simpledialog.askstring("USB identity","Authorized VID:PID in hex (e.g. format 1234:5678):",parent=self.root)
        if not ids:return
        try:
            vid,pid=(int(x,16) for x in ids.split(":"))
        except ValueError:
            messagebox.showerror("USB identity","Enter VID:PID as two hexadecimal numbers.");return
        self.start("Reading INFO...",lambda:("info",probe(port.strip(),vid,pid)))

    def check_release(self):
        current=self.current.get().strip()
        self.invalidate()
        def work():
            release=json.loads(fetch("https://api.github.com/repos/"+REPO+"/releases/latest",1048576))
            candidate=inspect_release(release,current)
            notes="No newer stable release" if candidate is None else "Compatible release: "+candidate[0]+"\n"+str(release.get("body") or "")[:8000]
            return "release",(candidate,current,notes)
        self.start("Checking GitHub...",work)

    def destination(self):
        parent=filedialog.askdirectory(title="Select parent directory for new SD_Update folder")
        return pathlib.Path(parent)/"SD_Update" if parent else None

    def download_release(self):
        if not self.candidate or self.checked_version!=self.current.get().strip():return
        dest=self.destination()
        if dest is None:return
        tag,binary,_=self.candidate
        def work():
            data=checked_download(binary,MAX_IMAGE)
            with tempfile.TemporaryDirectory() as tmp:
                source=pathlib.Path(tmp)/"firmware.bin";source.write_bytes(data)
                return "package",package(source,dest)
        self.start("Downloading "+tag+"...",work)

    def local_package(self):
        source=filedialog.askopenfilename(filetypes=[("Firmware binary","*.bin")])
        if not source:return
        if not messagebox.askyesno("Local firmware","Confirm this BIN was built for the exact Scylla / Voron Cascade profile. Vector checks alone cannot establish compatibility."):return
        dest=self.destination()
        if dest is not None:self.start("Preparing package...",lambda:("package",package(source,dest)))

if __name__=="__main__":
    root=tk.Tk();Updater(root);root.mainloop()
