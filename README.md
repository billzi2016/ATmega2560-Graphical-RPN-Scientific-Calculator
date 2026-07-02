# Arduino Mega 2560 Graphical RPN Scientific Calculator

A graphical `RPN` scientific calculator design built on `Arduino Mega 2560` with `ATmega2560` as the core MCU.

This project uses a dual-display architecture:

- `LCD2004` handles expressions, input, results, status, menus, and history summary display
- `ST7920 12864` handles function plotting, curve rendering, stack visualization, and graphics-assisted UI display

The input subsystem uses a directly wired `10x10` matrix keyboard. The goal is to minimize key overloading for high-frequency operations and improve real-device usability. Storage keeps a `TF / MicroSD` card for logging calculation history and results.

## Solution Overview

- Main platform: `Arduino Mega 2560`
- Text display: `LCD2004`
- Graphics display: `ST7920` parallel mode
- Input device: directly wired `10x10` matrix keyboard
- Storage medium: `TF / MicroSD` card
- Interaction model: `RPN`

## Design Goals

- Build a real embedded hardware calculator rather than a desktop demo
- Keep the project maintainable by separating display, keyboard, storage, and calculator core modules
- Prioritize high-frequency interaction efficiency and give common operations dedicated physical keys whenever possible
- Reserve expansion space for history browsing, graphics assistance, programmer mode, and maintenance mode

## Documentation Entry Points

- [PRD](./docs/PRD.md)
- [IO wiring notes](./docs/IO.md)
- [Keyboard reference](./docs/KEYBOARD.md)
- [Suggested project tree](./docs/PROJECT_TREE.md)

## Current Design Characteristics

- Clear division of labor between the two displays, with text and graphics shown separately
- `LCD2004` acts as the main operational display for current input, expression, result, and system status
- `ST7920 12864` acts as the graphics panel for function curves, coordinates, and graph-based assistance
- The graphics module already supports user-defined function input instead of using a hard-coded demo function
- `WINDOW` coordinate window editing is already supported, with direct adjustment of `Xmin / Xmax / Ymin / Ymax`
- `TRACE`, `VALUE`, and `ZERO` are already supported for cursor tracking, evaluating `y` at a chosen `x`, and searching for a root inside the current window
- `MIN / MAX` search within the current window range is already supported
- The keyboard is scanned directly by the main controller, which matches the pin resources available on `Mega2560`
- `D0 / D1` are reserved for `Serial` upload and debugging, while `Serial1 / Serial2 / Serial3` remain available for future peripherals
- `TF` card logs use sequential filenames such as `1.txt / 2.txt / 3.txt ...`
- The software architecture is organized in layers: `App / Keyboard / Display / Storage / CalculatorCore / Diagnostics`

## Current Graphics Capabilities

- Function input: the current function expression can be entered on the graph function editing page
- `WINDOW`: edit the viewing window and immediately redraw the graph
- `TRACE`: move the tracking point left and right and inspect the current `x / y`
- `VALUE`: enter or reuse the current `x` and compute `y=f(x)`
- `ZERO`: search for one root within the current graph window
- `MIN / MAX`: search for one local minimum or maximum within the current graph window
