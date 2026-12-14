# Agent instructions: UltraLift Auto

For AI agents (Claude Code, Codex, Cursor). The same rules apply to people.

This repository is the development home for the boat lift controller: firmware, design docs and decisions. Start from [README.md](README.md). It is public, so it never holds credentials, internal addresses or personal details.

## Where things live

- **Firmware** (`boat-lift.yaml`, the `.h` files, `web/`) is built from this repository, not from the Home Assistant ESPHome add-on.
- **Decisions** go in [docs/adr.md](docs/adr.md) as the next ADR number. Design detail is in `docs/boat_lift_design.md`.
- **Home Assistant's side** (keypad automations, voice exposure, dashboards) is configured on the Home Assistant instance and documented in the owner's private Home Assistant config repository. Changes there follow that repository's rules.

## Rules

- The lift moves a boat over water. Build and test freely, but upload firmware only when the owner says so, normally with someone at the dock. Follow the install checklist for the ADRs being installed.
- Use the project venv's ESPHome, as the README says, and check that `esphome compile boat-lift.yaml` passes before pushing a firmware change.
- Secrets stay out of the repository: YAML uses `!secret`, `secrets.yaml` is gitignored.
- Commit only your own changes and push to `main`.
