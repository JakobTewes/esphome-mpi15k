# Captured MPI 15KW PI17m058 read-only fixtures

These payloads were captured through a temporary, **read-only** ESPHome firmware
on Inverter 1 on 2026-12-31. They intentionally contain no credentials or
setter commands. The ESPHome logger records payloads without the trailing
CRC-16/XMODEM bytes and CR.

| Query | Captured payload | Use |
|---|---|---|
| `ID` | `^D0251400000000000000000000` | inverter serial number |
| `VFW` | `^D017VERFW:00001.01` | primary firmware version |
| `VFW2` | `^D018VERFW2:00001.01` | secondary firmware version |
| `MD` | `^D037003,015000,99,3,3,2300,2300,04,120` | model identity; machine type is `003` |
| `DM` | `^D006058` | model code |
| `PIRI` | `^D0552300,500,0434,2300,0434,0187,0480,2,10,0,0,0,0,02,00` | rated information; captured but not exposed yet |
| `DI` | `^D1232875,1840,5150,4750,8500,3500,9000,3000,2530,02,0600,0560,0540,060,0000,0000,0000,0000,0420,0480,0480,0540,0000,060,0530` | default configuration; captured but not exposed yet |
| `FLAG` | `^D0441,1,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0` | configuration flags; captured but not exposed yet |
| `GPMP` | `^D00815000` | maximum feed-in power, W |
| `EH` | `^D00801573` | previous completed local hour's generated energy, Wh |

`EMINFO` was intentionally enabled in the diagnostic profile but was skipped
by an ordering defect in that disposable diagnostic poller; no response fixture
exists and no entity is exposed for it. `INGS` was not queried by design.
`BMS` remains excluded because its observed/upstream response mapping is known
to be inconsistent.
