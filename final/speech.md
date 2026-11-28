## Slide 1 — Title
*20 seconds*

Good morning, everyone.

Today I will present my thesis on the loss characterization and efficiency optimization of a four-level flying-capacitor bridgeless totem-pole PFC converter.

The main objective of this work was to identify the dominant loss mechanisms and investigate solutions to improve the overall conversion efficiency.

## Slide 2 — Table of Contents
*10 seconds*

The presentation is divided into three main technical contributions: the development and validation of a simulation model, component-level optimization, and the investigation of an alternative switching technique.

## Slide 3 — Why power factor correction?
*20 seconds*

Conventional rectification stages typically draw a distorted, pulsed current from the electrical grid.

A PFC converter addresses this problem by shaping the input current into a sinusoidal waveform, aligned in phase with the grid voltage, while regulating the DC output voltage.

The challenge is achieving this functionality with high efficiency and power density.

## Slide 4 — PFC topologies: Boost vs. four-level FC
*30 seconds*

The conventional boost PFC is a mature and relatively simple solution. However, it suffers from conduction losses in the diode bridge and requires semiconductor devices capable of blocking the entire DC-bus voltage.

The four-level flying-capacitor topology addresses these limitations by eliminating the diode bridge and distributing the blocking voltage among multiple devices.

Smaller switching-node voltage steps and a higher effective switching frequency also allow the input inductance to be reduced, at the expense of increased circuit and control complexity.

## Slide 5 — EPC91107: Converter topology
*30 seconds*

The topology investigated in this work consists of six high-frequency GaNFETs, two low-frequency silicon MOSFETs, and two flying capacitors.

With a 400-volt DC bus, the switching node can assume four different voltage levels, approximately 0, 133, 266 and 400 volts.

Consequently, each high-frequency device is nominally required to block only one-third of the output voltage.

Furthermore, phase-shifted modulation produces an effective switching frequency three times higher than the individual device switching frequency.

## Slide 6 — EPC91107: Reference hardware
*15 seconds — Cumulative: 2:05*

The hardware reference is the EPC91107 evaluation kit, rated for five kilowatts.

The investigated operating conditions are a 230-volt AC input, a 400-volt DC output, and a device switching frequency of 140 kilohertz, resulting in an effective frequency of 420 kilohertz.

## Slide 7 — Experimental characterization and modelling
*5 seconds*

The first stage of the work consisted of establishing an experimental reference and developing the corresponding simulation models.

## Slide 8 — Laboratory measurements
*30 seconds*

The converter was characterized experimentally through a power sweep ranging from 50 watts to approximately five kilowatts.

Switching-node voltage and input-current waveforms were acquired to investigate the electrical behavior of the converter.

A power analyzer was used to measure the overall AC-to-DC conversion efficiency, while an infrared camera provided information about package and PCB temperatures.

These measurements, together with the component datasheets, established the reference for the simulation environment.

## Slide 9 — Model development: SPICE vs. PLECS
*40 seconds*

Two complementary simulation environments were used.

LTspice was employed at the device level, where detailed semiconductor models allowed the investigation of switching transients, parasitic effects and switching energies.

The extracted loss characteristics were then transferred into PLECS through lookup tables, enabling computationally efficient converter-level electrical and thermal simulations.

An important result of this characterization was the identification of discrepancies between the original EPC2304 SPICE model and its datasheet characteristics.

These discrepancies were reported to EPC, which subsequently revised the model. The updated version was used for the simulations presented in this work.

## Slide 10 — Validation: Measured vs. simulated efficiency
*35 seconds — Cumulative: 3:55*

This graph compares the experimentally measured efficiency with the results obtained from PLECS.

The model reproduces the general efficiency trend, although it systematically overestimates the experimental results.

Several loss mechanisms were either simplified or omitted, including additional AC winding losses in the inductors, PCB parasitic effects, and capacitor equivalent series inductances.

The consumption of auxiliary circuits, such as the microcontroller and sensing circuitry, was also excluded.

Nevertheless, the model provides a useful reference for identifying the dominant loss mechanisms and evaluating the relative impact of different optimization strategies.

## Slide 11 — Baseline losses and component optimization
*5 seconds*

The developed model was then used to investigate the internal distribution of converter losses.

## Slide 12 — Baseline loss breakdown at 5 kW
*40 seconds*

At the rated output power, the original converter presents approximately 86.6 watts of modeled losses.

The largest contribution comes from the capacitors, accounting for approximately 34 watts, of which 31 watts are associated with the bulk capacitors alone.

The high-frequency GaNFETs represent the second-largest contribution, with approximately 29 watts, predominantly associated with switching losses.

Another significant contribution comes from the low-frequency MOSFETs.

Based on these results, three optimization targets were identified: reducing bulk-capacitor ESR, reducing low-frequency MOSFET conduction losses, and reducing high-frequency GaNFET switching losses.

## Slide 13 — Targets A and B: Component substitutions
*30 seconds*

The first two targets were addressed through component substitutions, without modifying the original converter topology or modulation strategy.

The bulk capacitors were replaced with alternatives featuring a significantly lower equivalent series resistance, reducing their modeled losses from approximately 31 to 6.8 watts.

Similarly, replacing the low-frequency MOSFETs with devices featuring a lower on-state resistance reduced their losses from 9.76 to 5.48 watts.

These modifications directly address the dominant resistive loss mechanisms.

## Slide 14 — Targets A and B: Power sweep
*30 seconds — Cumulative: 5:40*

The modified converter was then simulated across the entire operating range.

At five kilowatts, the total modeled losses decreased from 86.58 to 55.35 watts, corresponding to a 36-percent reduction.

The simulated efficiency increased from 98.38 to 98.89 percent.

However, the modifications also changed the relative distribution of losses.

The high-frequency GaNFETs now represent approximately 49 percent of the remaining modeled losses, making their switching behavior the next optimization target.

## Slide 15 — Integrated Triangular Current Mode
*5 seconds*

To address this final target, I investigated a soft-switching technique known as integrated Triangular Current Mode, or iTCM.

## Slide 16 — Why introduce an auxiliary inductor?
*30 seconds*

During the positive grid half-cycle, achieving zero-voltage switching on the low-side devices requires a sufficiently negative switching-node current before turn-on.

In a conventional PFC converter, the input-inductor current is predominantly positive during this half-cycle.

A possible solution would be to increase its triangular ripple until the required negative current is reached.

However, this would significantly increase both the RMS current and the ripple injected into the electrical grid.

The objective of iTCM is therefore to generate the required commutation current without imposing the entire additional ripple on the grid current.

## Slide 17 — iTCM derivation: Separating current components
*50 seconds*

To explain the operating principle, I will first consider a simplified two-level totem-pole converter.

The first step consists of introducing an auxiliary inductor, L-b, in parallel with the main grid inductor, L-g.

Since the two inductors experience the same instantaneous voltage, their current slopes are inversely proportional to their inductances.

By selecting L-b to be significantly smaller than L-g, a much larger high-frequency triangular current can be generated in the auxiliary branch.

However, the auxiliary inductor should not carry the low-frequency current required for power transfer.

For this reason, a capacitor, C-b, is introduced in series with L-b. The capacitor presents a high impedance at the grid frequency while allowing the high-frequency commutation current to circulate.

## Slide 18 — iTCM derivation: Integrating the auxiliary branch
*50 seconds*

The final step consists of connecting the auxiliary branch directly to the AC neutral rather than to the input phase.

The high-frequency commutation current can therefore circulate largely within the converter, rather than flowing through the electrical grid.

The resulting current distribution is illustrated on the right.

The blue waveform represents the main inductor current, which maintains the low-frequency component required for power transfer, with a relatively limited high-frequency ripple.

The red waveform represents the auxiliary inductor current, characterized by a much larger triangular ripple.

Their sum, represented in green, is the switching-node current.

By appropriately controlling this current, its negative valley reaches the required ZVS threshold, while the grid current retains a substantially smaller ripple.

The two current requirements are therefore largely decoupled.

## Slide 19 — Four-level iTCM: Design and control
*50 seconds*

This operating principle was subsequently extended to the four-level flying-capacitor converter.

The original grid inductance of 13.7 microhenries was retained, while the auxiliary branch was implemented using a 2.7-microhenry inductor and a 3.3-microfarad capacitor.

The selected negative commutation-current threshold was minus 15 amperes, with a dead time of 20 nanoseconds.

Unlike conventional fixed-frequency modulation, the controller adjusts the duration of each switching state according to the instantaneous current.

A custom finite-state machine was developed in LTspice, monitoring both the current-reference threshold and the ZVS threshold to determine the switching sequence.

Additional mechanisms were introduced to manage voltage-level transitions and prevent the controller from stalling when the inductor voltage approaches zero.

To the best of our knowledge, this represents the first reported simulation-based application of iTCM to this specific four-level topology.

## Slide 20 — Turn-on event: Hard switching vs. iTCM
*45 seconds*

The effectiveness of the proposed technique can be observed by comparing these two simulated turn-on transients.

Under hard-switching conditions, the gate voltage begins rising while the device is still blocking approximately 133 volts.

The simultaneous presence of drain-source voltage and drain current produces a substantial instantaneous power peak.

With iTCM, the negative commutation current discharges the device output capacitance before significant channel conduction begins.

The drain-source voltage therefore decreases before the gate voltage reaches its turn-on region, substantially reducing the dissipative overlap.

The negative instantaneous terminal power visible on the right is mainly associated with energy released from the output capacitance. It should not be interpreted as negative dissipated power.

## Slide 21 — iTCM: HF GaNFET losses at 3.4 kW
*40 seconds*

To quantify the benefits of this technique, both configurations were simulated in LTspice at the same output power of 3.4 kilowatts, over the positive grid half-cycle.

The total losses of the six high-frequency GaNFETs decreased from 16.83 to 5.18 watts, corresponding to a reduction of approximately 69 percent.

More importantly, switching losses decreased by over 96 percent.

As expected, conduction losses increased because of the additional circulating current required to achieve ZVS.

Nevertheless, at the semiconductor level, the switching-loss reduction clearly outweighs the increase in conduction losses.

## Slide 22 — iTCM: Converter-level trade-off
*50 seconds — Cumulative: 11:00*

However, reducing semiconductor losses does not necessarily translate into an equivalent improvement in overall converter efficiency.

The auxiliary branch introduces additional components and circulating currents, increasing losses in several parts of the converter.

In particular, the main inductor losses increase, and the auxiliary inductor introduces an estimated additional loss of approximately four watts.

When these contributions are included, the estimated total converter losses decrease from 34.69 to 31.26 watts, corresponding to a reduction of approximately ten percent.

The estimated efficiency consequently increases from 98.97 to 99.08 percent.

Although this is a promising result, the net improvement is considerably smaller than the semiconductor-level improvement.

Furthermore, the auxiliary branch has not been fully characterized. The converter-level efficiency improvement must therefore be considered preliminary.

## Slide 23 — Conclusions and future work
*5 seconds*

These results allow us to identify both the potential and the limitations of the investigated approach.

## Slide 24 — Conclusions: Benefits and limitations
*30 seconds*

In conclusion, conventional component optimization reduced the total modeled losses by 36 percent at rated power.

The subsequent implementation of iTCM demonstrated a 69-percent reduction in high-frequency GaNFET losses at the investigated operating point.

However, this technique introduces additional circulating current, passive-component losses and volume constraints.

Furthermore, a degradation of input-current harmonic distortion is expected but has not yet been quantified, and ZVS is not consistently achieved near the grid zero crossings.

The overall benefits therefore require further investigation.

## Slide 25 — Future work: From proof of concept to prototype
*25 seconds*

Future work should initially focus on implementing the iTCM controller in PLECS, completing the characterization of the auxiliary branch and extending the analysis across the entire operating range, including input-current harmonic distortion.

The subsequent step would be the development of a functional hardware prototype, allowing the simulation results to be experimentally validated in terms of conversion efficiency and power quality.

## Slide 26 — Closing
*5 seconds — Cumulative: 12:05*

Thank you for your attention. I am available for any questions.
