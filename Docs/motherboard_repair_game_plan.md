# Motherboard Repair Bench — Game Concept & Implementation Plan

## 1. Core Gameplay Loop

1. **Intake & Symptom Brief**
   - A broken 3D motherboard arrives on the ESD workbench mat with a symptom report (e.g., *"No POST"*, *"Dead 5V Rail"*, *"Random Shutdowns"*).
2. **Visual Inspection (`[1] Inspect`)**
   - Orbit/zoom the camera around the PCB. Look for physical clues: bulging/scorched capacitors, burnt MOSFETs, corroded pads, or hairline-cracked traces.
3. **Electrical Diagnostics (`[2] Multimeter`)**
   - Switch the multimeter dial between **DC Volts (V)**, **Resistance ($\Omega$)**, and **Continuity (Beep)**.
   - Place the **Black (COM)** probe on a ground pad/screw hole and touch the **Red** probe to test points, IC pins, or component pads.
   - Read live values on the 3D multimeter LCD and HUD tooltip to isolate the exact fault (e.g., `0.02V` short-to-ground on C14, `OL` open circuit on trace T7).
4. **Desoldering & Prep (`[3] Soldering Iron` / `[4] Hot Air & Tweezers`)**
   - Heat the damaged component's pads until solder melts (visual color shift + temperature ring + flux smoke), then extract the dead part with tweezers.
   - For broken traces, scrape mask and bridge with jumper wire.
5. **Component Replacement & Soldering (`[5] New Parts` + `[3] Soldering Iron`)**
   - Pick the matching replacement part from the parts tray (correct capacitance/voltage/orientation), place it on the pads, and feed solder wire with the iron to form clean shiny joints without overheating or bridging adjacent pads.
6. **Power-On & Verification**
   - Flip the bench PSU switch. If all rails (`12V`, `5V`, `3.3V`) stabilize and no shorts remain, the board POSTs (green status LED + fan spin + repair score).

---

## 2. Underlying Circuit Simulation Model

Keep the electrical simulation **node-graph based** (fast, deterministic, and easy to author levels):

- **Nodes & Nets**: Every pad, test point, and trace segment belongs to a `Net` (e.g., `GND`, `VCC_12V`, `VCC_5V`, `SIG_CLK`).
- **Components as Edges**:
  - **Resistor / Fuse**: Connects two nets with nominal resistance $R$; a *blown* fault sets $R = \infty$ (open).
  - **Capacitor**: Bridges a power net to `GND`; a *shorted* fault sets $R \approx 0.2\,\Omega$ (pulls the whole rail down to `~0.02V`).
  - **MOSFET / Voltage Regulator**: Takes `VIN` and outputs `VOUT` if `EN` is high and no downstream short exists.
  - **Trace**: Connects two pads; a *cracked* fault splits the net into two disconnected sub-nets.
- **Multimeter Solver**:
  - **Volts Mode**: Returns `NetA.voltage - NetB.voltage` (or `0.00V` if floating).
  - **Continuity / Resistance Mode**: Runs a lightweight BFS/nodal resistance check between `NetA` and `NetB`. Beeps when $R < 50\,\Omega$.

---

## 3. Tool & Interaction Mechanics

| Hotkey | Tool | Primary Mechanic | Fail / Skill Expression |
| :--- | :--- | :--- | :--- |
| `1` | **Inspect / Camera** | Smooth orbit, pan, macro zoom, optional thermal/UV overlay | Missing subtle hairline cracks if you don't zoom in |
| `2` | **Multimeter** | Place COM probe + move Red probe; dial switches `V / Ω / Continuity` | Probing powered board in Resistance mode gives warning/inaccurate reading |
| `3` | **Soldering Iron** | Hold tip on pad to heat ($150^\circ\text{C} \rightarrow 350^\circ\text{C}$); tap/hold solder wire to flow | Overheating ($>420^\circ\text{C}$ for too long) lifts the pad; too cold = cold joint |
| `4` | **Hot Air & Tweezers** | Melt SMD pads & lift damaged component off the board | Pulling before solder melts rips the pad |
| `5` | **Parts Tray** | Select replacement capacitor/resistor/IC and snap onto pads | Wrong value or reversed polarity causes smoke on power-on |

---

## 4. Recommended Tech Stack

- **Option A — Browser-First (Fastest to Prototype & Share)**
  - **Three.js + React Three Fiber** (or **Babylon.js**) + **TypeScript** + **Zustand** (state) + **Tailwind** (clean HUD).
  - Runs directly in the browser with zero install; easy to build procedural/low-poly 3D motherboards, glowing solder shaders, and particle flux smoke.
- **Option B — Desktop Indie Engine**
  - **Godot 4** (GDScript, lightweight, great 3D + UI system) or **Unity (URP)**.

---

## 5. Phased Implementation Plan

### Phase 1: Vertical Slice (1 Board, 1 Fault)
- Set up the 3D workbench scene (ESD mat, desk lamp lighting, camera orbit/zoom).
- Build a single simplified motherboard mesh with ~15–20 distinct components (CPU socket, RAM slots, VRM, capacitors, test pads).
- Implement the `Net` graph solver for a single fault: **Shorted 5V Capacitor (`C14`)**.
- Implement `[1] Inspect` and `[2] Multimeter` (2 probes + live LCD readout).

### Phase 2: Soldering & Repair Loop
- Implement `[4] Tweezers / Desolder` to remove the faulty `C14`.
- Implement `[5] Parts Tray` to place a new `470uF` capacitor.
- Implement `[3] Soldering Iron` with pad temperature curve, molten solder mesh/material transition, and flux smoke particles.
- Add Bench PSU power-on check and Win/Fail state.

### Phase 3: Fault Variety & Level Progression
- Add **Open Fuse / Burnt Resistor**, **Cracked Trace (jumper wire repair)**, and **Dead Voltage Regulator (Hot Air SMD)**.
- Add a **Level/Order System** (3–5 escalating boards with repair timer, parts cost, and solder quality rating).
- Add audio feedback: multimeter continuity beep, solder sizzle, PSU relay click, POST beep.
