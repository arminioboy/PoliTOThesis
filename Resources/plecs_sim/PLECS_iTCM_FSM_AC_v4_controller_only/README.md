# PLECS iTCM FSM – controller only (translated from AC v4 LTspice)

This package contains the **four code sections** of one PLECS **C-Script** block.
No power-stage components, LF MOSFET commands, or ideal voltage sources are included.

## C-Script block Setup (PLECS Standalone)

| Field | Value |
|---|---|
| Number of inputs | `[1,1,1,1,1,1,1,1,1,1]` (10 scalar ports) |
| Number of outputs | `[1,1,1,1,1,1,39]` (six gates + diagnostic vector) |
| Continuous states | `0` |
| Discrete states | `26` |
| Zero-crossing signals | `30` |
| Sample time | `[0,0; -2,0]` (continuous event detection + variable scheduled hits) |
| Direct feedthrough | `1` (all inputs) |
| C language standard | `C99` |
| Parameters | none; change named `#define` values in Code declarations |

Copy file `01_code_declarations.c` into **Code declarations**;
`02_start.c` into **Start**; `03_output.c` into **Output**;
`04_update.c` into **Update**. **Derivative** and **Terminate** stay empty.

These are C-Script *sections*: they are **not** standalone C programs and are not designed to be pasted together in a single section.

### Input ports (0-based indexes used in code)

| Port | Name | Units | Connect to |
|---:|---|---|---|
| 0 | `V_GRID_LN` | V | V(L,N): measured physical AC line-neutral voltage (signed) |
| 1 | `V_L0` | V | V(L,DC−): physical L relative to DC negative rail |
| 2 | `V_LC0` | V | V(LC,DC−): auxiliary-capacitor LC node relative to DC negative |
| 3 | `V_SWN0` | V | V(SWN,DC−): HF switch node relative to DC negative |
| 4 | `V_DC` | V | V(OUT,DC−): instantaneous DC-link voltage |
| 5 | `I_LEG` | A | Ileg = I(Lg) − I(Lb), *signed in same sense as original LTspice* |
| 6 | `I_REF` | A | The sinusoidal **signed** IREF |
| 7 | `I_ZVS` | A | I_ZVS = -10 A in normalized positive-half-wave coordinates; **do not flip externally** |
| 8 | `I_LG` | A | I(Lg), signed, for current alarm |
| 9 | `I_LB` | A | I(Lb), signed, for current alarm |

**Critical:** `V_GRID_LN` is signed AC voltage, not V(L,DC−); the latter
changes its reference as the external LF bridge commutates the neutral.
The LF leg, rectifying transistors and their drivers are **outside** this controller.

### Output terminals

| Terminal | Name | Meaning |
|---:|---|---|
| 0 | G1H | gate logic for HF pair 1 high |
| 1 | G1L | gate logic for HF pair 1 low |
| 2 | G2H | gate logic for HF pair 2 high |
| 3 | G2L | gate logic for HF pair 2 low |
| 4 | G3H | gate logic for HF pair 3 high |
| 5 | G3L | gate logic for HF pair 3 low |
| 6 | DEBUG | diagnostic vector as indexed below |

Gate signals are dimensionless **0/1**, not analog 5.5 V gate voltages. They incorporate
`TDT` gate inhibition, and gate polarity inversion on negative AC half-wave.
They do **not** model LTspice A-device analog rise/fall ramps (`T_RISE/T_FALL`).

### Diagnostic vector, output terminal 6

| Index | Name |
|---:|---|
| 0 | `MACHINE_STATE` |
| 1 | `OL_COUNT` |
| 2 | `OL2_COUNT` |
| 3 | `AC_NEG` |
| 4 | `AC_ACTIVE` |
| 5 | `AC_VIN` |
| 6 | `AC_VCB` |
| 7 | `AC_VSWN` |
| 8 | `AC_ILEG` |
| 9 | `AC_REF` |
| 10 | `AC_IZVS_PHYS` |
| 11 | `OL_VEQ` |
| 12 | `OL_WINDOW` |
| 13 | `OL2_WINDOW` |
| 14 | `REF_EVT` |
| 15 | `ZVS_EVT` |
| 16 | `WD_EXPIRED` |
| 17 | `WD_AGE_US` |
| 18 | `OL_AGE_US` |
| 19 | `OL_EXIT_UP` |
| 20 | `OL_EXIT_DN` |
| 21 | `OL2_EXIT_UP` |
| 22 | `OL2_EXIT_DN` |
| 23 | `OL_TREF_US` |
| 24 | `OL_TZVS_US` |
| 25 | `OL2_TREF_US` |
| 26 | `OL2_TZVS_US` |
| 27 | `OL_SESSION_US` |
| 28 | `OL2_SESSION_US` |
| 29 | `OL_I_ALARM` |
| 30 | `OL_LONG_ALARM` |
| 31 | `OL2_LONG_ALARM` |
| 32 | `VCB_TRACKING_ERROR` |
| 33 | `REF_CMP` |
| 34 | `ZVS_CMP` |
| 35 | `OL_SAFE_UP` |
| 36 | `OL_SAFE_DN` |
| 37 | `OL2_SAFE_UP` |
| 38 | `OL2_SAFE_DN` |

## Main operation

- Retains all original 0–12 operating states and 20–41 wait states.
- Retains 50–65 first overlap, 70–85 second overlap and all original ordered `.rule` transitions.
- Each overlap counter is a saturated integer in `[0,200]` instead of a separate 400-state LTspice `.machine`.
- Counter tick occurs exactly on the `OL_U_*→OL_LO_*` or `OL2_U_*→OL2_LO_*` transition.
- Preserves normalized full-cycle `AC_NEG` logic and H↔L gate inversion.
- Preserves the watchdog, comparator-edge REF/ZVS pulses and timed transitions.
- PLECS `NextSampleHit` schedules nanosecond deadlines; 30 zero-crossing signals locate current, voltage and boundary crossings.

## Important limitations / migration differences

**[soluzione da verificare]** The code has been statically generated and compile-tested
in a C mock of the PLECS macros, but has **not** been executed in PLECS Standalone.

1. LTspice `.machine 200p` and `delay()` semantics cannot be reproduced *bit for bit* by PLECS.
   The PLECS FSM commits at solver major steps when inputs cross the registered zero-crossings,
   or at requested `NextSampleHit` instants. This is more efficient, but timer quantization,
   comparator pulses and watchdog edges should be inspected.
2. Original `OL_TICK_DELAY=5 ns` and `OL2_TICK_DELAY=5 ns` are simplified to direct
   completion counting on a U→LO state transition (no delayed lookup).
3. The watchdog age resets immediately on state entry rather than after the LTspice
   `T_WD_EDGE=10 ns` delayed state-change detector.
4. Gate-driver analogue rise/fall times are not present: PLECS ideal switch gates
   must use 0/1 commands. External driver and protection remain the user’s responsibility.
5. The overlap centers are `VO_NOMINAL/3` and `2*VO_NOMINAL/3` (400 V default,
   matching LTspice `.param Vo`). The *instantaneous* `V_DC` input is used only
   for negative-half-wave voltage reflection. Equivalent inductance is fixed
   from `LG_H=13.7 µH` and `LB_H=2.7 µH`.
6. In contrast to LTspice native source nodes, the gate controller needs all 10
   measured inputs explicitly connected as shown above. In particular `I_ZVS`
   is a signed input provided as **−10 A**, not a physically flipped +10 A in negative half-wave.
7. `T_EVENT=2 ns` requires a PLECS solver that can resolve 2 ns transitions.
   PLECS C-script official zero-crossing and discrete-variable sample-time support is used.
8. In a zero-crossing inhibit band, all six outputs go low; this does not command the external LF leg.
9. The original v4 AC solution is itself not transient-validated in the supplied record;
   the translation cannot demonstrate its stability without PLECS simulation.

## Test / verification

First test the controller standalone using **synthetic sine, current ramps,
and dummy switch-node voltage signals**. Then connect its six gate commands to an
existing validated PLECS power circuit. Scope `DEBUG[0]`, `[1]`, `[2]`, `[3]`, `[4]`,
`[14]`, `[15]`, `[19]..[22]`, and the six gate outputs.

At each mains zero crossing verify an all-off gap and safe LF-leg sequencing.
At ±133.33 V and ±266.67 V verify counter increments, safe exits and phase rotation.
At every HF transition verify complementary gates are never both high.

**Sources:** user-supplied `Machine_overlap_dual_boundary_AC_v4.inc`; PLECS C-Script
reference https://docs.plexim.com/plecs/latest/c-scripts/ and
https://docs.plexim.com/plecs/5.0/components-by-category/cscript/.
