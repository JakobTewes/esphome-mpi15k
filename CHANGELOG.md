# Changelog

## v1.1.0 — 2027-01-02

### Added

- Optional read-only PIRI rated information and selected DI default values.
  These entities were tested on an MPI 15KW PI17m058 inverter. DI reports
  defaults, not current configuration.
- Optional raw FLAG diagnostic with no interpretation of its 21 positions;
  fixture-tested only, not yet verified as an entity on hardware.
- Parser, schema/build and fixture tests for the new optional queries.

### Known limits

- EMINFO remains unavailable until a real-device fixture is captured; INGS and
  BMS remain excluded. No new writable controls or automatic behavior are added.

## v1.0.1 — 2026-12-31

Documentation and community update; component code is unchanged.

### Changed

- Installation snippets now use the public GitHub repository URL.
- Documented the validated custom RJ45 installation pattern that can carry UART
  and inverter-supplied power to a suitably regulated ESP32 interface.
- Added contributor guidance, a Code of Conduct, structured issue forms, and a
  pull-request checklist.

### Safety

- The RJ45 pattern is not a universal pinout or supply specification. Users must
  verify their inverter revision, port supply, grounding, regulator, and signal
  levels before connecting hardware.

## v1.0.0 — 2026-12-31

First public release of the ESPHome external component for MPP Solar MPI 15KW
inverters using the PI17m058 UART protocol.

### Added

- Live telemetry, operating mode, warning states, battery settings, HECS state,
  inverter time, and energy counters.
- Fixture-backed inverter identity entities: serial number, firmware versions,
  model, and model code.
- Previous completed-hour generated energy (`EH`) and maximum feed-in power
  (`GPMP`).
- Manual DAT time synchronization.
- Explicit manual controls for charge current, AC charge current, discharge
  current, solar energy distribution priority, and AC/grid battery charging.
- Authoritative BATS/HECS reconciliation after setters, with command-specific
  delays: one second for HECS controls and 60 seconds for BATS-backed current
  limits.
- ESPHome Stable validation, ESP32/ESP-IDF build checks, Python linting, schema
  tests, and C++ protocol/parser tests in CI.

### Safety

- No automatic control behavior is provided.
- Setter ACK does not optimistically change an entity; inverter readback is
  authoritative.
- Raw response entities remain opt-in diagnostics.
- Only structurally valid frames captured from real MPI 15KW hardware were used
  for the public identity/hourly-energy/feed-in additions.

### Known limits

- `PIRI`, `DI`, and `FLAG` are captured but not exposed pending a dedicated
  configuration-entity review.
- `EMINFO` has no captured fixture and is not exposed.
- `INGS` and `BMS` are intentionally excluded.
