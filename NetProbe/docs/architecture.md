# NetProbe Architecture

```
+-----------------+         +-------------------------+
| Raw Socket (C)  | ----->  | Packet Parser (C)       |
|  AF_PACKET      |         |  Eth/IPv4/TCP/UDP       |
+-----------------+         +-------------------------+
         |                               |
         v                               v
   packets.log (CSV)               stdout: PPS stats
         |
         v
+------------------+         +-------------------------+
| Python Analyzer  | <-----  | Wi‑Fi Metrics (iwconfig)|
|  RSSI/SNR/Loss   |         |  + optional ping stats  |
+------------------+         +-------------------------+
         |
         v
   wifi_metrics.csv  --> optional matplotlib dashboard
```
