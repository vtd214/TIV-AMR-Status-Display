# TIV AMR Telemetry Protocol

Version: 3.0

## Transport

- USB Serial
- 115200 baud
- ASCII CSV
- Newline terminated
- Transmission rate: 5 Hz
- Connection timeout: 1500 ms

## Packet Format

```text
TAG,BATTERY,SPEED,RPM1,RPM2,RPM3,RPM4,MODE,FAULT,OMEGA
```

## Simulation Packet

```text
AMR,85,0.45,125,124,126,125,1,0,0.00
```

## Live Packet

```text
AMR_LIVE,-1,0.45,32767,32767,32767,32767,-1,-1,0.00
```

## Fields

| Field | Description |
|-------|-------------|
| TAG | AMR or AMR_LIVE |
| BATTERY | Battery percentage |
| SPEED | Linear speed in m/s |
| RPM1 | Motor 1 RPM |
| RPM2 | Motor 2 RPM |
| RPM3 | Motor 3 RPM |
| RPM4 | Motor 4 RPM |
| MODE | 0 Manual, 1 Auto |
| FAULT | 0 No reported fault, 1 Fault |
| OMEGA | Angular velocity in rad/s |

## Unknown Values

- Battery: -1
- Linear speed: -1
- Motor RPM: 32767
- Mode: -1
- Fault: -1

Unknown telemetry must not be interpreted
as a healthy hardware status.

## Motion Detection

Development thresholds:

- Linear speed > 0.02 m/s
- Absolute angular velocity > 0.05 rad/s
- Motor RPM feedback where applicable

## Connection Timeout

If no valid telemetry packet is received
within 1500 ms, the display reports LINK LOST.

Stale telemetry is replaced by N/A.

## Safety

This protocol is intended for monitoring.

It is not a motor command protocol or a
safety-rated communication channel.
