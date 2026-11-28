# Master's Thesis Defense — Revised Speaker Script

**Candidate:** Giorgio Armignacco  
**Target duration:** 12 minutes  
**Deck:** `main.tex` — 12 slides  
**Language:** English  
**Note:** Timing targets are approximate; thesis citations are for preparation and are not intended to be spoken.

## Slide 1 — Loss Characterization and Efficiency Optimization (0:20)

Good morning. My name is Giorgio Armignacco, and today I will present my Master's thesis on the loss characterization and efficiency optimization of a four-level flying-capacitor bridge-less totem-pole PFC converter. The work follows two directions: identifying and reducing losses through component substitution, and investigating integrated Triangular Current Mode, or iTCM, to address the remaining high-frequency semiconductor losses.

*Source: Thesis title page and Summary.*

## Slide 2 — EPC91107: Reference hardware (0:45)

The reference hardware is the EPC91107 evaluation platform developed by Efficient Power Conversion. It is a single-phase, five-kilowatt, four-level flying-capacitor PFC converter with a nominal input of 230 volts RMS and a regulated 400-volt DC output. The high-frequency leg contains six EPC2304 GaN transistors, operating at 140 kilohertz. Because of the multilevel phase-shifted modulation, the effective input-inductor ripple frequency is 420 kilohertz. The exploded view shows the separate power stage, flying-capacitor board, main board, and controller interface. This is the existing design whose losses were characterized, rather than a converter designed from scratch.

*Source: Thesis Sec. 3.1; Fig. 3.1; Tab. 3.1.*

## Slide 3 — Four-level switching structure (0:45)

The power stage contains a fast-switching GaN leg and a low-frequency silicon MOSFET leg, while the flying capacitors establish the intermediate voltages. Instead of switching directly between zero and 400 volts, the switching node can assume four levels: approximately zero, 133, 267, and 400 volts. Therefore, each GaN device blocks only about one third of the DC bus voltage during normal balanced operation. Three phase-shifted switching cells also multiply the effective inductor ripple frequency by a factor of three. These characteristics reduce device voltage stress and help limit magnetic-component size, although they make the switching sequence more complex.

*Source: Thesis Secs. 3.1–3.2; Eq. 2.20; Fig. 3.2.*

## Slide 4 — Complementary simulation models (0:50)

The first part of the work was to construct models that could resolve both device-level behavior and system-level losses. LTspice was used to investigate the semiconductor models, parasitic capacitances, gate-drive dynamics, and individual switching transients. PLECS was used to simulate the complete converter, including loss lookup tables and equivalent thermal networks. The models were checked against component data and, where available, measurements from the development platform. This combination allowed the simulation to produce a component-level loss breakdown over the converter's operating range and then guided the choice of optimization targets.

*Source: Thesis Chapter 4.*

## Slide 5 — Baseline loss breakdown at 5 kW (0:55)

A power sweep was performed from low load to approximately five kilowatts. At rated output power, the baseline model predicts 86.58 watts of total included losses, corresponding to 98.28 percent efficiency. The chart highlights the main contributors. The capacitors account for approximately 33.7 watts, the high-frequency GaN transistors for about 29.4 watts, and the low-frequency MOSFETs for about 9.8 watts. The remaining losses are distributed among the inductors, the auxiliary circuits, and the EMI filter. This breakdown is particularly useful because it identifies where an intervention can deliver the largest benefit, rather than relying on a general redesign.

*Source: Thesis Sec. 5.1; Fig. 5.3; Tab. 5.4.*

## Slide 6 — Targeted component substitutions (0:55)

The first optimization step addressed the largest avoidable losses without changing the topology or the modulation. The output bulk capacitors were replaced with a lower-ESR alternative. In the five-kilowatt simulation, this reduced their dissipation from 31.11 to 6.78 watts. The low-frequency MOSFETs were then replaced by devices with a lower on-state resistance, reducing their dissipation from approximately 9.76 to 5.48 watts. The modified PLECS model was simulated under the same operating conditions as the baseline. Therefore, the comparison isolates the effect of the selected components, rather than combining hardware improvements with a new control method.

*Source: Thesis Secs. 5.2–5.3; Tabs. 5.9–5.11.*

## Slide 7 — Full-load efficiency improvement (0:55)

The resulting efficiency curve shows an improvement across the operating range, particularly at high power. At five kilowatts, total simulated losses decrease from 86.58 to 55.35 watts. This is approximately a 36-percent reduction, with efficiency increasing from 98.28 to 98.89 percent. However, the new breakdown reveals a different bottleneck. GaN transistor losses now represent almost 49 percent of the included total losses. Since the dominant remaining GaN contribution is associated with switching, simply replacing the capacitors and low-frequency devices is no longer sufficient. This is the point where the investigation moves from component selection to switching strategy.

*Source: Thesis Sec. 5.3; Tabs. 5.8 and 5.13.*

## Slide 8 — iTCM topology: progressive derivation (1:30)

To explain the second part of the work, I will derive the iTCM topology from a conventional PFC circuit, rather than reviewing the general principle of zero-voltage switching. In the initial CCM configuration on the left, the main inductor Lg must transfer grid power while also carrying the switching-current ripple. In conventional triangular-current operation, the ripple is increased until the current reaches the negative value needed for commutation. That is possible, but it forces the same magnetic component to handle both low-frequency power transfer and a large high-frequency current swing.

The first modification is to introduce a smaller inductor, Lb, in parallel with Lg. For approximately the same applied inductor voltage, current slope is inversely proportional to inductance. Therefore, choosing Lb much smaller than Lg produces a significantly larger triangular ripple in the auxiliary path. The switching-node current is the sum of the two branch currents. However, this arrangement is not yet the final solution, because the auxiliary inductor also carries an undesired low-frequency component and may require additional magnetic-core margin. The next steps address the current path rather than the existence of the ripple itself.

*Source: Thesis Sec. 6.1; Figs. 6.3(a,b) and 6.4(a–c).*

## Slide 9 — iTCM topology: confine the HF current (1:35)

The third step is to insert a capacitor, Cb, in series with the auxiliary inductor. At grid frequency, the capacitor strongly limits the low-frequency component, while the auxiliary branch can still carry the high-frequency triangular current. This separates the magnetic requirements of the two inductors more effectively. But in the configuration shown on the left, the high-frequency current can still circulate through the AC input, which is undesirable for grid-current quality and EMI filtering.

The final step is therefore to change the position of the entire Lb–Cb branch. Instead of connecting it across the main inductor, it is integrated between the converter switching node and AC neutral. This provides a local path for the high-frequency commutation current. The main inductor primarily processes the grid-power current, while the auxiliary branch carries the large triangular ripple required at the switching node. The essential idea is not to eliminate that ripple: it is to keep it predominantly inside the power stage rather than imposing it directly on the grid. Under the design approximation, the capacitor voltage follows the grid input, so the inductor ripple slopes remain related through the ratio Lg over Lb. This is the operating principle that makes iTCM attractive for this converter.

*Source: Thesis Secs. 6.1–6.1.1; Figs. 6.3(c,d) and 6.4(d).*

## Slide 10 — Four-level implementation: design and control (1:15)

The final iTCM concept was then adapted to the four-level EPC91107 power stage, shown here. The original 13.7-microhenry main inductor is retained. The auxiliary branch uses a 2.7-microhenry inductor and a 3.3-microfarad series capacitor. The estimated commutation-current target is approximately 7.94 amperes, based on the device output capacitance, voltage step, and chosen dead time.

I implemented a custom finite-state-machine controller in LTspice. Instead of advancing on a fixed switching clock, the machine reacts to two current-crossing events: the reference-current event, iREF, and the ZVS-current event, iZVS. These events govern the progression between switching states, while the available switching-node levels change with the instantaneous grid voltage. Consequently, the switching frequency varies with operating conditions. The purpose of this model was to assess whether the current trajectories and commutation sequences were feasible in the four-level topology.

*Source: Thesis Secs. 6.1.1–6.2.2; Fig. 6.7; Tab. 6.1.*

## Slide 11 — Switching waveforms: hard switching vs iTCM (1:15)

These LTspice waveforms compare the turn-on of the same low-side GaN device. On the left, in hard-switching operation, gate activation occurs while a substantial drain-source voltage is still present, and the transition produces a pronounced current spike. On the right, with iTCM, the drain-source voltage has already started to decrease before the gate voltage rises. The resulting voltage-current overlap during turn-on is much smaller. The precise transition may be quasi-ZVS or full ZVS depending on the operating condition, so it is important not to describe every event as ideal ZVS.

The simulations also confirmed ZVS at transitions between adjacent switching-node voltage levels, even though the controller does not explicitly enforce the ZVS threshold during those transitions. Near the AC zero crossing, however, the controller may use forced commutations to maintain operation, and the ZVS condition is not always met.

*Source: Thesis Secs. 6.2.3–6.2.5; Figs. 6.12 and 6.18.*

## Slide 12 — iTCM results: loss reduction and limits (1:00)

Finally, at a 3.4-kilowatt operating point, evaluated over the positive ten-millisecond grid half-cycle, the six GaN devices dissipate approximately 16.83 watts under hard switching and 5.18 watts under iTCM. That is a 69.2-percent reduction in their simulated losses. A broader, preliminary accounting estimates total losses of 34.69 watts and 31.26 watts, respectively, but the smaller improvement reflects increased losses elsewhere, especially in the inductors. More importantly, the auxiliary branch has not been characterized accurately enough to claim a definitive converter-efficiency gain.

In conclusion, the thesis demonstrates a 36-percent simulated loss reduction through targeted component substitution and substantial additional GaN-loss potential through iTCM. The next steps are a complete PLECS implementation, a load sweep, evaluation of input-current distortion, and experimental validation. Thank you for your attention.

*Source: Thesis Secs. 6.2.4–6.2.5 and Chapter 7; Tabs. 6.2–6.3.*

---

### Timing summary

| Slide | Target |
|:--|--:|
| 1 | 0:20 |
| 2 | 0:45 |
| 3 | 0:45 |
| 4 | 0:50 |
| 5 | 0:55 |
| 6 | 0:55 |
| 7 | 0:55 |
| 8 | 1:30 |
| 9 | 1:35 |
| 10 | 1:15 |
| 11 | 1:15 |
| 12 | 1:00 |
| **Total** | **12:00** |

**Delivery note:** These allocations are targets, not measured speaking times. Slides 8 and 9 deliberately receive the most attention because the committee already knows the general ZVS principle.
