# Contributing

Thanks for helping improve the MPI 15KW ESPHome external component.

## Scope and safety

This component communicates with high-power inverter equipment. Treat every
setter as potentially consequential:

- Prefer read-only additions and tests.
- Do not add automatic inverter-control behavior.
- Do not expose a setter merely because it exists in an upstream PI17 reference.
- A proposed writable control needs an explicit safety decision, hardware
  verification, authoritative readback, documentation, and a reversible test
  procedure.
- Never commit credentials, network addresses, Home Assistant storage, device
  logs, or personally identifying inverter serial numbers.

## Development

1. Add or update sanitized protocol fixtures and host tests for every parser or
   frame-generation change.
2. Keep raw response text sensors opt-in diagnostics; they must not appear in a
   normal production profile.
3. Run the checks against a current published ESPHome Stable release:

   ```sh
   ESPHOME_BIN=/path/to/venv/bin/esphome ./scripts/validate-stable.sh
   python -m pytest -q
   python -m ruff check .
   python -m ruff format --check .
   ```

4. Run the C++ host tests with the matching ESPHome source checkout:

   ```sh
   python script/cpp_unit_test.py mpi15k
   ```

The GitHub Actions workflow is the authoritative portable reference for the
exact CI setup.

## Compatibility reports

Please state the inverter model, firmware versions, ESPHome version, and the
entity or command involved. Do not post credentials or complete production
configuration files. A sanitized raw PI17 response frame can be useful when
requested; remove serial numbers and any site-specific details first.
