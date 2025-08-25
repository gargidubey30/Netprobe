#!/usr/bin/env python3
import argparse, csv, subprocess, sys, time, re, shutil, statistics

IWCONFIG_RE = {
    "essid": re.compile(r'ESSID:"([^"]*)"'),
    "mode": re.compile(r"Mode:([A-Za-z]+)"),
    "freq": re.compile(r"Frequency:([\d\.]+) GHz"),
    "ap": re.compile(r"Access Point: ([0-9A-Fa-f:]{17})"),
    "quality": re.compile(r"Link Quality=(\d+)/(\d+)"),
    "signal": re.compile(r"Signal level=(-?\d+) dBm"),
    "noise": re.compile(r"Noise level=(-?\d+) dBm"),
}

def run(cmd):
    try:
        return subprocess.check_output(cmd, stderr=subprocess.STDOUT, text=True)
    except subprocess.CalledProcessError as e:
        return e.output

def parse_iwconfig(iface):
    out = run(["/sbin/iwconfig", iface]) if shutil.which("/sbin/iwconfig") else run(["iwconfig", iface])
    metrics = {"iface": iface}
    for key, rx in IWCONFIG_RE.items():
        m = rx.search(out)
        if not m: continue
        if key == "quality":
            num, den = m.groups()
            try:
                q = int(num) / int(den) * 100.0
                metrics["quality_pct"] = round(q, 2)
            except: pass
        elif key in ("signal", "noise"):
            metrics[key] = int(m.group(1))
        else:
            metrics[key] = m.group(1)
    return metrics

def ping_stat(host, count=5, timeout=1):
    if not shutil.which("ping"):
        return {}
    out = run(["ping", "-c", str(count), "-W", str(timeout), host])
    pkt_loss = None
    rtts = []
    for line in out.splitlines():
        if "time=" in line and "icmp_seq" in line:
            # ... time=23.4 ms
            try:
                ms = float(line.split("time=")[1].split()[0])
                rtts.append(ms)
            except: pass
        if "packet loss" in line:
            # 5 packets transmitted, 5 received, 0% packet loss, time 4007ms
            try:
                pct = line.split(",")[2].strip()
                if pct.endswith("%"):
                    pkt_loss = float(pct[:-1])
            except: pass
    stats = {"loss_pct": pkt_loss}
    if rtts:
        stats["rtt_avg_ms"] = round(statistics.mean(rtts), 2)
        stats["rtt_p95_ms"] = round(sorted(rtts)[int(len(rtts)*0.95)-1], 2) if len(rtts) >= 2 else rtts[-1]
    return stats

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--iface", required=True, help="Wireless interface, e.g., wlan0")
    ap.add_argument("--ping-host", default=None, help="Host to ping for packet-loss/latency sampling")
    ap.add_argument("--interval", type=float, default=1.0, help="Sampling interval seconds")
    ap.add_argument("--duration", type=int, default=30, help="Total duration seconds")
    ap.add_argument("--csv", default="wifi_metrics.csv", help="CSV output path")
    args = ap.parse_args()

    fields = ["ts","iface","essid","mode","freq","ap","quality_pct","signal","noise","loss_pct","rtt_avg_ms","rtt_p95_ms"]
    with open(args.csv, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fields)
        w.writeheader()
        t0 = time.time()
        while time.time() - t0 < args.duration:
            row = {"ts": round(time.time(), 3)}
            row.update(parse_iwconfig(args.iface))
            if args.ping_host:
                row.update(ping_stat(args.ping_host, count=3, timeout=1))
            w.writerow(row)
            f.flush()
            print(row)
            time.sleep(max(0.0, args.interval))
    print(f"Wrote {args.csv}")

if __name__ == "__main__":
    main()
