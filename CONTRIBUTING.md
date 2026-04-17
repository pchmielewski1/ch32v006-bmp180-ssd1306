# Contributing

Thanks for contributing.

## General Rules

- Keep the project small, clear, and hardware-focused.
- Prefer simple C and small assembly helpers over unnecessary abstraction.
- Do not add heavy external libraries unless there is a strong reason.
- Keep SSD1306 support aligned with the current 128x32 target unless the repository explicitly decides to expand scope.
- Keep BMP180 calculations faithful to the Bosch datasheet.

## Code Style

- Follow the existing naming and file structure.
- Prefer minimal, targeted changes.
- Do not reformat unrelated code.
- Avoid adding features that are not verified or at least testable on hardware.

## Pull Requests

- Describe what changed and why.
- Mention hardware impact if pins, timing, clocking, or bus behavior changed.
- Mention flash/RAM impact if the change is non-trivial.
- If possible, include UART output or a short verification note.

## Scope Preference

This repository values:
- correctness,
- simplicity,
- traceability to datasheets,
- real hardware validation.