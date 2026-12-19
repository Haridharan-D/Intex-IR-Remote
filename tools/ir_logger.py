"""Interactive serial logger: saves raw capture output, sends N/R/G commands."""
import argparse
from pathlib import Path
import threading
import serial

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--port",default="COM25")
    p.add_argument("--baud",type=int,default=115200)
    p.add_argument("--output",type=Path,default=Path("capture_session.txt"))
    a=p.parse_args()
    try:
        ser=serial.Serial(a.port,a.baud,timeout=0.25)
    except serial.SerialException as exc:
        raise SystemExit(f"{exc}\nClose Arduino Serial Monitor and check the COM port.")
    stop=threading.Event()
    def receive():
        while not stop.is_set():
            try:
                data=ser.readline()
            except serial.SerialException as exc:
                print(f"Serial read error: {exc}")
                stop.set()
                return
            if data:
                text=data.decode("utf-8",errors="replace")
                print(text,end="",flush=True)
                fp.write(text)
                fp.flush()
    try:
        with a.output.open("a",encoding="utf-8") as fp:
            thread=threading.Thread(target=receive,daemon=True)
            thread.start()
            try:
                print(f"Logging to {a.output.resolve()} | N next | R recapture | G <name> jump | Q quit")
                while not stop.is_set():
                    cmd=input().strip()
                    if cmd.upper()=="Q": break
                    if cmd: ser.write((cmd+"\n").encode())
            except (KeyboardInterrupt,EOFError):
                pass
            finally:
                stop.set()
                thread.join()
    finally:
        ser.close()

if __name__=="__main__":
    main()
