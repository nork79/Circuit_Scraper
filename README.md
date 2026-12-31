# Circuit Scraper

Circuit Scraper is a motherboard repair simulator built with Unreal Engine 5.9 and C++. Inspect a board, diagnose a fault with a multimeter, and rework individual solder joints. The workbench includes an NES board based on OpenTendo and a simulated ASUS ROG Z790 board.

## Run the workbench

1. Install Unreal Engine 5.9 and the Visual Studio 2022 C++ game development tools with a Windows SDK.
2. Right-click `CircuitScraper.uproject` and generate Visual Studio project files.
3. Open the solution and build `CircuitScraperEditor` for **Development Editor** and **Win64**.
4. Open `CircuitScraper.uproject` and press **Play** in the workbench map.

The repository includes the Unreal assets and map. The scripts in `Tools/` are for regenerating assets and running checks. You can play without running them.

## Controls

| Key | Action |
| --- | --- |
| 1 / 2 | Inspect / multimeter |
| 3 | Soldering iron. Hold left click to heat and hold Shift while heating to feed solder. |
| 4 | Hot air. Hold left click to heat the area inside the ring. |
| 5 / 6 | Desoldering pump / copper wick |
| 7 / 8 | Rosin flux / tweezers |
| Tab / M | Next tool / change the active tool setting |
| B / P | Flip the board / toggle power |
| [ / ] | Previous board / next board |
| J / K | Open the problems panel / generate a fault |
| R | Reset the board |

## Tests

In Unreal Editor, open the Automation tab in Session Frontend and run the `CircuitScraper` tests. They cover board startup, controls, rework, solder feed, vias, hot air and the rework panel.

## Board data

The NES board uses [OpenTendo](https://github.com/Redherring32/OpenTendo) by Redherring32, © 2019–2024. See the [board data notes](Assets/KiCad/CHANGES.TXT) and [TAPR Open Hardware License](Assets/KiCad/LICENSE).
