#!/usr/bin/env python3
import argparse, csv, time
import matplotlib.pyplot as plt

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--csv", default="wifi_metrics.csv")
    args = ap.parse_args()

    xs, qs, sigs, losses = [], [], [], []

    plt.figure()
    plt.title("Wi‑Fi Quality / Signal / Loss Over Time")
    plt.xlabel("sample")
    plt.ylabel("value")

    # simple streaming plot; restart to refresh the full CSV
    with open(args.csv) as f:
        r = csv.DictReader(f)
        for i, row in enumerate(r, 1):
            xs.append(i)
            qs.append(float(row.get("quality_pct") or 0))
            sigs.append(float(row.get("signal") or 0))
            losses.append(float(row.get("loss_pct") or 0))

    plt.plot(xs, qs, label="Quality %")
    plt.plot(xs, sigs, label="Signal dBm")
    plt.plot(xs, losses, label="Loss %")
    plt.legend()
    plt.tight_layout()
    plt.show()

if __name__ == "__main__":
    main()
