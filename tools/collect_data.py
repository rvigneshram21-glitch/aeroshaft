"""Record labelled AI feature vectors from the AeroShaft over USB serial.

The firmware computes the same 16 features the on-device model uses, once per
second. This script tells it which condition you are creating (label), streams
the 'FEAT,...' lines and writes a CSV for tools/train_model.py.

Labels: 0 NORMAL  1 IMBALANCE / MISALIGNMENT  2 BEARING WEAR / GRINDING
        3 FRICTION / BRAKE DRAG  4 ELECTRICAL OVERLOAD  5 OVERHEATING / COOLING
        6 LOOSE PART / RATTLE  7 EXTERNAL NOISE

Example (record 10 minutes of healthy running, then 3 minutes of brake drag):
  python tools/collect_data.py --port COM8 --label 0 --seconds 600 --out data/normal_run1.csv
  python tools/collect_data.py --port COM8 --label 3 --seconds 180 --out data/drag_pad_run1.csv

Close the PlatformIO serial monitor first (only one program can open the port).
Uses pyserial (bundled with PlatformIO:  ~/.platformio/penv/Scripts/python).
"""
import argparse, csv, pathlib, sys, time
import serial

FEATURES = [
    "vib_z", "vib_phys_z", "vib_crest",
    "snd_z_level", "snd_z_hf", "snd_z_lf", "snd_flat_delta", "snd_tonal_delta", "snd_impulse",
    "cur_z", "cur_load", "cur_ripple",
    "therm_rise", "therm_resid", "temp_slope", "running",
]
# Raw measurements appended by firmware >= 3.1 (documentation / offline analysis; -999 = sensor absent)
RAW = ["ctx", "motor_on", "motor_speed", "vib_rms_g", "vib_peak_g", "vib_crest_raw", "sound_db", "sound_hf_db", "sound_lf_db",
       "sound_peak_hz", "sound_flatness", "motor_temp_c", "air_temp_c", "current_a", "pressure_hpa", "ai_class", "ai_conf"]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", required=True)
    ap.add_argument("--label", type=int, required=True, help="class 0-7 you are physically creating")
    ap.add_argument("--seconds", type=int, default=300)
    ap.add_argument("--out", required=True)
    ap.add_argument("--skip", type=int, default=10, help="seconds dropped at the start (transition)")
    ap.add_argument("--motor", type=int, default=None, help="run the test motor at this speed %% during the recording (0 = off)")
    a = ap.parse_args()

    s = serial.Serial()
    s.port, s.baudrate, s.timeout = a.port, 115200, 0.2
    s.dtr = s.rts = False              # do not reset the board
    s.open()
    s.write(f"label {a.label}\nfeat on\n".encode())
    if a.motor is not None:
        s.write((f"motor {a.motor}\nmotor on\n" if a.motor > 0 else "motor off\n").encode())
        a.skip = max(a.skip, 15)                        # let the rig settle and the analytics context switch

    out = pathlib.Path(a.out); out.parent.mkdir(parents=True, exist_ok=True)
    new = not out.exists()
    n = 0; t0 = time.time()
    with open(out, "a", newline="") as fh:
        w = csv.writer(fh)
        if new:
            w.writerow(["t_s", "label"] + FEATURES + RAW)
        try:
            while time.time() - t0 < a.seconds:
                line = s.readline().decode("utf-8", "replace").strip()
                if not line.startswith("FEAT,"):
                    continue
                parts = line.split(",")[1:]
                if len(parts) < 2 + len(FEATURES) or time.time() - t0 < a.skip:
                    continue
                parts = parts[:2 + len(FEATURES) + len(RAW)]
                parts += [""] * (2 + len(FEATURES) + len(RAW) - len(parts))   # older firmware: no raw columns
                w.writerow(parts); n += 1
                if n % 30 == 0:
                    print(f"  {n} rows ({int(time.time()-t0)} / {a.seconds} s)")
        except KeyboardInterrupt:
            print("stopped")
        finally:
            s.write(b"feat off\nlabel -1\n" + (b"motor off\n" if a.motor else b"")); s.close()
    print(f"{n} rows with label {a.label} appended to {out}")


if __name__ == "__main__":
    main()
