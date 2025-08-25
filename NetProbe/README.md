# NetProbe — Wireless Network Analyzer

NetProbe is a hybrid **C + Python** toolkit for inspecting Wi‑Fi and TCP/IP traffic on Linux.
It pairs a low‑level **raw socket** packet capture (C) with **Python automation** for Wi‑Fi
signal metrics (RSSI/SNR) and basic packet‑loss checks.

> ⚠️ Requires Linux and (for raw capture) `sudo` privileges.

## Features
- C raw‑socket capture (Ethernet → IPv4 → TCP/UDP parsing)
- Lightweight per‑packet log with timestamping and protocol summary
- Packets/sec counter and rolling throughput log
- Python Wi‑Fi metrics via `iwconfig` parsing (RSSI, Link Quality, Noise) — no extra deps
- Optional packet‑loss/latency sampling with `ping`
- Simple CSV outputs for quick plotting or ingestion into other tools

## Build (C)
```bash
cd src
make
```

## Run (capture) — requires interface name
```bash
# Example: use wlan0 or eth0, run as root
sudo ./netprobe_capture wlan0
# Stop with Ctrl+C
```

## Run (Wi‑Fi metrics)
```bash
cd ../python
python3 analyzer.py --iface wlan0 --ping-host 8.8.8.8 --duration 30
# creates wifi_metrics.csv
```

## Project Layout
```
NetProbe/
├─ src/                 # C sources (capture + protocol parser)
├─ python/              # Python automation (Wi‑Fi metrics + simple dashboard)
├─ docs/                # Diagrams and usage notes
├─ README.md
├─ LICENSE (MIT)
└─ .gitignore
```

## Notes
- Tested on recent Ubuntu/Debian‑based kernels. Raw sockets may require adjusting
  firewall rules or capabilities if not running with sudo.
- For 802.11 monitor‑mode and radiotap parsing, consider libpcap or nl80211 +
  pyshark/scapy; this starter keeps deps minimal and portable.

## License
MIT — see LICENSE.
