# Contributing

Thanks for helping improve the MPI 15KW ESPHome external component. All kinds
of contributions are welcome: documentation corrections, compatibility reports,
sanitized fixtures, tests, translations, reviews, and code. You do not need to
be an ESPHome, C++, or power-electronics expert to take part.

Please be kind and constructive; participation is governed by the
[Code of Conduct](CODE_OF_CONDUCT.md).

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

## Ways to help

- Report confirmed compatibility, including model and firmware versions without
  serial numbers.
- Improve installation, troubleshooting, and accessibility of documentation.
- Share a **sanitized** fixture for an unimplemented read-only response.
- Review pull requests or test a release on hardware you understand.
- Propose code changes in a small, focused pull request.

If you are unsure whether an idea is safe or in scope, open an issue first. We
welcome questions and do not expect contributors to know everything in advance.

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

## Pull requests

Please create a branch from `main`, make one focused change, and open a pull
request. The CI check must pass before merge. Explain the user-facing effect,
include tests or explain why none are needed, and use clear, respectful language.

For a protocol or hardware change, identify the tested model/firmware and keep
any fixtures sanitized. For a writable control, an ACK is never sufficient:
provide an authoritative inverter readback strategy and a safe, reversible test
procedure. Maintainers may ask for a smaller change, more evidence, or a
separate issue; that is about safety and maintainability, not the value of your
contribution.

## Compatibility reports

Please state the inverter model, firmware versions, ESPHome version, and the
entity or command involved. Do not post credentials or complete production
configuration files. A sanitized raw PI17 response frame can be useful when
requested; remove serial numbers and any site-specific details first.
