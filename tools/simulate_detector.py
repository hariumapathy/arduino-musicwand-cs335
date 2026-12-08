"""Prototype of the candidate detector, run on recordings as if in real time (12/8).
Usage:  python tools/simulate_detector.py data
Prints, per recording, which gestures the detector would have fired.
flick direction = sign of biggest gy in the 0.2 s confirm window; gy must be bigger than biggest |gz| (else not a flick).
shake = alternating gz peaks; one event per burst (burst ends after 0.5 s of quiet).

Rules (from the 12/8 review):
  flick: gy crosses +-FLICK_T; wait CONFIRM s; if no shake pattern then fire flick (sign of gy at crossing)
  shake: >= SHAKE_N alternating-sign gz peaks beyond +-SHAKE_T within SHAKE_WIN s
  cooldown: COOL s after any detection
"""
import csv, glob, os, sys, collections

P = dict(FLICK_T=500, CONFIRM=0.20, COOL=0.50, SHAKE_T=250, SHAKE_N=4, SHAKE_WIN=0.6, SHAKE_COOL=0.8, SHAKE_END=0.5, DOM=1.0)


def load(f):
    r = list(csv.DictReader(open(f)))
    t0 = float(r[0]["t_ms"])
    t = [(float(x["t_ms"]) - t0) / 1000 for x in r]
    d = {c: [float(x[c]) for x in r] for c in ["ax", "ay", "az", "gx", "gy", "gz"]}
    return r[0]["person"], r[0]["label"], r[0]["count"], t, d


def run(t, d, p=P):
    events = []
    cool_until = -1
    shaking = False
    last_shake_t = -1
    pending = None            # (t_cross, sign)
    peaks = []                # (t, sign) of finished gz peaks
    run_sign = 0
    run_peak_t = 0
    run_peak_v = 0
    for i in range(len(t)):
        ti, gy, gz = t[i], d["gy"][i], d["gz"][i]
        # ---- track gz peaks (a peak is registered when its run ends) ----
        s = 0
        if gz > p["SHAKE_T"]:
            s = 1
        elif gz < -p["SHAKE_T"]:
            s = -1
        if s != run_sign:
            if run_sign != 0:
                peaks.append((run_peak_t, run_sign))
            run_sign = s
            run_peak_v = 0
        if s != 0 and abs(gz) >= abs(run_peak_v):
            run_peak_v = gz
            run_peak_t = ti
        recent = [pk for pk in peaks if ti - pk[0] <= p["SHAKE_WIN"]]
        alt = 0
        last = 0
        for pk in recent:
            if pk[1] != last:
                alt += 1
            last = pk[1]
        shake_now = alt >= p["SHAKE_N"]

        if shake_now:
            if not shaking:
                events.append((ti, "shake"))
            shaking = True
            last_shake_t = ti
            pending = None
        if shaking and ti - last_shake_t > p["SHAKE_END"]:
            shaking = False
            cool_until = ti + 0.3
        if shaking or ti < cool_until:
            continue
        if pending is None:
            if abs(gy) > p["FLICK_T"]:
                pending = [ti, gy, abs(gz)]   # [first crossing time, signed biggest gy, biggest |gz|]
        else:
            if abs(gy) > abs(pending[1]):
                pending[1] = gy
            pending[2] = max(pending[2], abs(gz))
            if ti - pending[0] >= p["CONFIRM"]:
                if abs(pending[1]) > p["DOM"] * pending[2]:      # gy must dominate gz, else it is not a flick
                    events.append((ti, "flick_up" if pending[1] > 0 else "flick_down"))
                cool_until = ti + p["COOL"]
                pending = None
    return events


if __name__ == "__main__":
    folder = sys.argv[1]
    summary = collections.defaultdict(lambda: collections.Counter())
    for f in sorted(glob.glob(os.path.join(folder, "*.csv"))):
        person, label, count, t, d = load(f)
        ev = run(t, d)
        c = collections.Counter(e[1] for e in ev)
        base = label.split("_")[0] if label.startswith("other") else label
        key = (person, "other" if label.startswith("other") else label)
        summary[key]["files"] += 1
        summary[key]["declared"] += int(count) if count.isdigit() else 0
        for k, v in c.items():
            summary[key][k] += v
        print("%-44s declared %-3s -> %s" % (os.path.basename(f)[:-4], count or "-", dict(c)))
    print()
    for k in sorted(summary):
        print(k, dict(summary[k]))
