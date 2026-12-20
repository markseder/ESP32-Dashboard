"""Windows bench installer. Run only on an unencrypted NM-EPD-420 v1.0 without LoRa."""
import sys, subprocess, time, hashlib, re
from pathlib import Path
from serial.tools.list_ports import comports
from serial import Serial

root=Path(__file__).resolve().parent
def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    for p in comports():
        print(p.device, p.description)
    port=input("COM port (for example COM5): ").strip().upper()
    if not re.fullmatch(r"COM[0-9]+",port):
        raise SystemExit("Invalid port")
    mode=input("1 = backup + install, 2 = restore, 3 = USB monitor: ").strip()
    def run(*args):
        result=subprocess.run([sys.executable,"-m","esptool","--chip","esp32s3","--port",port,
                              "--baud","460800","--after","no_reset" if args[0] in ("read_flash","write_flash") else "hard_reset",*map(str,args)],stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT,text=True,errors="replace")
        print(result.stdout[-900:])
        if result.returncode:
            raise SystemExit("Stopped. Check port, BOOT/RESET and cable.")
        time.sleep(2)
        return result.stdout
    if mode=="3":
        with Serial(port,115200,timeout=1) as s:
            while True:
                msg=s.readline()
                if msg: print(msg.decode(errors="replace").strip())
    if mode not in ("1","2"): return
    print("NM-EPD-420 v1.0 only. NO LoRa. Close all serial monitors.")
    info=run("flash_id")
    if not re.search(r"Detected flash size:\s*16MB",info,re.I):
        raise SystemExit("16 MB flash not confirmed")
    mac=re.search(r"MAC:\s*([0-9a-f:]{17})",info,re.I)
    if not mac: raise SystemExit("Cannot identify board")
    folder=Path.home()/"NM420-backups"/mac.group(1).replace(":","")
    folder.mkdir(parents=True,exist_ok=True)
    backup=folder/"original.bin"
    sha=folder/"original.sha256"
    print("Backup:",backup)
    if mode=="1":
        image=root/"NM420_Dual_v1.bin"
        if digest(image)!=(root/"SHA256.txt").read_text().split()[0]:
            raise SystemExit("Firmware checksum failed")
        if backup.exists() or sha.exists():
            raise SystemExit("Existing backup protected. Move both backup files before a new install.")
        print("Reading and verifying 16 MB. Please wait several minutes.")
        temp=folder/"incomplete.bin"
        run("read_flash","0","0x1000000",temp)
        if temp.stat().st_size!=16777216: raise SystemExit("Incomplete backup")
        run("verify_flash","0",temp)
        temp.rename(backup)
        sha.write_text(digest(backup))
    else:
        if backup.stat().st_size!=16777216 or digest(backup)!=sha.read_text().strip():
            raise SystemExit("Backup checksum failed")
        image=backup
    if input("Replace current firmware with "+image.name+"? Type YES: ").strip()!="YES": return
    run("write_flash","0",image)
    run("verify_flash","0",image)
    print("Verified. Press RESET.")
if __name__=="__main__":
    main()
