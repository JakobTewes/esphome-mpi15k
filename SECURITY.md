# Security policy

## Supported version

Security and safety fixes are applied to the latest `main` branch and the most
recent release tag.

## Reporting a vulnerability or unsafe behavior

Please do **not** open a public issue for a vulnerability, exposed credential,
or inverter-control behavior that could create an unsafe operating condition.
Contact the repository owner privately through GitHub instead.

Include:

- the affected component version and ESPHome version;
- a minimal sanitized configuration or reproduction path;
- the observed and expected behavior;
- any relevant sanitized protocol frame.

Do not include Wi-Fi credentials, API/OTA keys, Home Assistant storage,
network addresses, complete device logs, or inverter serial numbers.

## Safety note

This software can issue a small set of manual inverter commands. An ACK only
confirms protocol-frame acceptance; authoritative inverter readback remains the
source of truth. Verify changes on suitable hardware and follow the inverter
and battery manufacturer's limits.
