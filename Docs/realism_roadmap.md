# Circuit Scraper realism roadmap

**Circuit Scraper is an educational diagnostics and micro-soldering training tool.** The first milestone is a joint the learner can inspect without the HUD: at maximum zoom, a tinned via, a cleared pad and a soldered lead should look distinct, and the learner should be able to watch a joint form, cool and retain its shape.

This roadmap builds on the [original concept](motherboard_repair_game_plan.md) and shifts the focus from a repair-shop game to a structured educational lab with escalating fault difficulty and diagnostic instrumentation. The [README](../README.md) lists the current controls. The phases below are proposed work in recommended order. Each ends with a verification check.

## Starting point

The Unreal Engine 5.9 project already supports the NES and ASUS boards, multimeter probing, generated faults, component extraction and reinstallation. Each pad and via tracks temperature, solder, melt fraction, flux, oxidation and damage. The simulation includes different alloy melting ranges, iron temperature recovery, hot-air falloff and wick saturation.

Keep these behaviours working throughout the phases.

- Both board faces share the state of a through via. Separate contacts on opposite faces keep independent states.
- One syringe click coats one target. Hot air heats an area.
- Holding left click heats with the iron. Holding either Shift key while heating feeds solder once the joint is hot enough. Releasing Shift stops feeding and leaves the iron in contact.
- Scene and magnifier brightness stay aligned down to −3.00 EV.

## Phase 1 — Physical solder joints and vias

- [ ] Give through-hole pads a visible plated barrel and drill opening. Show the component lead separately so a cleared hole with a lead looks different from an empty hole. (DONE)
- [ ] Shape solder around the lead and copper pad. Use a curved fillet at the toe of a surface-mount lead and a ring around a through-hole lead, updating both faces of a through-hole barrel when solder is added or drained.
- [ ] Drive shape and reflections from solder volume and melt fraction. Preserve the cooled shape after the player changes tools or moves the camera.
- [ ] Use detailed geometry near the camera and simpler representations at bench distance. Keep the appearance and hit target aligned at both scales.

**Playable check.** On the NES board, inspect `VIA1`, clear `C14.1`, and leave `C14.2` intact. Compare all three with the HUD hidden. Refill the cleared joint, let it cool, flip the board and zoom back in. The solder should still be visible.

## Phase 2 — Wire feed, wetting and bridges

- [ ] Track the amount of wire fed, solder on the tip, solder on the board and solder removed. Shorten the wire as it melts.
- [ ] Let hot, fluxed copper draw solder along exposed metal. Let oxidised surfaces resist wetting. Keep the solder mask dry during a normal application.
- [ ] Replace the current 115% fill cap with visible excess solder that can bead up or bridge adjacent leads. Track which contacts the bridge touches for Phase 5.
- [ ] Distinguish too little solder, poor wetting, a disturbed joint and a sound joint. Let a player recover with flux, reflow, wick or suction.

**Playable check.** Feed solder onto NES `U6` pin 36, between pins 35 and 37. A normal feed leaves adjacent pins separate. Deliberate overfeeding can create a visible bridge. Remove it with wick and verify that the wire and solder amounts reflect what moved.

## Phase 3 — Heat transfer and board damage

- [ ] Extend the current heat model to connected copper, ground planes, component bodies and the surrounding board. Limit the simulation to areas with meaningful temperature changes.
- [ ] Vary heat transfer with tip shape, contact area and tip condition. Let the tip cool under load and recover when lifted.
- [ ] Model hot-air height, angle, airflow and nozzle size. Show the resulting footprint on the board before the player applies heat, and attenuate heat through the PCB thickness so heating one face does not immediately melt SMD parts on the opposite face.
- [ ] Track heat exposure over time. Show discolouration, blistering, lifted pads or component damage as exposure accumulates.

**Playable check.** Starting from a cold NES board, time how long `C14.1` on ground and `C14.2` on a signal net take to melt with the same tip. The ground connection should take longer. Repeat at different frame rates and check that the outcome stays consistent.

## Phase 4 — PCB materials and inspection

- [ ] Add subtle relief over copper traces, variation in solder-mask roughness and contact shadows beneath leads. Keep silkscreen edges readable at macro zoom.
- [ ] Give exposed copper, plated holes, solid solder, molten solder and flux residue distinct reflections under the desk lamp.
- [ ] Add localised scratches, dust, fingerprints, corrosion and ageing. Keep cosmetic wear separate from clues that identify a fault.

**Playable check.** Inspect the same joint under two lamp angles at maximum and minimum brightness. Check both the main camera and magnifier. A drill opening, a puddle of flux and a solder bridge should remain distinguishable without a highlight.

## Phase 5 — Electrical consequences and diagnosis

- [ ] Pass bridge, fracture and lifted-pad events to the circuit solver. Preserve the original board connections so removing a bridge reverses only the connection it added.
- [ ] Model intermittent joints, temperature-dependent faults and capacitor leakage alongside the existing short, open, high-ESR and cracked-trace faults.
- [ ] Expose net waveform, AC ripple and clock/signal state from `CircuitGraphComponent` (`SolvedFrequencyHz`, `MeasureACVoltageBetweenNets`) so high-ESR and missing-signal faults look normal on DC volts but fail under oscilloscope inspection.
- [ ] Give probes contact resistance and optional pressure-sensitive readings. Add a way to measure lead resistance by touching the probes together.
- [ ] Support trace repair with exposed copper and jumper wire. Verify continuity across the repaired segment.

**Playable check.** Record the unpowered resistance between ASUS `PU1.1` (`+5V_MAIN`) and `PU1.2` (`GND`). Bridge them and verify the short with the meter. Wick away the bridge and confirm the reading returns to its starting value. Bridging two pads already on the same net should leave the circuit unchanged.

## Phase 6 — Tool handling and component placement

| Tool | Proposed behaviour |
| --- | --- |
| Iron | Interchangeable tips, oxidation, tinning and cleaning with brass wool or a sponge |
| Hot air | Independent airflow and temperature controls, adjustable height and angle |
| Pump | Nozzle seal, partial suction, clogging and cleaning |
| Wick | Visible solder uptake along the braid, cutting and advancing fresh copper |
| Flux syringe | Metered drops, bubbling, evaporation and residue that can be cleaned |
| Tweezers | Grip pressure, slipping, rotation and fine alignment before release |

- [ ] Keep the mouse wheel for camera zoom. Offer a remappable modifier for adjusting tool height and an assisted mode for precise targeting.
- [ ] Enforce face-specific tool access for SMD pads and body-occlusion checks for through-hole pads so tools cannot pass through a component body on the top face.
- [ ] Gate component extraction on all pins being cleared or currently molten: pulling while solid solder remains should resist lift or tear the pad, while supporting heat-and-pull tension from the opposite face (paired with the tilting PCB holder) for multi-pin and two-lead rework.
- [ ] Add a parts tray with values, package sizes and polarity markings. Let incorrect selection, reversed orientation and missing connections affect the circuit.

**Playable check.** Place a replacement on dry pads. Leave one lead unsoldered and verify that the part fails its electrical check. Complete the remaining joint and retest. Repeat with a reversed polarised part and verify a different result.

## Phase 7 — Bench instruments, sound and effects

- [ ] Add an **oscilloscope** driven by the solver's net frequency, AC amplitude and ripple state, with timebase (time/div), vertical scale (volts/div), trigger and AC/DC coupling controls for diagnosing clock, audio, video and high-ESR ripple faults.
- [ ] Add a **current-limited bench power supply (CC/CV)** showing live rail voltage and current draw, current-limit foldback on dead shorts and safe voltage injection.
- [ ] Add a **thermal camera overlay** driven by the pad and component temperature model so learners can locate hidden shorted components without visual burn marks.
- [ ] Add an optional **boardview / net-highlight toggle** (disabled in exam mode) to help beginners trace connected pads across both faces of the board.
- [ ] Add a tilting PCB holder, focusable microscope, soldering and hot-air stations, cleaning brush, isopropyl alcohol and fume extractor.
- [ ] Tie directional airflow, flux crackle, pump recoil, tweezer clicks, continuity beeps and wire movement to the corresponding tool actions. Vary smoke, heat distortion and droplets with the material state.

**Verification check.** On a board with a hidden shorted SMD capacitor (`EProblemVisualCue::None`), use the bench PSU current limit and thermal camera to isolate the heating part, compare its temperature with the joint readout, and switch on the extractor. Then probe a high-ESR or clock fault with the oscilloscope to confirm the waveform defect disappears after rework. Repeat with sound muted to confirm the visual cues are sufficient.

## Phase 8 — Educational level progression and lab assessment

- [ ] Structure `FBoardProblem` scenarios into an escalating **curriculum of levels** instead of random-only faults, where each tier introduces harder diagnostic ambiguity and rework constraints.
- [ ] Start each lab with a symptom brief and optional guided hints (`DiagnosticSteps`, `ChecklistLabels`, `ExpectedHealthyReading`), with an exam mode that hides hints and net overlays.
- [ ] Carry the board state through diagnosis, removal, pad preparation, replacement, soldering, cleaning and final verification.
- [ ] Grade **diagnostic methodology and workmanship** rather than arcade score or parts cost: flag unsafe actions (probing resistance while powered, pulling components before solder melts, overheating/lifting pads, replacing healthy components before isolating the fault, or leaving bridges).
- [ ] Support JSON import/export of custom `FBoardProblem` lab scenarios so instructors can author new faults and grading criteria on any supported KiCad board.

| Level | Focus | What the learner must demonstrate |
| --- | --- | --- |
| 1 — Visual & Continuity | Obvious damage, blown fuses, open traces | Safe unpowered continuity/resistance checks, through-hole desoldering and clean joint formation |
| 2 — Power Rail Shorts | Invisible `ShortToGround` on a shared rail (`VisualCue::None`) | Distinguish a shorted rail from a dead regulator using diode mode, current-limited PSU and thermal camera |
| 3 — Signal & Ripple Analysis | `DegradedHighESR`, missing clocks, audio/video drop | Use the **oscilloscope** to spot AC ripple or missing waveforms that look normal on a DC multimeter |
| 4 — Precision & Intermittent Faults | Fine-pitch IC bridges, cracked traces, heat-sensitive joints | Reproduce thermal faults, perform hot-air rework without lifting adjacent pads, repair traces with jumper wire and pass a full verification cycle |

**Verification check.** Resolve the original symptom on a Level 3 or 4 lab while leaving a new solder bridge elsewhere or probing resistance with power on. The assessment should keep the lab open, report the specific measurement failure and methodology deduction, and let the learner complete the repair cleanly without resetting the board.

## Verification and implementation references

Run the existing `CircuitScraper` automation suite after each phase. Add a regression test for each new state change that can be measured in code. For visual changes, capture matching before-and-after views on both boards and compare frame time at bench distance and macro zoom.

| Area | Starting point |
| --- | --- |
| Solder state, geometry and heat | [CircuitTypes.h](../Source/CircuitScraper/Circuit/CircuitTypes.h) and [MotherboardActor.cpp](../Source/CircuitScraper/Motherboard/MotherboardActor.cpp) |
| Electrical measurements and faults | [CircuitGraphComponent.cpp](../Source/CircuitScraper/Circuit/CircuitGraphComponent.cpp) and [MultimeterActor.cpp](../Source/CircuitScraper/Tools/MultimeterActor.cpp) |
| Tool motion, input and feedback | [DesolderToolsActor.cpp](../Source/CircuitScraper/Tools/DesolderToolsActor.cpp), [WorkbenchPlayerController.cpp](../Source/CircuitScraper/Core/WorkbenchPlayerController.cpp) and [WorkbenchHUD.cpp](../Source/CircuitScraper/UI/WorkbenchHUD.cpp) |
| Regression tests | [WorkbenchTests.cpp](../Source/CircuitScraper/Tests/WorkbenchTests.cpp) and [HotAirTests.cpp](../Source/CircuitScraper/Tests/HotAirTests.cpp) |
