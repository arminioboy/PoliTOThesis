* Machine_overlap_dual_boundary_AC_v4.inc
* Full-cycle extension of the user's dual-boundary v3 controller.
* All .state definitions, state numbers, and ordinary/overlap transition
* destinations are preserved. Only current operands, sign-dependent
* voltage monitoring, the zero-crossing reset, and gate command mapping
* have been changed.
*
* MANDATORY TOPOLOGY: AC source Vgrid L N (neutral N is NOT DC ground 0).
* During +grid, LF leg connects N to 0; during -grid it connects N to OUT.
* B1/B2 and LF MOSFET commands remain OUTSIDE this include.
* AC polarity is sensed from V(L,N), never V(L,0).
* The included full-cycle controller has NOT been transient-tested in LTspice.
* Do not run on physical hardware without a proper interlock / verification.
* Builds on the user's stable 133.33V overlap controller (v2).
* 266.67V overlap is newly added and has NOT been LTspice-simulated.
* Designed for both AC half-waves with external LF-leg rectification.
* COMPATIBILITY: intended for LTspice 26 .machine directives.
* STATUS: statically checked; LTspice transient simulation NOT executed.
* Drop-in replacement for Machine_overlap_133_v2.inc or Machine_overlap_133.inc.
* Include only THIS machine file, not both.
*
*====================================================================
* PARAMETERS
*
* RSENSE: current sensor impedance
* I_ZVS: negative threshold in normalized control coordinates; physical
*        threshold is mirrored to positive in negative AC half-wave
* I_REF: is an outside signal it is not included in the machine
* TDT: dead-time
* T_RISE: emulates gate driver behavior(6.5n original)
* T_FALL: emulates gate driver behavior(4.2n original)
* T_EVENT: time duration of each event pulse
* T_WD: maximum time permitted in an active switching state
* T_WD_EDGE: duration of the state-change detector reset interval
* WD_ENABLE: set to 0 to disable the watchdog completely
*====================================================================

.param RSENSE=1m
.param TDT=40n
.param T_RISE=6.5n  
.param T_FALL=4.5n
.param T_EVENT=2n
.param T_WD=5u
.param T_WD_EDGE=10n
.param WD_ENABLE=1

*====================================================================
* AC POLARITY / VIRTUAL POSITIVE-HALF-WAVE COORDINATES
*
* AC source must be between L and N. LF leg must commute N between
* 0 (+half) and OUT (-half), with interlocked gate-drive signals.
*
* The existing state machine always controls a positive rectified
* input, in the normalized coordinates below:
*
*  (+) : x_ctrl = x_phys
*  (-) : Vctrl = V(OUT)-Vphys; Ictrl = -Iphys
*       and gate requests H and L are exchanged for each pair.
*
* Physically signed ZVS threshold is AC_IZVS_PHYS (+10 A for
* I_ZVS=-10 A in the negative half), while the internal comparator
* retains the original -10 A normalized threshold.
*
* VREF sine source is NOT modified. AC_REF is a rectified INTERNAL
* comparator input only: negative half AC_REF = -V(VREF).
*
* HF gating is OFF whenever |V(L,N)| < AC_ZERO_V. During this interval
* the power FSM is reset to RESET_ALL_L using a single wildcard rule;
* its output requests are inhibited. The LF bridge remains external.
*====================================================================
.param AC_ENABLE=1
.param AC_BLANK_ENABLE=1
.param AC_ZERO_V=10

B_AC_NEG AC_NEG 0 V=if({AC_ENABLE}>0.5 & V(L,N)<0,1,0)
B_AC_POL AC_POL 0 V=if(V(AC_NEG)>0.5,-1,1)
B_AC_ZERO AC_ZERO 0 V=if({AC_BLANK_ENABLE}>0.5 & abs(V(L,N))<{AC_ZERO_V},1,0)
B_AC_ACTIVE AC_ACTIVE 0 V=if(V(AC_ZERO)>0.5,0,1)

* Bus-referenced complement. Assumes neutral is switched to OUT/0
* in synchronism with the mains polarity by the external LF bridge.
B_AC_VIN AC_VIN 0 V=if(V(AC_NEG)>0.5,V(OUT)-V(L),V(L))
B_AC_VCB AC_VCB 0 V=if(V(AC_NEG)>0.5,V(OUT)-V(LC),V(LC))
B_AC_VSWN AC_VSWN 0 V=if(V(AC_NEG)>0.5,V(OUT)-V(SWN),V(SWN))
B_AC_ILEG AC_ILEG 0 V=V(AC_POL)*V(ISENSE)
B_AC_REF AC_REF 0 V=V(AC_POL)*V(VREF)
B_AC_IZVS_PHYS AC_IZVS_PHYS 0 V=V(AC_POL)*V(I_ZVS)

* Diagnostics to check instantaneous rectification consistency:
*  V(AC_VIN) ~= abs(V(L,N)) when LF switches are fully conducting.
*  V(AC_VCB)-V(AC_VIN) is signed-normalized tracking error.
*  V(AC_VSWN) is physical SWN for positive and Vo-SWN for negative.



*====================================================================
* 133V OVERLAP EXPERIMENT - controlled 0/133 and 133/266 pairs
*
* Operates only near the first level boundary. The normal FSM is
* unchanged outside this mode. Overlap commutations may be hard-switched.
*
* OL_USE_VEQ = 0 : sense Vin (V(L)); 1 : sense Veq of the iTCM branch.
* OL_ENTRY_BAND is a half-width, centered on Vo/3.
* OL_REARM_BAND > OL_ENTRY_BAND prevents repeated triggering.
* OL_CYCLES selects MINIMUM cycles before conditional exit (1..200).
* OL_MIDTIME applies to 133V holding states.
* OL_MIN_TIME prevents a second command before previous dead time.
* OL_MAX_TIME bounds the current-threshold waits at 0V and 266V.
*====================================================================
.param OL_ENABLE=1
.param OL_USE_VEQ=1
.param OL_CENTER={Vo/3}
.param OL_ENTRY_BAND=6
.param OL_REARM_BAND=15
* Minimum number of full 0/133 + 133/266 overlap iterations.
* Explicit counter has capacity 200; raise with generated states if needed.
.param OL_CYCLES=80
* Safe exit (experimental, not validated by LTspice simulation):
.param OL_EXIT_BAND=18
.param OL_EXIT_HOLD=5u
.param OL_EXIT_SETTLE=120n
.param OL_ERR_MAX=12
.param OL_GRID_MARGIN=3
.param OL_CURRENT_MARGIN=2
.param OL_LEQ=(13.7u*2.7u)/(13.7u+2.7u)
.param OL_EXIT_TMAX={0.7*T_WD}
.param OL_MIDTIME=200n
.param OL_MIN_TIME=120n
.param OL_MAX_TIME=2u
.param OL_EDGE=8n
.param OL_TICK_DELAY=5n

*====================================================================
* SECOND-BOUNDARY OVERLAP: 266.67 V
*
* Complementary to the proven 133V controller. Near 2*Vo/3, cycle
* through 266 -> 133 -> 266 -> 400 -> 266, rotating among pairs.
*
* Both RISING and FALLING Vin are supported by different gated exits.
* The two overlap blocks have independent cycle counters/rearming.
* The common OL_LEQ / OL_EDGE values describe the same physical circuit
* and the same state-age timing for both boundaries.
* This new upper block has NOT been transient-validated in LTspice.
*====================================================================
.param OL2_ENABLE=1
.param OL2_USE_VEQ=1
.param OL2_CENTER={2*Vo/3}
.param OL2_ENTRY_BAND=6
.param OL2_REARM_BAND=15
.param OL2_CYCLES=80
.param OL2_EXIT_BAND=18
.param OL2_EXIT_HOLD=5u
.param OL2_EXIT_SETTLE=120n
.param OL2_ERR_MAX=12
.param OL2_GRID_MARGIN=3
.param OL2_CURRENT_MARGIN=2
.param OL2_EXIT_TMAX={0.7*T_WD}
.param OL2_MIDTIME=200n
.param OL2_MIN_TIME=120n
.param OL2_MAX_TIME=2u
.param OL2_TICK_DELAY=5n
.param OL2_SESSION_WARN=1m

* Equivalent voltage where the leg-current slope is zero:
* di_leg/dt = (1/Lg + 1/Lb)*(Veq - V(SWN)), ignoring Rser.
B_OL_VEQ OL_VEQ 0 V=(2.7*V(AC_VIN)+13.7*V(AC_VCB))/16.4
B_OL_MON OL_MON 0 V=if({OL_USE_VEQ}>0.5,V(OL_VEQ),V(AC_VIN))
B_OL_WINDOW OL_WINDOW 0 V=if({OL_ENABLE}>0.5 & V(AC_ACTIVE)>0.5 & V(AC_VIN)>0 & abs(V(OL_MON)-{OL_CENTER})<{OL_ENTRY_BAND},1,0)

* Exit requires a persistent voltage margin, not an instantaneous excursion.
* Both Veq and the input voltage must be on the SAME side of the boundary.
* The extra V(LC)-V(L) condition rejects large LC transients.
B_OL_SAFE_UP OL_SAFE_UP 0 V=if(V(AC_ACTIVE)>0.5 & {OL_ENABLE}>0.5 & V(OL_VEQ)>{OL_CENTER}+{OL_EXIT_BAND} & V(AC_VIN)>{OL_CENTER}+{OL_GRID_MARGIN} & abs(V(AC_VCB)-V(AC_VIN))<{OL_ERR_MAX},1,0)
B_OL_SAFE_DN OL_SAFE_DN 0 V=if(V(AC_ACTIVE)>0.5 & {OL_ENABLE}>0.5 & V(OL_VEQ)<{OL_CENTER}-{OL_EXIT_BAND} & V(AC_VIN)<{OL_CENTER}-{OL_GRID_MARGIN} & abs(V(AC_VCB)-V(AC_VIN))<{OL_ERR_MAX},1,0)
B_OL_SAFE_UP_AGE OL_SAFE_UP_AGE 0 V=idt(1,0,V(OL_SAFE_UP)<0.5)
B_OL_SAFE_DN_AGE OL_SAFE_DN_AGE 0 V=idt(1,0,V(OL_SAFE_DN)<0.5)
B_OL_COUNT_OK OL_COUNT_OK 0 V=if(V(OL_COUNT)>({OL_CYCLES}-0.5),1,0)

* Conservative instantaneous time-to-next-threshold estimates, in seconds.
* Divisors use the ACTUAL switching-node voltage, not the ideal 133V.
* Valid for the present local state and approximately constant voltages.
B_OL_TREF OL_TREF 0 V=max(0,(V(AC_REF)-V(AC_ILEG))*{OL_LEQ}/max(0.1,V(OL_VEQ)-V(AC_VSWN)))
B_OL_TZVS OL_TZVS 0 V=max(0,(V(AC_ILEG)-V(I_ZVS))*{OL_LEQ}/max(0.1,V(AC_VSWN)-V(OL_VEQ)))
B_OL_TREF_US OL_TREF_US 0 V=1e6*V(OL_TREF)
B_OL_TZVS_US OL_TZVS_US 0 V=1e6*V(OL_TZVS)

* Transfer UP only from OL_LO_**: the last 266->133 step leaves
* a low leg current. At 133 V with Veq > 133, current then rises
* towards the next REF threshold in the normal FSM.
* Transfer DOWN only from OL_HI_**: the last 0->133 step leaves
* a high leg current. At 133 V with Veq < 133, it falls towards ZVS.
* A full OL_EXIT_SETTLE dwell clears obsolete comparator event pulses.
B_OL_EXIT_UP OL_EXIT_UP 0 V=if(V(OL_COUNT_OK)>0.5 & V(OL_SAFE_UP_AGE)>={OL_EXIT_HOLD} & V(OL_AGE)>={OL_EXIT_SETTLE} & V(AC_ILEG)<V(AC_REF)-{OL_CURRENT_MARGIN} & V(OL_VEQ)>V(AC_VSWN) & V(OL_TREF)<{OL_EXIT_TMAX},1,0)
B_OL_EXIT_DN OL_EXIT_DN 0 V=if(V(OL_COUNT_OK)>0.5 & V(OL_SAFE_DN_AGE)>={OL_EXIT_HOLD} & V(OL_AGE)>={OL_EXIT_SETTLE} & V(AC_ILEG)>V(I_ZVS)+{OL_CURRENT_MARGIN} & V(AC_VSWN)>V(OL_VEQ) & V(OL_TZVS)<{OL_EXIT_TMAX},1,0)

* Diagnostic signals, not protective interlocks.
* OL_I_WARN is a debug alarm; check all inductor and device ratings separately.
.param OL_I_WARN=120
B_OL_I_ALARM OL_I_ALARM 0 V=if(abs(V(ISENSE))>{OL_I_WARN} | abs(I(Lg))>{OL_I_WARN} | abs(I(Lb))>{OL_I_WARN},1,0)


* Timer resets at every global power-FSM state change.
B_OL_CHANGE OL_CHANGE 0 V=if(abs(V(MACHINE_STATE)-delay(V(MACHINE_STATE),{OL_EDGE}))>0.5,1,0)
B_OL_AGE OL_AGE 0 V=idt(1,0,V(OL_CHANGE)>0.5)

B_OL_AGE_US OL_AGE_US 0 V=1e6*V(OL_AGE)

B_OL_ACTIVE OL_ACTIVE 0 V=if(V(MACHINE_STATE)>49.5 & V(MACHINE_STATE)<65.5,1,0)
B_OL_SESSION_AGE OL_SESSION_AGE 0 V=idt(1,0,V(OL_ACTIVE)<0.5)
B_OL_SESSION_US OL_SESSION_US 0 V=1e6*V(OL_SESSION_AGE)
* Monitor only: overlap lasting >1ms may be unsafe outside its voltage range.
.param OL_SESSION_WARN=1m
B_OL_LONG_ALARM OL_LONG_ALARM 0 V=if(V(OL_ACTIVE)>0.5 & V(OL_SESSION_AGE)>{OL_SESSION_WARN},1,0)


* Every return from 266 V to a 133 V LOW-band state completes
* one whole 0/133 -> 133/266 overlap pair.
B_OL_TICK OL_TICK 0 V=if((V(MACHINE_STATE)>49.5 & V(MACHINE_STATE)<52.5) & (delay(V(MACHINE_STATE),{OL_TICK_DELAY})>62.5 & delay(V(MACHINE_STATE),{OL_TICK_DELAY})<65.5),1,0)

* The counter is rearmed only AFTER leaving overlap and AFTER the
* monitored voltage has moved outside the wider reset band.
B_OL_REARM OL_REARM 0 V=if(V(MACHINE_STATE)<49.5 & V(OL_COUNT)>0.5 & abs(V(OL_MON)-{OL_CENTER})>{OL_REARM_BAND},1,0)


*====================================================================
* 266V LEVEL-BOUNDARY OVERLAP: WINDOW, EXIT AND DIAGNOSTICS
* The existing B_OL_AGE timer is global to power-FSM state changes.
* The upper boundary uses a separate OL2_COUNT machine and rearm logic.
*====================================================================
B_OL2_MON OL2_MON 0 V=if({OL2_USE_VEQ}>0.5,V(OL_VEQ),V(AC_VIN))
B_OL2_WINDOW OL2_WINDOW 0 V=if({OL2_ENABLE}>0.5 & V(AC_ACTIVE)>0.5 & V(AC_VIN)>0 & abs(V(OL2_MON)-{OL2_CENTER})<{OL2_ENTRY_BAND},1,0)

B_OL2_SAFE_UP OL2_SAFE_UP 0 V=if(V(AC_ACTIVE)>0.5 & {OL2_ENABLE}>0.5 & V(OL_VEQ)>{OL2_CENTER}+{OL2_EXIT_BAND} & V(AC_VIN)>{OL2_CENTER}+{OL2_GRID_MARGIN} & abs(V(AC_VCB)-V(AC_VIN))<{OL2_ERR_MAX},1,0)
B_OL2_SAFE_DN OL2_SAFE_DN 0 V=if(V(AC_ACTIVE)>0.5 & {OL2_ENABLE}>0.5 & V(OL_VEQ)<{OL2_CENTER}-{OL2_EXIT_BAND} & V(AC_VIN)<{OL2_CENTER}-{OL2_GRID_MARGIN} & abs(V(AC_VCB)-V(AC_VIN))<{OL2_ERR_MAX},1,0)
B_OL2_SAFE_UP_AGE OL2_SAFE_UP_AGE 0 V=idt(1,0,V(OL2_SAFE_UP)<0.5)
B_OL2_SAFE_DN_AGE OL2_SAFE_DN_AGE 0 V=idt(1,0,V(OL2_SAFE_DN)<0.5)
B_OL2_COUNT_OK OL2_COUNT_OK 0 V=if(V(OL2_COUNT)>({OL2_CYCLES}-0.5),1,0)

* Current threshold flight times use the same Leq as the 133V block.
* UP exit: from OL2_LO_* after 400->266, Ileg must rise to REF.
* DOWN exit: from OL2_HI_* after 133->266, Ileg must fall to ZVS.
* Denominator is clamped to avoid divide-by-zero in diagnostics.
B_OL2_TREF OL2_TREF 0 V=max(0,(V(AC_REF)-V(AC_ILEG))*{OL_LEQ}/max(0.1,V(OL_VEQ)-V(AC_VSWN)))
B_OL2_TZVS OL2_TZVS 0 V=max(0,(V(AC_ILEG)-V(I_ZVS))*{OL_LEQ}/max(0.1,V(AC_VSWN)-V(OL_VEQ)))
B_OL2_TREF_US OL2_TREF_US 0 V=1e6*V(OL2_TREF)
B_OL2_TZVS_US OL2_TZVS_US 0 V=1e6*V(OL2_TZVS)

B_OL2_EXIT_UP OL2_EXIT_UP 0 V=if(V(OL2_COUNT_OK)>0.5 & V(OL2_SAFE_UP_AGE)>={OL2_EXIT_HOLD} & V(OL_AGE)>={OL2_EXIT_SETTLE} & V(AC_ILEG)<V(AC_REF)-{OL2_CURRENT_MARGIN} & V(OL_VEQ)>V(AC_VSWN) & V(OL2_TREF)<{OL2_EXIT_TMAX},1,0)
B_OL2_EXIT_DN OL2_EXIT_DN 0 V=if(V(OL2_COUNT_OK)>0.5 & V(OL2_SAFE_DN_AGE)>={OL2_EXIT_HOLD} & V(OL_AGE)>={OL2_EXIT_SETTLE} & V(AC_ILEG)>V(I_ZVS)+{OL2_CURRENT_MARGIN} & V(AC_VSWN)>V(OL_VEQ) & V(OL2_TZVS)<{OL2_EXIT_TMAX},1,0)

B_OL2_ACTIVE OL2_ACTIVE 0 V=if(V(MACHINE_STATE)>69.5 & V(MACHINE_STATE)<85.5,1,0)
B_OL2_SESSION_AGE OL2_SESSION_AGE 0 V=idt(1,0,V(OL2_ACTIVE)<0.5)
B_OL2_SESSION_US OL2_SESSION_US 0 V=1e6*V(OL2_SESSION_AGE)
B_OL2_LONG_ALARM OL2_LONG_ALARM 0 V=if(V(OL2_ACTIVE)>0.5 & V(OL2_SESSION_AGE)>{OL2_SESSION_WARN},1,0)

* One cycle is counted after OL2_U (400V) -> OL2_LO (266V).
B_OL2_TICK OL2_TICK 0 V=if((V(MACHINE_STATE)>69.5 & V(MACHINE_STATE)<72.5) & (delay(V(MACHINE_STATE),{OL2_TICK_DELAY})>82.5 & delay(V(MACHINE_STATE),{OL2_TICK_DELAY})<85.5),1,0)
* Cannot rearm while the UPPER overlap FSM is active; reset its count
* once outside the 266.67V reset band, including in a lower overlap.
B_OL2_REARM OL2_REARM 0 V=if(V(OL2_ACTIVE)<0.5 & V(OL2_COUNT)>0.5 & abs(V(OL2_MON)-{OL2_CENTER})>{OL2_REARM_BAND},1,0)

*====================================================================
* CURRENT SENSE
*====================================================================

B_ISENSE ISENSE 0 V=V(CS_P,CS_N)/RSENSE


*====================================================================
* WATCHDOG (EXPERIMENTAL)
*====================================================================

B_WD_CHANGE WD_CHANGE 0 V=if(abs(V(MACHINE_STATE)-delay(V(MACHINE_STATE),{T_WD_EDGE}))>0.5,1,0)
B_WD_AGE WD_AGE 0 V=idt(1,0,(V(WD_CHANGE)>0.5 | V(AC_ACTIVE)<0.5))
B_WD_EXPIRED WD_EXPIRED 0 V=if({WD_ENABLE}>0.5 & V(WD_AGE)>={T_WD} & V(MACHINE_STATE)<20,1,0)

B_WD_REF WD_REF 0 V=if(V(WD_EXPIRED)>0.5 & (V(MACHINE_STATE)<0.5 | (V(MACHINE_STATE)>9.5 & V(MACHINE_STATE)<12.5) | (V(MACHINE_STATE)>3.5 & V(MACHINE_STATE)<9.5 & V(AC_ILEG)>=0)),1,0)
B_WD_ZVS WD_ZVS 0 V=if(V(WD_EXPIRED)>0.5 & ((V(MACHINE_STATE)>0.5 & V(MACHINE_STATE)<3.5) | (V(MACHINE_STATE)>3.5 & V(MACHINE_STATE)<9.5 & V(AC_ILEG)<0)),1,0)

* Display age in microseconds as V(WD_US), for convenient plotting.
B_WD_US WD_US 0 V=1e6*V(WD_AGE)

*====================================================================
* REF EVENT GENERATOR
*====================================================================

B_REF_CMP REF_CMP 0 V=if(V(AC_ILEG)>V(AC_REF),1,0)
B_REF_EVT REF_EVT 0 V=if(V(AC_ACTIVE)>0.5 & ((V(REF_CMP)>0.5&delay(V(REF_CMP),{T_EVENT})<0.5)|V(WD_REF)>0.5),1,0)


*====================================================================
* ZVS EVENT GENERATOR
*====================================================================

B_ZVS_CMP ZVS_CMP 0 V=if(V(AC_ILEG)<V(I_ZVS),1,0)
B_ZVS_EVT ZVS_EVT 0 V=if(V(AC_ACTIVE)>0.5 & ((V(ZVS_CMP)>0.5&delay(V(ZVS_CMP),{T_EVENT})<0.5)|V(WD_ZVS)>0.5),1,0)


*====================================================================
* STATE MACHINE
* all states are explicitly delcared to make the machine progresion reliable
*====================================================================

.machine 200p


*====================================================================
* PERFORM SWITCHING STATES
*====================================================================
*
* 0   RESET_ALL_L   = R3, phase 1 (reset)
*
* 0L FET conducting, 3 phases
*
* R0:  1 H1          = phase 1
*      2 H2          = phase 2
*      3 H3          = phase 3
*
* 1L FET conducting, 3 phases
*
* R1:  4 L1          = phase 1
*      5 L2          = phase 2
*      6 L3          = phase 3
*
* 2L FET conducting, 3 phases
*
* R2:  7 L12         = phase 1
*      8 L23         = phase 2
*      9 L31         = phase 3
*
* 3L FET conducting, 3 phases
*
* R3: 10 L123_P1     = phase 1
*     11 L123_P2     = phase 2
*     12 L123_P3     = phase 3
*
*====================================================================

.state RESET_ALL_L 0

.state H1 1
.state H2 2
.state H3 3

.state L1 4
.state L2 5
.state L3 6

.state L12 7
.state L23 8
.state L31 9

.state L123_P1 10
.state L123_P2 11
.state L123_P3 12



*====================================================================
* OVERLAP STATE DEFINITIONS
* OL_LO_12/23/31: 133 V, next command toward 0 V.
* OL_Z_1/2/3:     0 V, then current-threshold return to 133 V.
* OL_HI_12/23/31:133 V, next command toward 266 V.
* OL_U_12/23/31: 266 V, then current-threshold return to 133 V.
*====================================================================
.state OL_LO_12 50
.state OL_LO_23 51
.state OL_LO_31 52
.state OL_Z_1 53
.state OL_Z_2 54
.state OL_Z_3 55
.state OL_HI_12 60
.state OL_HI_23 61
.state OL_HI_31 62
.state OL_U_12 63
.state OL_U_23 64
.state OL_U_31 65


*====================================================================
* SECOND-BOUNDARY OVERLAP STATES (266.67 V CENTER)
* OL2_LO_1/2/3: 266V with one low FET; next command ->133V.
* OL2_Z_12/23/31: 133V with two low FETs; return ->266V.
* OL2_HI_1/2/3: 266V with one low FET; next command ->400V.
* OL2_U_1/2/3: 400V with no low FETs; return ->266V.
* 400V states have identical gates but distinct phase history.
*====================================================================
.state OL2_LO_1 70
.state OL2_LO_2 71
.state OL2_LO_3 72
.state OL2_Z_12 73
.state OL2_Z_23 74
.state OL2_Z_31 75
.state OL2_HI_1 80
.state OL2_HI_2 81
.state OL2_HI_3 82
.state OL2_U_1 83
.state OL2_U_2 84
.state OL2_U_3 85

*====================================================================
* WAIT STATES
*====================================================================
*
* 20  RESET      --REF--> L23
*
* 21  H1         --REF--> H2
* 22  H1         --ZVS--> L1
* 23  H2         --REF--> H3
* 24  H2         --ZVS--> L2
* 25  H3         --REF--> H1
* 26  H3         --ZVS--> L3
*
* 27  L1         --REF--> H2
* 28  L1         --ZVS--> L12
* 29  L2         --REF--> H3
* 30  L2         --ZVS--> L23
* 31  L3         --REF--> H1
* 32  L3         --ZVS--> L31
*
* 33  L12        --REF--> L2
* 34  L12        --ZVS--> L123_P1
* 35  L23        --REF--> L3
* 36  L23        --ZVS--> L123_P2
* 37  L31        --REF--> L1
* 38  L31        --ZVS--> L123_P3
*
* 39  L123_P1    --REF--> L23
* 40  L123_P2    --REF--> L31
* 41  L123_P3    --REF--> L12
*
*====================================================================

.state W_RESET_REF 20

.state W_H1_REF 21
.state W_H1_ZVS 22
.state W_H2_REF 23
.state W_H2_ZVS 24
.state W_H3_REF 25
.state W_H3_ZVS 26

.state W_L1_REF 27
.state W_L1_ZVS 28
.state W_L2_REF 29
.state W_L2_ZVS 30
.state W_L3_REF 31
.state W_L3_ZVS 32

.state W_L12_REF 33
.state W_L12_ZVS 34
.state W_L23_REF 35
.state W_L23_ZVS 36
.state W_L31_REF 37
.state W_L31_ZVS 38

.state W_L123_P1_REF 39
.state W_L123_P2_REF 40
.state W_L123_P3_REF 41

*====================================================================
* for all the successive states (an example for H1)

* if a REF event is reached another H-FET should be turned on
* if a ZVS event is reached another L_FET should be turned on

* 21  H1         --REF--> H2
* 22  H1         --ZVS--> L1

* a "sequencer" is created that stacks the FET to be turned on
* if a ZVS event is reached one H-FET is swapped with its L-FET counterpart
* if a REF event is reached one L-FET is swapped with its H-FET counterpart
* the sequencer proceeds "autoamtiaclly" with the events , doing so the 3 phases proceed.

* this ensures that if 2 successive REF or ZVS events are reached, the machine does not violate the swithing sequence, it goes from 1-L to 2-L to 3-L (and vice versa)regions automatically
* this is usefull during the level change (Vin>133V, Vin>266V) since the machine should transistion from 3-L(0<Vin<133V) to 2-L (133V<Vin<266V) 

* T_EVENT dictates the time duration of the transition state, after which, wait for antoher event

* event occured perfrom the transition
*	.rule H1 W_H1_REF V(REF_EVT)>0.5 	REF event reached H2 should be turned on
*	.rule H1 W_H1_ZVS V(ZVS_EVT)>0.5 	ZVS event reached L1 should be turned on
*
* transition already performed 
*	.rule W_H1_REF H2 V(REF_EVT)<0.5 	REF event reached send machine to new state H2
*	.rule W_H1_ZVS L1 V(ZVS_EVT)<0.5	ZVS event reached send machine to new state L1



*====================================================================
* FIRST-BOUNDARY OVERLAP (PRIORITY OVER ORDINARY REF/ZVS RULES)
*
* Each active overlap state is a real switch configuration. Only ONE
* complementary FET pair changes on each timed transition.
*
* Schematic cycle, starting at 133 V phase L12:
*  L12 (133) -> L123_P1 (0) -> L23 (133) -> L3 (266) -> L31 (133)
* This rotates through all 3 switch phases and repeats.
*
* The 133V states are deliberately forced after OL_MIDTIME:
*  - LO states go DOWN (133->0), regardless of measured current.
*  - HI states go UP   (133->266), regardless of measured current.
*  => ZVS is NOT guaranteed for these two controlled commutations.
*
* The 0V and 266V states use normalized CURRENT-LEVEL COMPARISONS instead of
* edge-triggered REF_EVT/ZVS_EVT, plus a maximum dwell timeout.
*====================================================================

* Zero-crossing recovery: single wildcard rule; no .state definitions
* or normal switching sequences are altered. The rule is only enabled
* if the current state is NOT RESET_ALL_L.
.rule * RESET_ALL_L V(AC_ACTIVE)<0.5 & V(MACHINE_STATE)>0.5

* Entry: no gate change, since OL_LO_* matches the ordinary L** state.
.rule L12 OL_LO_12 V(OL_WINDOW)>0.5 & V(OL_COUNT)<0.5
.rule L23 OL_LO_23 V(OL_WINDOW)>0.5 & V(OL_COUNT)<0.5
.rule L31 OL_LO_31 V(OL_WINDOW)>0.5 & V(OL_COUNT)<0.5

* Handover at identical gate pattern, AFTER minimum cycles and safety guards.
* For rising Vin: LO states (266->133; low current) -> normal L**.
.rule OL_LO_12 L12 V(OL_EXIT_UP)>0.5
.rule OL_LO_23 L23 V(OL_EXIT_UP)>0.5
.rule OL_LO_31 L31 V(OL_EXIT_UP)>0.5
* For falling Vin: HI states (0->133; high current) -> normal L**.
.rule OL_HI_12 L12 V(OL_EXIT_DN)>0.5
.rule OL_HI_23 L23 V(OL_EXIT_DN)>0.5
.rule OL_HI_31 L31 V(OL_EXIT_DN)>0.5

* The controlled 133V -> 0V commutations (not necessarily ZVS).
.rule OL_LO_12 OL_Z_1 V(OL_AGE)>={OL_MIDTIME}
.rule OL_LO_23 OL_Z_2 V(OL_AGE)>={OL_MIDTIME}
.rule OL_LO_31 OL_Z_3 V(OL_AGE)>={OL_MIDTIME}

* 0V -> 133V: use upper current threshold, subject to minimum dwell.
* Maximum dwell fallback prevents hanging if REF cannot be attained.
.rule OL_Z_1 OL_HI_23 V(OL_AGE)>={OL_MIN_TIME} & (V(AC_ILEG)>=V(AC_REF) | V(OL_AGE)>={OL_MAX_TIME})
.rule OL_Z_2 OL_HI_31 V(OL_AGE)>={OL_MIN_TIME} & (V(AC_ILEG)>=V(AC_REF) | V(OL_AGE)>={OL_MAX_TIME})
.rule OL_Z_3 OL_HI_12 V(OL_AGE)>={OL_MIN_TIME} & (V(AC_ILEG)>=V(AC_REF) | V(OL_AGE)>={OL_MAX_TIME})

* The controlled 133V -> 266V commutations (not necessarily ZVS).
.rule OL_HI_12 OL_U_12 V(OL_AGE)>={OL_MIDTIME}
.rule OL_HI_23 OL_U_23 V(OL_AGE)>={OL_MIDTIME}
.rule OL_HI_31 OL_U_31 V(OL_AGE)>={OL_MIDTIME}

* 266V -> 133V: use lower current threshold with maximum dwell.
* This transition increments the overlap-cycle counter (OL_TICK).
.rule OL_U_12 OL_LO_23 V(OL_AGE)>={OL_MIN_TIME} & (V(AC_ILEG)<=V(I_ZVS) | V(OL_AGE)>={OL_MAX_TIME})
.rule OL_U_23 OL_LO_31 V(OL_AGE)>={OL_MIN_TIME} & (V(AC_ILEG)<=V(I_ZVS) | V(OL_AGE)>={OL_MAX_TIME})
.rule OL_U_31 OL_LO_12 V(OL_AGE)>={OL_MIN_TIME} & (V(AC_ILEG)<=V(I_ZVS) | V(OL_AGE)>={OL_MAX_TIME})


*====================================================================
* SECOND-BOUNDARY OVERLAP: 133V/266V + 266V/400V
*
* Gate-by-gate phase rotation:
*   L1(266)->L12(133)->L2(266)->ALL_H(400)->L3(266)
*   L3(266)->L31(133)->L1(266)->ALL_H(400)->L2(266)
*   L2(266)->L23(133)->L3(266)->ALL_H(400)->L1(266)
*
* The 266V midpoint state is forced after OL2_MIDTIME.
* 133V waits for REF (or OL2_MAX_TIME), 400V waits for ZVS.
* Handover states are electrically identical to L1/L2/L3.
*====================================================================

* Enter upper overlap from normal 266V states without gate change.
.rule L1 OL2_LO_1 V(OL2_WINDOW)>0.5 & V(OL2_COUNT)<0.5
.rule L2 OL2_LO_2 V(OL2_WINDOW)>0.5 & V(OL2_COUNT)<0.5
.rule L3 OL2_LO_3 V(OL2_WINDOW)>0.5 & V(OL2_COUNT)<0.5

* Rising Veq: use LOW-current 400->266 state so REF is reachable.
.rule OL2_LO_1 L1 V(OL2_EXIT_UP)>0.5
.rule OL2_LO_2 L2 V(OL2_EXIT_UP)>0.5
.rule OL2_LO_3 L3 V(OL2_EXIT_UP)>0.5

* Falling Veq: use HIGH-current 133->266 state so ZVS is reachable.
.rule OL2_HI_1 L1 V(OL2_EXIT_DN)>0.5
.rule OL2_HI_2 L2 V(OL2_EXIT_DN)>0.5
.rule OL2_HI_3 L3 V(OL2_EXIT_DN)>0.5

* Force 266V ->133V after midpoint dwell.
.rule OL2_LO_1 OL2_Z_12 V(OL_AGE)>={OL2_MIDTIME}
.rule OL2_LO_2 OL2_Z_23 V(OL_AGE)>={OL2_MIDTIME}
.rule OL2_LO_3 OL2_Z_31 V(OL_AGE)>={OL2_MIDTIME}

* 133V ->266V when REF current is reached (or timeout).
.rule OL2_Z_12 OL2_HI_2 V(OL_AGE)>={OL2_MIN_TIME} & (V(AC_ILEG)>=V(AC_REF) | V(OL_AGE)>={OL2_MAX_TIME})
.rule OL2_Z_23 OL2_HI_3 V(OL_AGE)>={OL2_MIN_TIME} & (V(AC_ILEG)>=V(AC_REF) | V(OL_AGE)>={OL2_MAX_TIME})
.rule OL2_Z_31 OL2_HI_1 V(OL_AGE)>={OL2_MIN_TIME} & (V(AC_ILEG)>=V(AC_REF) | V(OL_AGE)>={OL2_MAX_TIME})

* Force 266V ->400V after midpoint dwell.
.rule OL2_HI_1 OL2_U_1 V(OL_AGE)>={OL2_MIDTIME}
.rule OL2_HI_2 OL2_U_2 V(OL_AGE)>={OL2_MIDTIME}
.rule OL2_HI_3 OL2_U_3 V(OL_AGE)>={OL2_MIDTIME}

* 400V ->266V when ZVS current is reached (or timeout).
* These 3 transitions generate OL2_TICK increments.
.rule OL2_U_1 OL2_LO_2 V(OL_AGE)>={OL2_MIN_TIME} & (V(AC_ILEG)<=V(I_ZVS) | V(OL_AGE)>={OL2_MAX_TIME})
.rule OL2_U_2 OL2_LO_3 V(OL_AGE)>={OL2_MIN_TIME} & (V(AC_ILEG)<=V(I_ZVS) | V(OL_AGE)>={OL2_MAX_TIME})
.rule OL2_U_3 OL2_LO_1 V(OL_AGE)>={OL2_MIN_TIME} & (V(AC_ILEG)<=V(I_ZVS) | V(OL_AGE)>={OL2_MAX_TIME})

*====================================================================
* RESET
*====================================================================

.rule RESET_ALL_L W_RESET_REF V(REF_EVT)>0.5
.rule W_RESET_REF L23 V(REF_EVT)<0.5

*====================================================================
* R0 : 0 L-FET ON
*====================================================================

*------------------------------
* H1 : phase 1
*------------------------------

.rule H1 W_H1_REF V(REF_EVT)>0.5
.rule H1 W_H1_ZVS V(ZVS_EVT)>0.5
.rule W_H1_REF H2 V(REF_EVT)<0.5
.rule W_H1_ZVS L1 V(ZVS_EVT)<0.5


*------------------------------
* H2 : phase 2
*------------------------------

.rule H2 W_H2_REF V(REF_EVT)>0.5
.rule H2 W_H2_ZVS V(ZVS_EVT)>0.5
.rule W_H2_REF H3 V(REF_EVT)<0.5
.rule W_H2_ZVS L2 V(ZVS_EVT)<0.5


*------------------------------
* H3 : phase 3
*------------------------------

.rule H3 W_H3_REF V(REF_EVT)>0.5
.rule H3 W_H3_ZVS V(ZVS_EVT)>0.5
.rule W_H3_REF H1 V(REF_EVT)<0.5
.rule W_H3_ZVS L3 V(ZVS_EVT)<0.5


*====================================================================
* R1 : 1 L-FET ON
*====================================================================

*------------------------------
* L1 : R1, phase 1
*------------------------------

.rule L1 W_L1_REF V(REF_EVT)>0.5
.rule L1 W_L1_ZVS V(ZVS_EVT)>0.5
.rule W_L1_REF H2 V(REF_EVT)<0.5
.rule W_L1_ZVS L12 V(ZVS_EVT)<0.5


*------------------------------
* L2 : R1, phase 2
*------------------------------

.rule L2 W_L2_REF V(REF_EVT)>0.5
.rule L2 W_L2_ZVS V(ZVS_EVT)>0.5
.rule W_L2_REF H3 V(REF_EVT)<0.5
.rule W_L2_ZVS L23 V(ZVS_EVT)<0.5


*------------------------------
* L3 : R1, phase 3
*------------------------------

.rule L3 W_L3_REF V(REF_EVT)>0.5
.rule L3 W_L3_ZVS V(ZVS_EVT)>0.5
.rule W_L3_REF H1 V(REF_EVT)<0.5
.rule W_L3_ZVS L31 V(ZVS_EVT)<0.5


*====================================================================
* R2 : 2 L-FET ON
*====================================================================

*------------------------------
* L12 : R2, phase 1
*------------------------------

.rule L12 W_L12_REF V(REF_EVT)>0.5
.rule L12 W_L12_ZVS V(ZVS_EVT)>0.5
.rule W_L12_REF L2 V(REF_EVT)<0.5
.rule W_L12_ZVS L123_P1 V(ZVS_EVT)<0.5


*------------------------------
* L23 : R2, phase 2
*------------------------------

.rule L23 W_L23_REF V(REF_EVT)>0.5
.rule L23 W_L23_ZVS V(ZVS_EVT)>0.5
.rule W_L23_REF L3 V(REF_EVT)<0.5
.rule W_L23_ZVS L123_P2 V(ZVS_EVT)<0.5


*------------------------------
* L31 : R2, phase 3
*------------------------------

.rule L31 W_L31_REF V(REF_EVT)>0.5
.rule L31 W_L31_ZVS V(ZVS_EVT)>0.5
.rule W_L31_REF L1 V(REF_EVT)<0.5
.rule W_L31_ZVS L123_P3 V(ZVS_EVT)<0.5


*====================================================================
* R3 : 3 L-FETs ON
*====================================================================

*------------------------------
* L123_P1 : R3, phase 1
*------------------------------

.rule L123_P1 W_L123_P1_REF V(REF_EVT)>0.5
.rule W_L123_P1_REF L23 V(REF_EVT)<0.5


*------------------------------
* L123_P2 : R3, phase 2
*------------------------------

.rule L123_P2 W_L123_P2_REF V(REF_EVT)>0.5
.rule W_L123_P2_REF L31 V(REF_EVT)<0.5


*------------------------------
* L123_P3 : R3, phase 3
*------------------------------

.rule L123_P3 W_L123_P3_REF V(REF_EVT)>0.5
.rule W_L123_P3_REF L12 V(REF_EVT)<0.5


*====================================================================
* OUTPUT DECODER
*====================================================================

*------------------------------
* 1L
*------------------------------

.output (REQ1L) state==0|state==4|state==7|state==9|state==10|state==11|state==12|state==22|state==28|state==32|state==34|state==36|state==37|state==38|state==40|state==41|state==50|state==52|state==53|state==54|state==55|state==60|state==62|state==65|state==70|state==73|state==75|state==80

*------------------------------
* 1H
*------------------------------

.output (REQ1H) state==1|state==2|state==3|state==5|state==6|state==8|state==20|state==21|state==23|state==24|state==25|state==26|state==27|state==29|state==30|state==31|state==33|state==35|state==39|state==51|state==61|state==63|state==64|state==71|state==72|state==74|state==81|state==82|state==83|state==84|state==85


*------------------------------
* 2L
*------------------------------

.output (REQ2L) state==0|state==5|state==7|state==8|state==10|state==11|state==12|state==20|state==24|state==28|state==30|state==33|state==34|state==36|state==38|state==39|state==41|state==50|state==51|state==53|state==54|state==55|state==60|state==61|state==63|state==71|state==73|state==74|state==81


*------------------------------
* 2H
*------------------------------

.output (REQ2H) state==1|state==2|state==3|state==4|state==6|state==9|state==21|state==22|state==23|state==25|state==26|state==27|state==29|state==31|state==32|state==35|state==37|state==40|state==52|state==62|state==64|state==65|state==70|state==72|state==75|state==80|state==82|state==83|state==84|state==85


*------------------------------
* 3L
*------------------------------

.output (REQ3L) state==0|state==6|state==8|state==9|state==10|state==11|state==12|state==20|state==26|state==30|state==32|state==34|state==35|state==36|state==38|state==39|state==40|state==51|state==52|state==53|state==54|state==55|state==61|state==62|state==64|state==72|state==74|state==75|state==82


*------------------------------
* 3H
*------------------------------

.output (REQ3H) state==1|state==2|state==3|state==4|state==5|state==7|state==21|state==22|state==23|state==24|state==25|state==27|state==28|state==29|state==31|state==33|state==37|state==41|state==50|state==60|state==63|state==65|state==70|state==71|state==73|state==80|state==81|state==83|state==84|state==85


*====================================================================
* MACHINE STATE READOUT (1mA output)
*====================================================================

.output (MACHINE_STATE) state

.endmach

*====================================================================
* EXACT OVERLAP-PAIR COUNTER (SEPARATE .machine)
* Capacity 200; .param OL_CYCLES specifies MINIMUM cycles to exit.
* A WAIT state records each rising OL_TICK; ARM waits for OL_TICK low.
* Counter saturates at 200 if exit conditions remain unsafe.
* The wildcard RESET clears it only after leaving overlap and
* after the monitored voltage is outside OL_REARM_BAND.
*====================================================================
.machine 200p
.state OL_C0_ARM 0
.state OL_C1_WAIT 1
.state OL_C1_ARM 1
.state OL_C2_WAIT 2
.state OL_C2_ARM 2
.state OL_C3_WAIT 3
.state OL_C3_ARM 3
.state OL_C4_WAIT 4
.state OL_C4_ARM 4
.state OL_C5_WAIT 5
.state OL_C5_ARM 5
.state OL_C6_WAIT 6
.state OL_C6_ARM 6
.state OL_C7_WAIT 7
.state OL_C7_ARM 7
.state OL_C8_WAIT 8
.state OL_C8_ARM 8
.state OL_C9_WAIT 9
.state OL_C9_ARM 9
.state OL_C10_WAIT 10
.state OL_C10_ARM 10
.state OL_C11_WAIT 11
.state OL_C11_ARM 11
.state OL_C12_WAIT 12
.state OL_C12_ARM 12
.state OL_C13_WAIT 13
.state OL_C13_ARM 13
.state OL_C14_WAIT 14
.state OL_C14_ARM 14
.state OL_C15_WAIT 15
.state OL_C15_ARM 15
.state OL_C16_WAIT 16
.state OL_C16_ARM 16
.state OL_C17_WAIT 17
.state OL_C17_ARM 17
.state OL_C18_WAIT 18
.state OL_C18_ARM 18
.state OL_C19_WAIT 19
.state OL_C19_ARM 19
.state OL_C20_WAIT 20
.state OL_C20_ARM 20
.state OL_C21_WAIT 21
.state OL_C21_ARM 21
.state OL_C22_WAIT 22
.state OL_C22_ARM 22
.state OL_C23_WAIT 23
.state OL_C23_ARM 23
.state OL_C24_WAIT 24
.state OL_C24_ARM 24
.state OL_C25_WAIT 25
.state OL_C25_ARM 25
.state OL_C26_WAIT 26
.state OL_C26_ARM 26
.state OL_C27_WAIT 27
.state OL_C27_ARM 27
.state OL_C28_WAIT 28
.state OL_C28_ARM 28
.state OL_C29_WAIT 29
.state OL_C29_ARM 29
.state OL_C30_WAIT 30
.state OL_C30_ARM 30
.state OL_C31_WAIT 31
.state OL_C31_ARM 31
.state OL_C32_WAIT 32
.state OL_C32_ARM 32
.state OL_C33_WAIT 33
.state OL_C33_ARM 33
.state OL_C34_WAIT 34
.state OL_C34_ARM 34
.state OL_C35_WAIT 35
.state OL_C35_ARM 35
.state OL_C36_WAIT 36
.state OL_C36_ARM 36
.state OL_C37_WAIT 37
.state OL_C37_ARM 37
.state OL_C38_WAIT 38
.state OL_C38_ARM 38
.state OL_C39_WAIT 39
.state OL_C39_ARM 39
.state OL_C40_WAIT 40
.state OL_C40_ARM 40
.state OL_C41_WAIT 41
.state OL_C41_ARM 41
.state OL_C42_WAIT 42
.state OL_C42_ARM 42
.state OL_C43_WAIT 43
.state OL_C43_ARM 43
.state OL_C44_WAIT 44
.state OL_C44_ARM 44
.state OL_C45_WAIT 45
.state OL_C45_ARM 45
.state OL_C46_WAIT 46
.state OL_C46_ARM 46
.state OL_C47_WAIT 47
.state OL_C47_ARM 47
.state OL_C48_WAIT 48
.state OL_C48_ARM 48
.state OL_C49_WAIT 49
.state OL_C49_ARM 49
.state OL_C50_WAIT 50
.state OL_C50_ARM 50
.state OL_C51_WAIT 51
.state OL_C51_ARM 51
.state OL_C52_WAIT 52
.state OL_C52_ARM 52
.state OL_C53_WAIT 53
.state OL_C53_ARM 53
.state OL_C54_WAIT 54
.state OL_C54_ARM 54
.state OL_C55_WAIT 55
.state OL_C55_ARM 55
.state OL_C56_WAIT 56
.state OL_C56_ARM 56
.state OL_C57_WAIT 57
.state OL_C57_ARM 57
.state OL_C58_WAIT 58
.state OL_C58_ARM 58
.state OL_C59_WAIT 59
.state OL_C59_ARM 59
.state OL_C60_WAIT 60
.state OL_C60_ARM 60
.state OL_C61_WAIT 61
.state OL_C61_ARM 61
.state OL_C62_WAIT 62
.state OL_C62_ARM 62
.state OL_C63_WAIT 63
.state OL_C63_ARM 63
.state OL_C64_WAIT 64
.state OL_C64_ARM 64
.state OL_C65_WAIT 65
.state OL_C65_ARM 65
.state OL_C66_WAIT 66
.state OL_C66_ARM 66
.state OL_C67_WAIT 67
.state OL_C67_ARM 67
.state OL_C68_WAIT 68
.state OL_C68_ARM 68
.state OL_C69_WAIT 69
.state OL_C69_ARM 69
.state OL_C70_WAIT 70
.state OL_C70_ARM 70
.state OL_C71_WAIT 71
.state OL_C71_ARM 71
.state OL_C72_WAIT 72
.state OL_C72_ARM 72
.state OL_C73_WAIT 73
.state OL_C73_ARM 73
.state OL_C74_WAIT 74
.state OL_C74_ARM 74
.state OL_C75_WAIT 75
.state OL_C75_ARM 75
.state OL_C76_WAIT 76
.state OL_C76_ARM 76
.state OL_C77_WAIT 77
.state OL_C77_ARM 77
.state OL_C78_WAIT 78
.state OL_C78_ARM 78
.state OL_C79_WAIT 79
.state OL_C79_ARM 79
.state OL_C80_WAIT 80
.state OL_C80_ARM 80
.state OL_C81_WAIT 81
.state OL_C81_ARM 81
.state OL_C82_WAIT 82
.state OL_C82_ARM 82
.state OL_C83_WAIT 83
.state OL_C83_ARM 83
.state OL_C84_WAIT 84
.state OL_C84_ARM 84
.state OL_C85_WAIT 85
.state OL_C85_ARM 85
.state OL_C86_WAIT 86
.state OL_C86_ARM 86
.state OL_C87_WAIT 87
.state OL_C87_ARM 87
.state OL_C88_WAIT 88
.state OL_C88_ARM 88
.state OL_C89_WAIT 89
.state OL_C89_ARM 89
.state OL_C90_WAIT 90
.state OL_C90_ARM 90
.state OL_C91_WAIT 91
.state OL_C91_ARM 91
.state OL_C92_WAIT 92
.state OL_C92_ARM 92
.state OL_C93_WAIT 93
.state OL_C93_ARM 93
.state OL_C94_WAIT 94
.state OL_C94_ARM 94
.state OL_C95_WAIT 95
.state OL_C95_ARM 95
.state OL_C96_WAIT 96
.state OL_C96_ARM 96
.state OL_C97_WAIT 97
.state OL_C97_ARM 97
.state OL_C98_WAIT 98
.state OL_C98_ARM 98
.state OL_C99_WAIT 99
.state OL_C99_ARM 99
.state OL_C100_WAIT 100
.state OL_C100_ARM 100
.state OL_C101_WAIT 101
.state OL_C101_ARM 101
.state OL_C102_WAIT 102
.state OL_C102_ARM 102
.state OL_C103_WAIT 103
.state OL_C103_ARM 103
.state OL_C104_WAIT 104
.state OL_C104_ARM 104
.state OL_C105_WAIT 105
.state OL_C105_ARM 105
.state OL_C106_WAIT 106
.state OL_C106_ARM 106
.state OL_C107_WAIT 107
.state OL_C107_ARM 107
.state OL_C108_WAIT 108
.state OL_C108_ARM 108
.state OL_C109_WAIT 109
.state OL_C109_ARM 109
.state OL_C110_WAIT 110
.state OL_C110_ARM 110
.state OL_C111_WAIT 111
.state OL_C111_ARM 111
.state OL_C112_WAIT 112
.state OL_C112_ARM 112
.state OL_C113_WAIT 113
.state OL_C113_ARM 113
.state OL_C114_WAIT 114
.state OL_C114_ARM 114
.state OL_C115_WAIT 115
.state OL_C115_ARM 115
.state OL_C116_WAIT 116
.state OL_C116_ARM 116
.state OL_C117_WAIT 117
.state OL_C117_ARM 117
.state OL_C118_WAIT 118
.state OL_C118_ARM 118
.state OL_C119_WAIT 119
.state OL_C119_ARM 119
.state OL_C120_WAIT 120
.state OL_C120_ARM 120
.state OL_C121_WAIT 121
.state OL_C121_ARM 121
.state OL_C122_WAIT 122
.state OL_C122_ARM 122
.state OL_C123_WAIT 123
.state OL_C123_ARM 123
.state OL_C124_WAIT 124
.state OL_C124_ARM 124
.state OL_C125_WAIT 125
.state OL_C125_ARM 125
.state OL_C126_WAIT 126
.state OL_C126_ARM 126
.state OL_C127_WAIT 127
.state OL_C127_ARM 127
.state OL_C128_WAIT 128
.state OL_C128_ARM 128
.state OL_C129_WAIT 129
.state OL_C129_ARM 129
.state OL_C130_WAIT 130
.state OL_C130_ARM 130
.state OL_C131_WAIT 131
.state OL_C131_ARM 131
.state OL_C132_WAIT 132
.state OL_C132_ARM 132
.state OL_C133_WAIT 133
.state OL_C133_ARM 133
.state OL_C134_WAIT 134
.state OL_C134_ARM 134
.state OL_C135_WAIT 135
.state OL_C135_ARM 135
.state OL_C136_WAIT 136
.state OL_C136_ARM 136
.state OL_C137_WAIT 137
.state OL_C137_ARM 137
.state OL_C138_WAIT 138
.state OL_C138_ARM 138
.state OL_C139_WAIT 139
.state OL_C139_ARM 139
.state OL_C140_WAIT 140
.state OL_C140_ARM 140
.state OL_C141_WAIT 141
.state OL_C141_ARM 141
.state OL_C142_WAIT 142
.state OL_C142_ARM 142
.state OL_C143_WAIT 143
.state OL_C143_ARM 143
.state OL_C144_WAIT 144
.state OL_C144_ARM 144
.state OL_C145_WAIT 145
.state OL_C145_ARM 145
.state OL_C146_WAIT 146
.state OL_C146_ARM 146
.state OL_C147_WAIT 147
.state OL_C147_ARM 147
.state OL_C148_WAIT 148
.state OL_C148_ARM 148
.state OL_C149_WAIT 149
.state OL_C149_ARM 149
.state OL_C150_WAIT 150
.state OL_C150_ARM 150
.state OL_C151_WAIT 151
.state OL_C151_ARM 151
.state OL_C152_WAIT 152
.state OL_C152_ARM 152
.state OL_C153_WAIT 153
.state OL_C153_ARM 153
.state OL_C154_WAIT 154
.state OL_C154_ARM 154
.state OL_C155_WAIT 155
.state OL_C155_ARM 155
.state OL_C156_WAIT 156
.state OL_C156_ARM 156
.state OL_C157_WAIT 157
.state OL_C157_ARM 157
.state OL_C158_WAIT 158
.state OL_C158_ARM 158
.state OL_C159_WAIT 159
.state OL_C159_ARM 159
.state OL_C160_WAIT 160
.state OL_C160_ARM 160
.state OL_C161_WAIT 161
.state OL_C161_ARM 161
.state OL_C162_WAIT 162
.state OL_C162_ARM 162
.state OL_C163_WAIT 163
.state OL_C163_ARM 163
.state OL_C164_WAIT 164
.state OL_C164_ARM 164
.state OL_C165_WAIT 165
.state OL_C165_ARM 165
.state OL_C166_WAIT 166
.state OL_C166_ARM 166
.state OL_C167_WAIT 167
.state OL_C167_ARM 167
.state OL_C168_WAIT 168
.state OL_C168_ARM 168
.state OL_C169_WAIT 169
.state OL_C169_ARM 169
.state OL_C170_WAIT 170
.state OL_C170_ARM 170
.state OL_C171_WAIT 171
.state OL_C171_ARM 171
.state OL_C172_WAIT 172
.state OL_C172_ARM 172
.state OL_C173_WAIT 173
.state OL_C173_ARM 173
.state OL_C174_WAIT 174
.state OL_C174_ARM 174
.state OL_C175_WAIT 175
.state OL_C175_ARM 175
.state OL_C176_WAIT 176
.state OL_C176_ARM 176
.state OL_C177_WAIT 177
.state OL_C177_ARM 177
.state OL_C178_WAIT 178
.state OL_C178_ARM 178
.state OL_C179_WAIT 179
.state OL_C179_ARM 179
.state OL_C180_WAIT 180
.state OL_C180_ARM 180
.state OL_C181_WAIT 181
.state OL_C181_ARM 181
.state OL_C182_WAIT 182
.state OL_C182_ARM 182
.state OL_C183_WAIT 183
.state OL_C183_ARM 183
.state OL_C184_WAIT 184
.state OL_C184_ARM 184
.state OL_C185_WAIT 185
.state OL_C185_ARM 185
.state OL_C186_WAIT 186
.state OL_C186_ARM 186
.state OL_C187_WAIT 187
.state OL_C187_ARM 187
.state OL_C188_WAIT 188
.state OL_C188_ARM 188
.state OL_C189_WAIT 189
.state OL_C189_ARM 189
.state OL_C190_WAIT 190
.state OL_C190_ARM 190
.state OL_C191_WAIT 191
.state OL_C191_ARM 191
.state OL_C192_WAIT 192
.state OL_C192_ARM 192
.state OL_C193_WAIT 193
.state OL_C193_ARM 193
.state OL_C194_WAIT 194
.state OL_C194_ARM 194
.state OL_C195_WAIT 195
.state OL_C195_ARM 195
.state OL_C196_WAIT 196
.state OL_C196_ARM 196
.state OL_C197_WAIT 197
.state OL_C197_ARM 197
.state OL_C198_WAIT 198
.state OL_C198_ARM 198
.state OL_C199_WAIT 199
.state OL_C199_ARM 199
.state OL_C200_WAIT 200
.state OL_C200_ARM 200

.rule * OL_C0_ARM V(OL_REARM)>0.5
.rule OL_C0_ARM OL_C1_WAIT V(OL_TICK)>0.5
.rule OL_C1_WAIT OL_C1_ARM V(OL_TICK)<0.5
.rule OL_C1_ARM OL_C2_WAIT V(OL_TICK)>0.5
.rule OL_C2_WAIT OL_C2_ARM V(OL_TICK)<0.5
.rule OL_C2_ARM OL_C3_WAIT V(OL_TICK)>0.5
.rule OL_C3_WAIT OL_C3_ARM V(OL_TICK)<0.5
.rule OL_C3_ARM OL_C4_WAIT V(OL_TICK)>0.5
.rule OL_C4_WAIT OL_C4_ARM V(OL_TICK)<0.5
.rule OL_C4_ARM OL_C5_WAIT V(OL_TICK)>0.5
.rule OL_C5_WAIT OL_C5_ARM V(OL_TICK)<0.5
.rule OL_C5_ARM OL_C6_WAIT V(OL_TICK)>0.5
.rule OL_C6_WAIT OL_C6_ARM V(OL_TICK)<0.5
.rule OL_C6_ARM OL_C7_WAIT V(OL_TICK)>0.5
.rule OL_C7_WAIT OL_C7_ARM V(OL_TICK)<0.5
.rule OL_C7_ARM OL_C8_WAIT V(OL_TICK)>0.5
.rule OL_C8_WAIT OL_C8_ARM V(OL_TICK)<0.5
.rule OL_C8_ARM OL_C9_WAIT V(OL_TICK)>0.5
.rule OL_C9_WAIT OL_C9_ARM V(OL_TICK)<0.5
.rule OL_C9_ARM OL_C10_WAIT V(OL_TICK)>0.5
.rule OL_C10_WAIT OL_C10_ARM V(OL_TICK)<0.5
.rule OL_C10_ARM OL_C11_WAIT V(OL_TICK)>0.5
.rule OL_C11_WAIT OL_C11_ARM V(OL_TICK)<0.5
.rule OL_C11_ARM OL_C12_WAIT V(OL_TICK)>0.5
.rule OL_C12_WAIT OL_C12_ARM V(OL_TICK)<0.5
.rule OL_C12_ARM OL_C13_WAIT V(OL_TICK)>0.5
.rule OL_C13_WAIT OL_C13_ARM V(OL_TICK)<0.5
.rule OL_C13_ARM OL_C14_WAIT V(OL_TICK)>0.5
.rule OL_C14_WAIT OL_C14_ARM V(OL_TICK)<0.5
.rule OL_C14_ARM OL_C15_WAIT V(OL_TICK)>0.5
.rule OL_C15_WAIT OL_C15_ARM V(OL_TICK)<0.5
.rule OL_C15_ARM OL_C16_WAIT V(OL_TICK)>0.5
.rule OL_C16_WAIT OL_C16_ARM V(OL_TICK)<0.5
.rule OL_C16_ARM OL_C17_WAIT V(OL_TICK)>0.5
.rule OL_C17_WAIT OL_C17_ARM V(OL_TICK)<0.5
.rule OL_C17_ARM OL_C18_WAIT V(OL_TICK)>0.5
.rule OL_C18_WAIT OL_C18_ARM V(OL_TICK)<0.5
.rule OL_C18_ARM OL_C19_WAIT V(OL_TICK)>0.5
.rule OL_C19_WAIT OL_C19_ARM V(OL_TICK)<0.5
.rule OL_C19_ARM OL_C20_WAIT V(OL_TICK)>0.5
.rule OL_C20_WAIT OL_C20_ARM V(OL_TICK)<0.5
.rule OL_C20_ARM OL_C21_WAIT V(OL_TICK)>0.5
.rule OL_C21_WAIT OL_C21_ARM V(OL_TICK)<0.5
.rule OL_C21_ARM OL_C22_WAIT V(OL_TICK)>0.5
.rule OL_C22_WAIT OL_C22_ARM V(OL_TICK)<0.5
.rule OL_C22_ARM OL_C23_WAIT V(OL_TICK)>0.5
.rule OL_C23_WAIT OL_C23_ARM V(OL_TICK)<0.5
.rule OL_C23_ARM OL_C24_WAIT V(OL_TICK)>0.5
.rule OL_C24_WAIT OL_C24_ARM V(OL_TICK)<0.5
.rule OL_C24_ARM OL_C25_WAIT V(OL_TICK)>0.5
.rule OL_C25_WAIT OL_C25_ARM V(OL_TICK)<0.5
.rule OL_C25_ARM OL_C26_WAIT V(OL_TICK)>0.5
.rule OL_C26_WAIT OL_C26_ARM V(OL_TICK)<0.5
.rule OL_C26_ARM OL_C27_WAIT V(OL_TICK)>0.5
.rule OL_C27_WAIT OL_C27_ARM V(OL_TICK)<0.5
.rule OL_C27_ARM OL_C28_WAIT V(OL_TICK)>0.5
.rule OL_C28_WAIT OL_C28_ARM V(OL_TICK)<0.5
.rule OL_C28_ARM OL_C29_WAIT V(OL_TICK)>0.5
.rule OL_C29_WAIT OL_C29_ARM V(OL_TICK)<0.5
.rule OL_C29_ARM OL_C30_WAIT V(OL_TICK)>0.5
.rule OL_C30_WAIT OL_C30_ARM V(OL_TICK)<0.5
.rule OL_C30_ARM OL_C31_WAIT V(OL_TICK)>0.5
.rule OL_C31_WAIT OL_C31_ARM V(OL_TICK)<0.5
.rule OL_C31_ARM OL_C32_WAIT V(OL_TICK)>0.5
.rule OL_C32_WAIT OL_C32_ARM V(OL_TICK)<0.5
.rule OL_C32_ARM OL_C33_WAIT V(OL_TICK)>0.5
.rule OL_C33_WAIT OL_C33_ARM V(OL_TICK)<0.5
.rule OL_C33_ARM OL_C34_WAIT V(OL_TICK)>0.5
.rule OL_C34_WAIT OL_C34_ARM V(OL_TICK)<0.5
.rule OL_C34_ARM OL_C35_WAIT V(OL_TICK)>0.5
.rule OL_C35_WAIT OL_C35_ARM V(OL_TICK)<0.5
.rule OL_C35_ARM OL_C36_WAIT V(OL_TICK)>0.5
.rule OL_C36_WAIT OL_C36_ARM V(OL_TICK)<0.5
.rule OL_C36_ARM OL_C37_WAIT V(OL_TICK)>0.5
.rule OL_C37_WAIT OL_C37_ARM V(OL_TICK)<0.5
.rule OL_C37_ARM OL_C38_WAIT V(OL_TICK)>0.5
.rule OL_C38_WAIT OL_C38_ARM V(OL_TICK)<0.5
.rule OL_C38_ARM OL_C39_WAIT V(OL_TICK)>0.5
.rule OL_C39_WAIT OL_C39_ARM V(OL_TICK)<0.5
.rule OL_C39_ARM OL_C40_WAIT V(OL_TICK)>0.5
.rule OL_C40_WAIT OL_C40_ARM V(OL_TICK)<0.5
.rule OL_C40_ARM OL_C41_WAIT V(OL_TICK)>0.5
.rule OL_C41_WAIT OL_C41_ARM V(OL_TICK)<0.5
.rule OL_C41_ARM OL_C42_WAIT V(OL_TICK)>0.5
.rule OL_C42_WAIT OL_C42_ARM V(OL_TICK)<0.5
.rule OL_C42_ARM OL_C43_WAIT V(OL_TICK)>0.5
.rule OL_C43_WAIT OL_C43_ARM V(OL_TICK)<0.5
.rule OL_C43_ARM OL_C44_WAIT V(OL_TICK)>0.5
.rule OL_C44_WAIT OL_C44_ARM V(OL_TICK)<0.5
.rule OL_C44_ARM OL_C45_WAIT V(OL_TICK)>0.5
.rule OL_C45_WAIT OL_C45_ARM V(OL_TICK)<0.5
.rule OL_C45_ARM OL_C46_WAIT V(OL_TICK)>0.5
.rule OL_C46_WAIT OL_C46_ARM V(OL_TICK)<0.5
.rule OL_C46_ARM OL_C47_WAIT V(OL_TICK)>0.5
.rule OL_C47_WAIT OL_C47_ARM V(OL_TICK)<0.5
.rule OL_C47_ARM OL_C48_WAIT V(OL_TICK)>0.5
.rule OL_C48_WAIT OL_C48_ARM V(OL_TICK)<0.5
.rule OL_C48_ARM OL_C49_WAIT V(OL_TICK)>0.5
.rule OL_C49_WAIT OL_C49_ARM V(OL_TICK)<0.5
.rule OL_C49_ARM OL_C50_WAIT V(OL_TICK)>0.5
.rule OL_C50_WAIT OL_C50_ARM V(OL_TICK)<0.5
.rule OL_C50_ARM OL_C51_WAIT V(OL_TICK)>0.5
.rule OL_C51_WAIT OL_C51_ARM V(OL_TICK)<0.5
.rule OL_C51_ARM OL_C52_WAIT V(OL_TICK)>0.5
.rule OL_C52_WAIT OL_C52_ARM V(OL_TICK)<0.5
.rule OL_C52_ARM OL_C53_WAIT V(OL_TICK)>0.5
.rule OL_C53_WAIT OL_C53_ARM V(OL_TICK)<0.5
.rule OL_C53_ARM OL_C54_WAIT V(OL_TICK)>0.5
.rule OL_C54_WAIT OL_C54_ARM V(OL_TICK)<0.5
.rule OL_C54_ARM OL_C55_WAIT V(OL_TICK)>0.5
.rule OL_C55_WAIT OL_C55_ARM V(OL_TICK)<0.5
.rule OL_C55_ARM OL_C56_WAIT V(OL_TICK)>0.5
.rule OL_C56_WAIT OL_C56_ARM V(OL_TICK)<0.5
.rule OL_C56_ARM OL_C57_WAIT V(OL_TICK)>0.5
.rule OL_C57_WAIT OL_C57_ARM V(OL_TICK)<0.5
.rule OL_C57_ARM OL_C58_WAIT V(OL_TICK)>0.5
.rule OL_C58_WAIT OL_C58_ARM V(OL_TICK)<0.5
.rule OL_C58_ARM OL_C59_WAIT V(OL_TICK)>0.5
.rule OL_C59_WAIT OL_C59_ARM V(OL_TICK)<0.5
.rule OL_C59_ARM OL_C60_WAIT V(OL_TICK)>0.5
.rule OL_C60_WAIT OL_C60_ARM V(OL_TICK)<0.5
.rule OL_C60_ARM OL_C61_WAIT V(OL_TICK)>0.5
.rule OL_C61_WAIT OL_C61_ARM V(OL_TICK)<0.5
.rule OL_C61_ARM OL_C62_WAIT V(OL_TICK)>0.5
.rule OL_C62_WAIT OL_C62_ARM V(OL_TICK)<0.5
.rule OL_C62_ARM OL_C63_WAIT V(OL_TICK)>0.5
.rule OL_C63_WAIT OL_C63_ARM V(OL_TICK)<0.5
.rule OL_C63_ARM OL_C64_WAIT V(OL_TICK)>0.5
.rule OL_C64_WAIT OL_C64_ARM V(OL_TICK)<0.5
.rule OL_C64_ARM OL_C65_WAIT V(OL_TICK)>0.5
.rule OL_C65_WAIT OL_C65_ARM V(OL_TICK)<0.5
.rule OL_C65_ARM OL_C66_WAIT V(OL_TICK)>0.5
.rule OL_C66_WAIT OL_C66_ARM V(OL_TICK)<0.5
.rule OL_C66_ARM OL_C67_WAIT V(OL_TICK)>0.5
.rule OL_C67_WAIT OL_C67_ARM V(OL_TICK)<0.5
.rule OL_C67_ARM OL_C68_WAIT V(OL_TICK)>0.5
.rule OL_C68_WAIT OL_C68_ARM V(OL_TICK)<0.5
.rule OL_C68_ARM OL_C69_WAIT V(OL_TICK)>0.5
.rule OL_C69_WAIT OL_C69_ARM V(OL_TICK)<0.5
.rule OL_C69_ARM OL_C70_WAIT V(OL_TICK)>0.5
.rule OL_C70_WAIT OL_C70_ARM V(OL_TICK)<0.5
.rule OL_C70_ARM OL_C71_WAIT V(OL_TICK)>0.5
.rule OL_C71_WAIT OL_C71_ARM V(OL_TICK)<0.5
.rule OL_C71_ARM OL_C72_WAIT V(OL_TICK)>0.5
.rule OL_C72_WAIT OL_C72_ARM V(OL_TICK)<0.5
.rule OL_C72_ARM OL_C73_WAIT V(OL_TICK)>0.5
.rule OL_C73_WAIT OL_C73_ARM V(OL_TICK)<0.5
.rule OL_C73_ARM OL_C74_WAIT V(OL_TICK)>0.5
.rule OL_C74_WAIT OL_C74_ARM V(OL_TICK)<0.5
.rule OL_C74_ARM OL_C75_WAIT V(OL_TICK)>0.5
.rule OL_C75_WAIT OL_C75_ARM V(OL_TICK)<0.5
.rule OL_C75_ARM OL_C76_WAIT V(OL_TICK)>0.5
.rule OL_C76_WAIT OL_C76_ARM V(OL_TICK)<0.5
.rule OL_C76_ARM OL_C77_WAIT V(OL_TICK)>0.5
.rule OL_C77_WAIT OL_C77_ARM V(OL_TICK)<0.5
.rule OL_C77_ARM OL_C78_WAIT V(OL_TICK)>0.5
.rule OL_C78_WAIT OL_C78_ARM V(OL_TICK)<0.5
.rule OL_C78_ARM OL_C79_WAIT V(OL_TICK)>0.5
.rule OL_C79_WAIT OL_C79_ARM V(OL_TICK)<0.5
.rule OL_C79_ARM OL_C80_WAIT V(OL_TICK)>0.5
.rule OL_C80_WAIT OL_C80_ARM V(OL_TICK)<0.5
.rule OL_C80_ARM OL_C81_WAIT V(OL_TICK)>0.5
.rule OL_C81_WAIT OL_C81_ARM V(OL_TICK)<0.5
.rule OL_C81_ARM OL_C82_WAIT V(OL_TICK)>0.5
.rule OL_C82_WAIT OL_C82_ARM V(OL_TICK)<0.5
.rule OL_C82_ARM OL_C83_WAIT V(OL_TICK)>0.5
.rule OL_C83_WAIT OL_C83_ARM V(OL_TICK)<0.5
.rule OL_C83_ARM OL_C84_WAIT V(OL_TICK)>0.5
.rule OL_C84_WAIT OL_C84_ARM V(OL_TICK)<0.5
.rule OL_C84_ARM OL_C85_WAIT V(OL_TICK)>0.5
.rule OL_C85_WAIT OL_C85_ARM V(OL_TICK)<0.5
.rule OL_C85_ARM OL_C86_WAIT V(OL_TICK)>0.5
.rule OL_C86_WAIT OL_C86_ARM V(OL_TICK)<0.5
.rule OL_C86_ARM OL_C87_WAIT V(OL_TICK)>0.5
.rule OL_C87_WAIT OL_C87_ARM V(OL_TICK)<0.5
.rule OL_C87_ARM OL_C88_WAIT V(OL_TICK)>0.5
.rule OL_C88_WAIT OL_C88_ARM V(OL_TICK)<0.5
.rule OL_C88_ARM OL_C89_WAIT V(OL_TICK)>0.5
.rule OL_C89_WAIT OL_C89_ARM V(OL_TICK)<0.5
.rule OL_C89_ARM OL_C90_WAIT V(OL_TICK)>0.5
.rule OL_C90_WAIT OL_C90_ARM V(OL_TICK)<0.5
.rule OL_C90_ARM OL_C91_WAIT V(OL_TICK)>0.5
.rule OL_C91_WAIT OL_C91_ARM V(OL_TICK)<0.5
.rule OL_C91_ARM OL_C92_WAIT V(OL_TICK)>0.5
.rule OL_C92_WAIT OL_C92_ARM V(OL_TICK)<0.5
.rule OL_C92_ARM OL_C93_WAIT V(OL_TICK)>0.5
.rule OL_C93_WAIT OL_C93_ARM V(OL_TICK)<0.5
.rule OL_C93_ARM OL_C94_WAIT V(OL_TICK)>0.5
.rule OL_C94_WAIT OL_C94_ARM V(OL_TICK)<0.5
.rule OL_C94_ARM OL_C95_WAIT V(OL_TICK)>0.5
.rule OL_C95_WAIT OL_C95_ARM V(OL_TICK)<0.5
.rule OL_C95_ARM OL_C96_WAIT V(OL_TICK)>0.5
.rule OL_C96_WAIT OL_C96_ARM V(OL_TICK)<0.5
.rule OL_C96_ARM OL_C97_WAIT V(OL_TICK)>0.5
.rule OL_C97_WAIT OL_C97_ARM V(OL_TICK)<0.5
.rule OL_C97_ARM OL_C98_WAIT V(OL_TICK)>0.5
.rule OL_C98_WAIT OL_C98_ARM V(OL_TICK)<0.5
.rule OL_C98_ARM OL_C99_WAIT V(OL_TICK)>0.5
.rule OL_C99_WAIT OL_C99_ARM V(OL_TICK)<0.5
.rule OL_C99_ARM OL_C100_WAIT V(OL_TICK)>0.5
.rule OL_C100_WAIT OL_C100_ARM V(OL_TICK)<0.5
.rule OL_C100_ARM OL_C101_WAIT V(OL_TICK)>0.5
.rule OL_C101_WAIT OL_C101_ARM V(OL_TICK)<0.5
.rule OL_C101_ARM OL_C102_WAIT V(OL_TICK)>0.5
.rule OL_C102_WAIT OL_C102_ARM V(OL_TICK)<0.5
.rule OL_C102_ARM OL_C103_WAIT V(OL_TICK)>0.5
.rule OL_C103_WAIT OL_C103_ARM V(OL_TICK)<0.5
.rule OL_C103_ARM OL_C104_WAIT V(OL_TICK)>0.5
.rule OL_C104_WAIT OL_C104_ARM V(OL_TICK)<0.5
.rule OL_C104_ARM OL_C105_WAIT V(OL_TICK)>0.5
.rule OL_C105_WAIT OL_C105_ARM V(OL_TICK)<0.5
.rule OL_C105_ARM OL_C106_WAIT V(OL_TICK)>0.5
.rule OL_C106_WAIT OL_C106_ARM V(OL_TICK)<0.5
.rule OL_C106_ARM OL_C107_WAIT V(OL_TICK)>0.5
.rule OL_C107_WAIT OL_C107_ARM V(OL_TICK)<0.5
.rule OL_C107_ARM OL_C108_WAIT V(OL_TICK)>0.5
.rule OL_C108_WAIT OL_C108_ARM V(OL_TICK)<0.5
.rule OL_C108_ARM OL_C109_WAIT V(OL_TICK)>0.5
.rule OL_C109_WAIT OL_C109_ARM V(OL_TICK)<0.5
.rule OL_C109_ARM OL_C110_WAIT V(OL_TICK)>0.5
.rule OL_C110_WAIT OL_C110_ARM V(OL_TICK)<0.5
.rule OL_C110_ARM OL_C111_WAIT V(OL_TICK)>0.5
.rule OL_C111_WAIT OL_C111_ARM V(OL_TICK)<0.5
.rule OL_C111_ARM OL_C112_WAIT V(OL_TICK)>0.5
.rule OL_C112_WAIT OL_C112_ARM V(OL_TICK)<0.5
.rule OL_C112_ARM OL_C113_WAIT V(OL_TICK)>0.5
.rule OL_C113_WAIT OL_C113_ARM V(OL_TICK)<0.5
.rule OL_C113_ARM OL_C114_WAIT V(OL_TICK)>0.5
.rule OL_C114_WAIT OL_C114_ARM V(OL_TICK)<0.5
.rule OL_C114_ARM OL_C115_WAIT V(OL_TICK)>0.5
.rule OL_C115_WAIT OL_C115_ARM V(OL_TICK)<0.5
.rule OL_C115_ARM OL_C116_WAIT V(OL_TICK)>0.5
.rule OL_C116_WAIT OL_C116_ARM V(OL_TICK)<0.5
.rule OL_C116_ARM OL_C117_WAIT V(OL_TICK)>0.5
.rule OL_C117_WAIT OL_C117_ARM V(OL_TICK)<0.5
.rule OL_C117_ARM OL_C118_WAIT V(OL_TICK)>0.5
.rule OL_C118_WAIT OL_C118_ARM V(OL_TICK)<0.5
.rule OL_C118_ARM OL_C119_WAIT V(OL_TICK)>0.5
.rule OL_C119_WAIT OL_C119_ARM V(OL_TICK)<0.5
.rule OL_C119_ARM OL_C120_WAIT V(OL_TICK)>0.5
.rule OL_C120_WAIT OL_C120_ARM V(OL_TICK)<0.5
.rule OL_C120_ARM OL_C121_WAIT V(OL_TICK)>0.5
.rule OL_C121_WAIT OL_C121_ARM V(OL_TICK)<0.5
.rule OL_C121_ARM OL_C122_WAIT V(OL_TICK)>0.5
.rule OL_C122_WAIT OL_C122_ARM V(OL_TICK)<0.5
.rule OL_C122_ARM OL_C123_WAIT V(OL_TICK)>0.5
.rule OL_C123_WAIT OL_C123_ARM V(OL_TICK)<0.5
.rule OL_C123_ARM OL_C124_WAIT V(OL_TICK)>0.5
.rule OL_C124_WAIT OL_C124_ARM V(OL_TICK)<0.5
.rule OL_C124_ARM OL_C125_WAIT V(OL_TICK)>0.5
.rule OL_C125_WAIT OL_C125_ARM V(OL_TICK)<0.5
.rule OL_C125_ARM OL_C126_WAIT V(OL_TICK)>0.5
.rule OL_C126_WAIT OL_C126_ARM V(OL_TICK)<0.5
.rule OL_C126_ARM OL_C127_WAIT V(OL_TICK)>0.5
.rule OL_C127_WAIT OL_C127_ARM V(OL_TICK)<0.5
.rule OL_C127_ARM OL_C128_WAIT V(OL_TICK)>0.5
.rule OL_C128_WAIT OL_C128_ARM V(OL_TICK)<0.5
.rule OL_C128_ARM OL_C129_WAIT V(OL_TICK)>0.5
.rule OL_C129_WAIT OL_C129_ARM V(OL_TICK)<0.5
.rule OL_C129_ARM OL_C130_WAIT V(OL_TICK)>0.5
.rule OL_C130_WAIT OL_C130_ARM V(OL_TICK)<0.5
.rule OL_C130_ARM OL_C131_WAIT V(OL_TICK)>0.5
.rule OL_C131_WAIT OL_C131_ARM V(OL_TICK)<0.5
.rule OL_C131_ARM OL_C132_WAIT V(OL_TICK)>0.5
.rule OL_C132_WAIT OL_C132_ARM V(OL_TICK)<0.5
.rule OL_C132_ARM OL_C133_WAIT V(OL_TICK)>0.5
.rule OL_C133_WAIT OL_C133_ARM V(OL_TICK)<0.5
.rule OL_C133_ARM OL_C134_WAIT V(OL_TICK)>0.5
.rule OL_C134_WAIT OL_C134_ARM V(OL_TICK)<0.5
.rule OL_C134_ARM OL_C135_WAIT V(OL_TICK)>0.5
.rule OL_C135_WAIT OL_C135_ARM V(OL_TICK)<0.5
.rule OL_C135_ARM OL_C136_WAIT V(OL_TICK)>0.5
.rule OL_C136_WAIT OL_C136_ARM V(OL_TICK)<0.5
.rule OL_C136_ARM OL_C137_WAIT V(OL_TICK)>0.5
.rule OL_C137_WAIT OL_C137_ARM V(OL_TICK)<0.5
.rule OL_C137_ARM OL_C138_WAIT V(OL_TICK)>0.5
.rule OL_C138_WAIT OL_C138_ARM V(OL_TICK)<0.5
.rule OL_C138_ARM OL_C139_WAIT V(OL_TICK)>0.5
.rule OL_C139_WAIT OL_C139_ARM V(OL_TICK)<0.5
.rule OL_C139_ARM OL_C140_WAIT V(OL_TICK)>0.5
.rule OL_C140_WAIT OL_C140_ARM V(OL_TICK)<0.5
.rule OL_C140_ARM OL_C141_WAIT V(OL_TICK)>0.5
.rule OL_C141_WAIT OL_C141_ARM V(OL_TICK)<0.5
.rule OL_C141_ARM OL_C142_WAIT V(OL_TICK)>0.5
.rule OL_C142_WAIT OL_C142_ARM V(OL_TICK)<0.5
.rule OL_C142_ARM OL_C143_WAIT V(OL_TICK)>0.5
.rule OL_C143_WAIT OL_C143_ARM V(OL_TICK)<0.5
.rule OL_C143_ARM OL_C144_WAIT V(OL_TICK)>0.5
.rule OL_C144_WAIT OL_C144_ARM V(OL_TICK)<0.5
.rule OL_C144_ARM OL_C145_WAIT V(OL_TICK)>0.5
.rule OL_C145_WAIT OL_C145_ARM V(OL_TICK)<0.5
.rule OL_C145_ARM OL_C146_WAIT V(OL_TICK)>0.5
.rule OL_C146_WAIT OL_C146_ARM V(OL_TICK)<0.5
.rule OL_C146_ARM OL_C147_WAIT V(OL_TICK)>0.5
.rule OL_C147_WAIT OL_C147_ARM V(OL_TICK)<0.5
.rule OL_C147_ARM OL_C148_WAIT V(OL_TICK)>0.5
.rule OL_C148_WAIT OL_C148_ARM V(OL_TICK)<0.5
.rule OL_C148_ARM OL_C149_WAIT V(OL_TICK)>0.5
.rule OL_C149_WAIT OL_C149_ARM V(OL_TICK)<0.5
.rule OL_C149_ARM OL_C150_WAIT V(OL_TICK)>0.5
.rule OL_C150_WAIT OL_C150_ARM V(OL_TICK)<0.5
.rule OL_C150_ARM OL_C151_WAIT V(OL_TICK)>0.5
.rule OL_C151_WAIT OL_C151_ARM V(OL_TICK)<0.5
.rule OL_C151_ARM OL_C152_WAIT V(OL_TICK)>0.5
.rule OL_C152_WAIT OL_C152_ARM V(OL_TICK)<0.5
.rule OL_C152_ARM OL_C153_WAIT V(OL_TICK)>0.5
.rule OL_C153_WAIT OL_C153_ARM V(OL_TICK)<0.5
.rule OL_C153_ARM OL_C154_WAIT V(OL_TICK)>0.5
.rule OL_C154_WAIT OL_C154_ARM V(OL_TICK)<0.5
.rule OL_C154_ARM OL_C155_WAIT V(OL_TICK)>0.5
.rule OL_C155_WAIT OL_C155_ARM V(OL_TICK)<0.5
.rule OL_C155_ARM OL_C156_WAIT V(OL_TICK)>0.5
.rule OL_C156_WAIT OL_C156_ARM V(OL_TICK)<0.5
.rule OL_C156_ARM OL_C157_WAIT V(OL_TICK)>0.5
.rule OL_C157_WAIT OL_C157_ARM V(OL_TICK)<0.5
.rule OL_C157_ARM OL_C158_WAIT V(OL_TICK)>0.5
.rule OL_C158_WAIT OL_C158_ARM V(OL_TICK)<0.5
.rule OL_C158_ARM OL_C159_WAIT V(OL_TICK)>0.5
.rule OL_C159_WAIT OL_C159_ARM V(OL_TICK)<0.5
.rule OL_C159_ARM OL_C160_WAIT V(OL_TICK)>0.5
.rule OL_C160_WAIT OL_C160_ARM V(OL_TICK)<0.5
.rule OL_C160_ARM OL_C161_WAIT V(OL_TICK)>0.5
.rule OL_C161_WAIT OL_C161_ARM V(OL_TICK)<0.5
.rule OL_C161_ARM OL_C162_WAIT V(OL_TICK)>0.5
.rule OL_C162_WAIT OL_C162_ARM V(OL_TICK)<0.5
.rule OL_C162_ARM OL_C163_WAIT V(OL_TICK)>0.5
.rule OL_C163_WAIT OL_C163_ARM V(OL_TICK)<0.5
.rule OL_C163_ARM OL_C164_WAIT V(OL_TICK)>0.5
.rule OL_C164_WAIT OL_C164_ARM V(OL_TICK)<0.5
.rule OL_C164_ARM OL_C165_WAIT V(OL_TICK)>0.5
.rule OL_C165_WAIT OL_C165_ARM V(OL_TICK)<0.5
.rule OL_C165_ARM OL_C166_WAIT V(OL_TICK)>0.5
.rule OL_C166_WAIT OL_C166_ARM V(OL_TICK)<0.5
.rule OL_C166_ARM OL_C167_WAIT V(OL_TICK)>0.5
.rule OL_C167_WAIT OL_C167_ARM V(OL_TICK)<0.5
.rule OL_C167_ARM OL_C168_WAIT V(OL_TICK)>0.5
.rule OL_C168_WAIT OL_C168_ARM V(OL_TICK)<0.5
.rule OL_C168_ARM OL_C169_WAIT V(OL_TICK)>0.5
.rule OL_C169_WAIT OL_C169_ARM V(OL_TICK)<0.5
.rule OL_C169_ARM OL_C170_WAIT V(OL_TICK)>0.5
.rule OL_C170_WAIT OL_C170_ARM V(OL_TICK)<0.5
.rule OL_C170_ARM OL_C171_WAIT V(OL_TICK)>0.5
.rule OL_C171_WAIT OL_C171_ARM V(OL_TICK)<0.5
.rule OL_C171_ARM OL_C172_WAIT V(OL_TICK)>0.5
.rule OL_C172_WAIT OL_C172_ARM V(OL_TICK)<0.5
.rule OL_C172_ARM OL_C173_WAIT V(OL_TICK)>0.5
.rule OL_C173_WAIT OL_C173_ARM V(OL_TICK)<0.5
.rule OL_C173_ARM OL_C174_WAIT V(OL_TICK)>0.5
.rule OL_C174_WAIT OL_C174_ARM V(OL_TICK)<0.5
.rule OL_C174_ARM OL_C175_WAIT V(OL_TICK)>0.5
.rule OL_C175_WAIT OL_C175_ARM V(OL_TICK)<0.5
.rule OL_C175_ARM OL_C176_WAIT V(OL_TICK)>0.5
.rule OL_C176_WAIT OL_C176_ARM V(OL_TICK)<0.5
.rule OL_C176_ARM OL_C177_WAIT V(OL_TICK)>0.5
.rule OL_C177_WAIT OL_C177_ARM V(OL_TICK)<0.5
.rule OL_C177_ARM OL_C178_WAIT V(OL_TICK)>0.5
.rule OL_C178_WAIT OL_C178_ARM V(OL_TICK)<0.5
.rule OL_C178_ARM OL_C179_WAIT V(OL_TICK)>0.5
.rule OL_C179_WAIT OL_C179_ARM V(OL_TICK)<0.5
.rule OL_C179_ARM OL_C180_WAIT V(OL_TICK)>0.5
.rule OL_C180_WAIT OL_C180_ARM V(OL_TICK)<0.5
.rule OL_C180_ARM OL_C181_WAIT V(OL_TICK)>0.5
.rule OL_C181_WAIT OL_C181_ARM V(OL_TICK)<0.5
.rule OL_C181_ARM OL_C182_WAIT V(OL_TICK)>0.5
.rule OL_C182_WAIT OL_C182_ARM V(OL_TICK)<0.5
.rule OL_C182_ARM OL_C183_WAIT V(OL_TICK)>0.5
.rule OL_C183_WAIT OL_C183_ARM V(OL_TICK)<0.5
.rule OL_C183_ARM OL_C184_WAIT V(OL_TICK)>0.5
.rule OL_C184_WAIT OL_C184_ARM V(OL_TICK)<0.5
.rule OL_C184_ARM OL_C185_WAIT V(OL_TICK)>0.5
.rule OL_C185_WAIT OL_C185_ARM V(OL_TICK)<0.5
.rule OL_C185_ARM OL_C186_WAIT V(OL_TICK)>0.5
.rule OL_C186_WAIT OL_C186_ARM V(OL_TICK)<0.5
.rule OL_C186_ARM OL_C187_WAIT V(OL_TICK)>0.5
.rule OL_C187_WAIT OL_C187_ARM V(OL_TICK)<0.5
.rule OL_C187_ARM OL_C188_WAIT V(OL_TICK)>0.5
.rule OL_C188_WAIT OL_C188_ARM V(OL_TICK)<0.5
.rule OL_C188_ARM OL_C189_WAIT V(OL_TICK)>0.5
.rule OL_C189_WAIT OL_C189_ARM V(OL_TICK)<0.5
.rule OL_C189_ARM OL_C190_WAIT V(OL_TICK)>0.5
.rule OL_C190_WAIT OL_C190_ARM V(OL_TICK)<0.5
.rule OL_C190_ARM OL_C191_WAIT V(OL_TICK)>0.5
.rule OL_C191_WAIT OL_C191_ARM V(OL_TICK)<0.5
.rule OL_C191_ARM OL_C192_WAIT V(OL_TICK)>0.5
.rule OL_C192_WAIT OL_C192_ARM V(OL_TICK)<0.5
.rule OL_C192_ARM OL_C193_WAIT V(OL_TICK)>0.5
.rule OL_C193_WAIT OL_C193_ARM V(OL_TICK)<0.5
.rule OL_C193_ARM OL_C194_WAIT V(OL_TICK)>0.5
.rule OL_C194_WAIT OL_C194_ARM V(OL_TICK)<0.5
.rule OL_C194_ARM OL_C195_WAIT V(OL_TICK)>0.5
.rule OL_C195_WAIT OL_C195_ARM V(OL_TICK)<0.5
.rule OL_C195_ARM OL_C196_WAIT V(OL_TICK)>0.5
.rule OL_C196_WAIT OL_C196_ARM V(OL_TICK)<0.5
.rule OL_C196_ARM OL_C197_WAIT V(OL_TICK)>0.5
.rule OL_C197_WAIT OL_C197_ARM V(OL_TICK)<0.5
.rule OL_C197_ARM OL_C198_WAIT V(OL_TICK)>0.5
.rule OL_C198_WAIT OL_C198_ARM V(OL_TICK)<0.5
.rule OL_C198_ARM OL_C199_WAIT V(OL_TICK)>0.5
.rule OL_C199_WAIT OL_C199_ARM V(OL_TICK)<0.5
.rule OL_C199_ARM OL_C200_WAIT V(OL_TICK)>0.5
.rule OL_C200_WAIT OL_C200_ARM V(OL_TICK)<0.5

.output (OL_COUNT) state
.endmach
ROL_COUNT OL_COUNT 0 1k

*====================================================================
* UPPER-BOUNDARY EXACT COUNTER (separate from OL_COUNT)
* Saturates at 200. Independent reset/rearm allows rising then falling
* transition through the same 266.67 V level in one half-cycle.
*====================================================================
.machine 200p
.state OL2_C0_ARM 0
.state OL2_C1_WAIT 1
.state OL2_C1_ARM 1
.state OL2_C2_WAIT 2
.state OL2_C2_ARM 2
.state OL2_C3_WAIT 3
.state OL2_C3_ARM 3
.state OL2_C4_WAIT 4
.state OL2_C4_ARM 4
.state OL2_C5_WAIT 5
.state OL2_C5_ARM 5
.state OL2_C6_WAIT 6
.state OL2_C6_ARM 6
.state OL2_C7_WAIT 7
.state OL2_C7_ARM 7
.state OL2_C8_WAIT 8
.state OL2_C8_ARM 8
.state OL2_C9_WAIT 9
.state OL2_C9_ARM 9
.state OL2_C10_WAIT 10
.state OL2_C10_ARM 10
.state OL2_C11_WAIT 11
.state OL2_C11_ARM 11
.state OL2_C12_WAIT 12
.state OL2_C12_ARM 12
.state OL2_C13_WAIT 13
.state OL2_C13_ARM 13
.state OL2_C14_WAIT 14
.state OL2_C14_ARM 14
.state OL2_C15_WAIT 15
.state OL2_C15_ARM 15
.state OL2_C16_WAIT 16
.state OL2_C16_ARM 16
.state OL2_C17_WAIT 17
.state OL2_C17_ARM 17
.state OL2_C18_WAIT 18
.state OL2_C18_ARM 18
.state OL2_C19_WAIT 19
.state OL2_C19_ARM 19
.state OL2_C20_WAIT 20
.state OL2_C20_ARM 20
.state OL2_C21_WAIT 21
.state OL2_C21_ARM 21
.state OL2_C22_WAIT 22
.state OL2_C22_ARM 22
.state OL2_C23_WAIT 23
.state OL2_C23_ARM 23
.state OL2_C24_WAIT 24
.state OL2_C24_ARM 24
.state OL2_C25_WAIT 25
.state OL2_C25_ARM 25
.state OL2_C26_WAIT 26
.state OL2_C26_ARM 26
.state OL2_C27_WAIT 27
.state OL2_C27_ARM 27
.state OL2_C28_WAIT 28
.state OL2_C28_ARM 28
.state OL2_C29_WAIT 29
.state OL2_C29_ARM 29
.state OL2_C30_WAIT 30
.state OL2_C30_ARM 30
.state OL2_C31_WAIT 31
.state OL2_C31_ARM 31
.state OL2_C32_WAIT 32
.state OL2_C32_ARM 32
.state OL2_C33_WAIT 33
.state OL2_C33_ARM 33
.state OL2_C34_WAIT 34
.state OL2_C34_ARM 34
.state OL2_C35_WAIT 35
.state OL2_C35_ARM 35
.state OL2_C36_WAIT 36
.state OL2_C36_ARM 36
.state OL2_C37_WAIT 37
.state OL2_C37_ARM 37
.state OL2_C38_WAIT 38
.state OL2_C38_ARM 38
.state OL2_C39_WAIT 39
.state OL2_C39_ARM 39
.state OL2_C40_WAIT 40
.state OL2_C40_ARM 40
.state OL2_C41_WAIT 41
.state OL2_C41_ARM 41
.state OL2_C42_WAIT 42
.state OL2_C42_ARM 42
.state OL2_C43_WAIT 43
.state OL2_C43_ARM 43
.state OL2_C44_WAIT 44
.state OL2_C44_ARM 44
.state OL2_C45_WAIT 45
.state OL2_C45_ARM 45
.state OL2_C46_WAIT 46
.state OL2_C46_ARM 46
.state OL2_C47_WAIT 47
.state OL2_C47_ARM 47
.state OL2_C48_WAIT 48
.state OL2_C48_ARM 48
.state OL2_C49_WAIT 49
.state OL2_C49_ARM 49
.state OL2_C50_WAIT 50
.state OL2_C50_ARM 50
.state OL2_C51_WAIT 51
.state OL2_C51_ARM 51
.state OL2_C52_WAIT 52
.state OL2_C52_ARM 52
.state OL2_C53_WAIT 53
.state OL2_C53_ARM 53
.state OL2_C54_WAIT 54
.state OL2_C54_ARM 54
.state OL2_C55_WAIT 55
.state OL2_C55_ARM 55
.state OL2_C56_WAIT 56
.state OL2_C56_ARM 56
.state OL2_C57_WAIT 57
.state OL2_C57_ARM 57
.state OL2_C58_WAIT 58
.state OL2_C58_ARM 58
.state OL2_C59_WAIT 59
.state OL2_C59_ARM 59
.state OL2_C60_WAIT 60
.state OL2_C60_ARM 60
.state OL2_C61_WAIT 61
.state OL2_C61_ARM 61
.state OL2_C62_WAIT 62
.state OL2_C62_ARM 62
.state OL2_C63_WAIT 63
.state OL2_C63_ARM 63
.state OL2_C64_WAIT 64
.state OL2_C64_ARM 64
.state OL2_C65_WAIT 65
.state OL2_C65_ARM 65
.state OL2_C66_WAIT 66
.state OL2_C66_ARM 66
.state OL2_C67_WAIT 67
.state OL2_C67_ARM 67
.state OL2_C68_WAIT 68
.state OL2_C68_ARM 68
.state OL2_C69_WAIT 69
.state OL2_C69_ARM 69
.state OL2_C70_WAIT 70
.state OL2_C70_ARM 70
.state OL2_C71_WAIT 71
.state OL2_C71_ARM 71
.state OL2_C72_WAIT 72
.state OL2_C72_ARM 72
.state OL2_C73_WAIT 73
.state OL2_C73_ARM 73
.state OL2_C74_WAIT 74
.state OL2_C74_ARM 74
.state OL2_C75_WAIT 75
.state OL2_C75_ARM 75
.state OL2_C76_WAIT 76
.state OL2_C76_ARM 76
.state OL2_C77_WAIT 77
.state OL2_C77_ARM 77
.state OL2_C78_WAIT 78
.state OL2_C78_ARM 78
.state OL2_C79_WAIT 79
.state OL2_C79_ARM 79
.state OL2_C80_WAIT 80
.state OL2_C80_ARM 80
.state OL2_C81_WAIT 81
.state OL2_C81_ARM 81
.state OL2_C82_WAIT 82
.state OL2_C82_ARM 82
.state OL2_C83_WAIT 83
.state OL2_C83_ARM 83
.state OL2_C84_WAIT 84
.state OL2_C84_ARM 84
.state OL2_C85_WAIT 85
.state OL2_C85_ARM 85
.state OL2_C86_WAIT 86
.state OL2_C86_ARM 86
.state OL2_C87_WAIT 87
.state OL2_C87_ARM 87
.state OL2_C88_WAIT 88
.state OL2_C88_ARM 88
.state OL2_C89_WAIT 89
.state OL2_C89_ARM 89
.state OL2_C90_WAIT 90
.state OL2_C90_ARM 90
.state OL2_C91_WAIT 91
.state OL2_C91_ARM 91
.state OL2_C92_WAIT 92
.state OL2_C92_ARM 92
.state OL2_C93_WAIT 93
.state OL2_C93_ARM 93
.state OL2_C94_WAIT 94
.state OL2_C94_ARM 94
.state OL2_C95_WAIT 95
.state OL2_C95_ARM 95
.state OL2_C96_WAIT 96
.state OL2_C96_ARM 96
.state OL2_C97_WAIT 97
.state OL2_C97_ARM 97
.state OL2_C98_WAIT 98
.state OL2_C98_ARM 98
.state OL2_C99_WAIT 99
.state OL2_C99_ARM 99
.state OL2_C100_WAIT 100
.state OL2_C100_ARM 100
.state OL2_C101_WAIT 101
.state OL2_C101_ARM 101
.state OL2_C102_WAIT 102
.state OL2_C102_ARM 102
.state OL2_C103_WAIT 103
.state OL2_C103_ARM 103
.state OL2_C104_WAIT 104
.state OL2_C104_ARM 104
.state OL2_C105_WAIT 105
.state OL2_C105_ARM 105
.state OL2_C106_WAIT 106
.state OL2_C106_ARM 106
.state OL2_C107_WAIT 107
.state OL2_C107_ARM 107
.state OL2_C108_WAIT 108
.state OL2_C108_ARM 108
.state OL2_C109_WAIT 109
.state OL2_C109_ARM 109
.state OL2_C110_WAIT 110
.state OL2_C110_ARM 110
.state OL2_C111_WAIT 111
.state OL2_C111_ARM 111
.state OL2_C112_WAIT 112
.state OL2_C112_ARM 112
.state OL2_C113_WAIT 113
.state OL2_C113_ARM 113
.state OL2_C114_WAIT 114
.state OL2_C114_ARM 114
.state OL2_C115_WAIT 115
.state OL2_C115_ARM 115
.state OL2_C116_WAIT 116
.state OL2_C116_ARM 116
.state OL2_C117_WAIT 117
.state OL2_C117_ARM 117
.state OL2_C118_WAIT 118
.state OL2_C118_ARM 118
.state OL2_C119_WAIT 119
.state OL2_C119_ARM 119
.state OL2_C120_WAIT 120
.state OL2_C120_ARM 120
.state OL2_C121_WAIT 121
.state OL2_C121_ARM 121
.state OL2_C122_WAIT 122
.state OL2_C122_ARM 122
.state OL2_C123_WAIT 123
.state OL2_C123_ARM 123
.state OL2_C124_WAIT 124
.state OL2_C124_ARM 124
.state OL2_C125_WAIT 125
.state OL2_C125_ARM 125
.state OL2_C126_WAIT 126
.state OL2_C126_ARM 126
.state OL2_C127_WAIT 127
.state OL2_C127_ARM 127
.state OL2_C128_WAIT 128
.state OL2_C128_ARM 128
.state OL2_C129_WAIT 129
.state OL2_C129_ARM 129
.state OL2_C130_WAIT 130
.state OL2_C130_ARM 130
.state OL2_C131_WAIT 131
.state OL2_C131_ARM 131
.state OL2_C132_WAIT 132
.state OL2_C132_ARM 132
.state OL2_C133_WAIT 133
.state OL2_C133_ARM 133
.state OL2_C134_WAIT 134
.state OL2_C134_ARM 134
.state OL2_C135_WAIT 135
.state OL2_C135_ARM 135
.state OL2_C136_WAIT 136
.state OL2_C136_ARM 136
.state OL2_C137_WAIT 137
.state OL2_C137_ARM 137
.state OL2_C138_WAIT 138
.state OL2_C138_ARM 138
.state OL2_C139_WAIT 139
.state OL2_C139_ARM 139
.state OL2_C140_WAIT 140
.state OL2_C140_ARM 140
.state OL2_C141_WAIT 141
.state OL2_C141_ARM 141
.state OL2_C142_WAIT 142
.state OL2_C142_ARM 142
.state OL2_C143_WAIT 143
.state OL2_C143_ARM 143
.state OL2_C144_WAIT 144
.state OL2_C144_ARM 144
.state OL2_C145_WAIT 145
.state OL2_C145_ARM 145
.state OL2_C146_WAIT 146
.state OL2_C146_ARM 146
.state OL2_C147_WAIT 147
.state OL2_C147_ARM 147
.state OL2_C148_WAIT 148
.state OL2_C148_ARM 148
.state OL2_C149_WAIT 149
.state OL2_C149_ARM 149
.state OL2_C150_WAIT 150
.state OL2_C150_ARM 150
.state OL2_C151_WAIT 151
.state OL2_C151_ARM 151
.state OL2_C152_WAIT 152
.state OL2_C152_ARM 152
.state OL2_C153_WAIT 153
.state OL2_C153_ARM 153
.state OL2_C154_WAIT 154
.state OL2_C154_ARM 154
.state OL2_C155_WAIT 155
.state OL2_C155_ARM 155
.state OL2_C156_WAIT 156
.state OL2_C156_ARM 156
.state OL2_C157_WAIT 157
.state OL2_C157_ARM 157
.state OL2_C158_WAIT 158
.state OL2_C158_ARM 158
.state OL2_C159_WAIT 159
.state OL2_C159_ARM 159
.state OL2_C160_WAIT 160
.state OL2_C160_ARM 160
.state OL2_C161_WAIT 161
.state OL2_C161_ARM 161
.state OL2_C162_WAIT 162
.state OL2_C162_ARM 162
.state OL2_C163_WAIT 163
.state OL2_C163_ARM 163
.state OL2_C164_WAIT 164
.state OL2_C164_ARM 164
.state OL2_C165_WAIT 165
.state OL2_C165_ARM 165
.state OL2_C166_WAIT 166
.state OL2_C166_ARM 166
.state OL2_C167_WAIT 167
.state OL2_C167_ARM 167
.state OL2_C168_WAIT 168
.state OL2_C168_ARM 168
.state OL2_C169_WAIT 169
.state OL2_C169_ARM 169
.state OL2_C170_WAIT 170
.state OL2_C170_ARM 170
.state OL2_C171_WAIT 171
.state OL2_C171_ARM 171
.state OL2_C172_WAIT 172
.state OL2_C172_ARM 172
.state OL2_C173_WAIT 173
.state OL2_C173_ARM 173
.state OL2_C174_WAIT 174
.state OL2_C174_ARM 174
.state OL2_C175_WAIT 175
.state OL2_C175_ARM 175
.state OL2_C176_WAIT 176
.state OL2_C176_ARM 176
.state OL2_C177_WAIT 177
.state OL2_C177_ARM 177
.state OL2_C178_WAIT 178
.state OL2_C178_ARM 178
.state OL2_C179_WAIT 179
.state OL2_C179_ARM 179
.state OL2_C180_WAIT 180
.state OL2_C180_ARM 180
.state OL2_C181_WAIT 181
.state OL2_C181_ARM 181
.state OL2_C182_WAIT 182
.state OL2_C182_ARM 182
.state OL2_C183_WAIT 183
.state OL2_C183_ARM 183
.state OL2_C184_WAIT 184
.state OL2_C184_ARM 184
.state OL2_C185_WAIT 185
.state OL2_C185_ARM 185
.state OL2_C186_WAIT 186
.state OL2_C186_ARM 186
.state OL2_C187_WAIT 187
.state OL2_C187_ARM 187
.state OL2_C188_WAIT 188
.state OL2_C188_ARM 188
.state OL2_C189_WAIT 189
.state OL2_C189_ARM 189
.state OL2_C190_WAIT 190
.state OL2_C190_ARM 190
.state OL2_C191_WAIT 191
.state OL2_C191_ARM 191
.state OL2_C192_WAIT 192
.state OL2_C192_ARM 192
.state OL2_C193_WAIT 193
.state OL2_C193_ARM 193
.state OL2_C194_WAIT 194
.state OL2_C194_ARM 194
.state OL2_C195_WAIT 195
.state OL2_C195_ARM 195
.state OL2_C196_WAIT 196
.state OL2_C196_ARM 196
.state OL2_C197_WAIT 197
.state OL2_C197_ARM 197
.state OL2_C198_WAIT 198
.state OL2_C198_ARM 198
.state OL2_C199_WAIT 199
.state OL2_C199_ARM 199
.state OL2_C200_WAIT 200
.state OL2_C200_ARM 200

.rule * OL2_C0_ARM V(OL2_REARM)>0.5
.rule OL2_C0_ARM OL2_C1_WAIT V(OL2_TICK)>0.5
.rule OL2_C1_WAIT OL2_C1_ARM V(OL2_TICK)<0.5
.rule OL2_C1_ARM OL2_C2_WAIT V(OL2_TICK)>0.5
.rule OL2_C2_WAIT OL2_C2_ARM V(OL2_TICK)<0.5
.rule OL2_C2_ARM OL2_C3_WAIT V(OL2_TICK)>0.5
.rule OL2_C3_WAIT OL2_C3_ARM V(OL2_TICK)<0.5
.rule OL2_C3_ARM OL2_C4_WAIT V(OL2_TICK)>0.5
.rule OL2_C4_WAIT OL2_C4_ARM V(OL2_TICK)<0.5
.rule OL2_C4_ARM OL2_C5_WAIT V(OL2_TICK)>0.5
.rule OL2_C5_WAIT OL2_C5_ARM V(OL2_TICK)<0.5
.rule OL2_C5_ARM OL2_C6_WAIT V(OL2_TICK)>0.5
.rule OL2_C6_WAIT OL2_C6_ARM V(OL2_TICK)<0.5
.rule OL2_C6_ARM OL2_C7_WAIT V(OL2_TICK)>0.5
.rule OL2_C7_WAIT OL2_C7_ARM V(OL2_TICK)<0.5
.rule OL2_C7_ARM OL2_C8_WAIT V(OL2_TICK)>0.5
.rule OL2_C8_WAIT OL2_C8_ARM V(OL2_TICK)<0.5
.rule OL2_C8_ARM OL2_C9_WAIT V(OL2_TICK)>0.5
.rule OL2_C9_WAIT OL2_C9_ARM V(OL2_TICK)<0.5
.rule OL2_C9_ARM OL2_C10_WAIT V(OL2_TICK)>0.5
.rule OL2_C10_WAIT OL2_C10_ARM V(OL2_TICK)<0.5
.rule OL2_C10_ARM OL2_C11_WAIT V(OL2_TICK)>0.5
.rule OL2_C11_WAIT OL2_C11_ARM V(OL2_TICK)<0.5
.rule OL2_C11_ARM OL2_C12_WAIT V(OL2_TICK)>0.5
.rule OL2_C12_WAIT OL2_C12_ARM V(OL2_TICK)<0.5
.rule OL2_C12_ARM OL2_C13_WAIT V(OL2_TICK)>0.5
.rule OL2_C13_WAIT OL2_C13_ARM V(OL2_TICK)<0.5
.rule OL2_C13_ARM OL2_C14_WAIT V(OL2_TICK)>0.5
.rule OL2_C14_WAIT OL2_C14_ARM V(OL2_TICK)<0.5
.rule OL2_C14_ARM OL2_C15_WAIT V(OL2_TICK)>0.5
.rule OL2_C15_WAIT OL2_C15_ARM V(OL2_TICK)<0.5
.rule OL2_C15_ARM OL2_C16_WAIT V(OL2_TICK)>0.5
.rule OL2_C16_WAIT OL2_C16_ARM V(OL2_TICK)<0.5
.rule OL2_C16_ARM OL2_C17_WAIT V(OL2_TICK)>0.5
.rule OL2_C17_WAIT OL2_C17_ARM V(OL2_TICK)<0.5
.rule OL2_C17_ARM OL2_C18_WAIT V(OL2_TICK)>0.5
.rule OL2_C18_WAIT OL2_C18_ARM V(OL2_TICK)<0.5
.rule OL2_C18_ARM OL2_C19_WAIT V(OL2_TICK)>0.5
.rule OL2_C19_WAIT OL2_C19_ARM V(OL2_TICK)<0.5
.rule OL2_C19_ARM OL2_C20_WAIT V(OL2_TICK)>0.5
.rule OL2_C20_WAIT OL2_C20_ARM V(OL2_TICK)<0.5
.rule OL2_C20_ARM OL2_C21_WAIT V(OL2_TICK)>0.5
.rule OL2_C21_WAIT OL2_C21_ARM V(OL2_TICK)<0.5
.rule OL2_C21_ARM OL2_C22_WAIT V(OL2_TICK)>0.5
.rule OL2_C22_WAIT OL2_C22_ARM V(OL2_TICK)<0.5
.rule OL2_C22_ARM OL2_C23_WAIT V(OL2_TICK)>0.5
.rule OL2_C23_WAIT OL2_C23_ARM V(OL2_TICK)<0.5
.rule OL2_C23_ARM OL2_C24_WAIT V(OL2_TICK)>0.5
.rule OL2_C24_WAIT OL2_C24_ARM V(OL2_TICK)<0.5
.rule OL2_C24_ARM OL2_C25_WAIT V(OL2_TICK)>0.5
.rule OL2_C25_WAIT OL2_C25_ARM V(OL2_TICK)<0.5
.rule OL2_C25_ARM OL2_C26_WAIT V(OL2_TICK)>0.5
.rule OL2_C26_WAIT OL2_C26_ARM V(OL2_TICK)<0.5
.rule OL2_C26_ARM OL2_C27_WAIT V(OL2_TICK)>0.5
.rule OL2_C27_WAIT OL2_C27_ARM V(OL2_TICK)<0.5
.rule OL2_C27_ARM OL2_C28_WAIT V(OL2_TICK)>0.5
.rule OL2_C28_WAIT OL2_C28_ARM V(OL2_TICK)<0.5
.rule OL2_C28_ARM OL2_C29_WAIT V(OL2_TICK)>0.5
.rule OL2_C29_WAIT OL2_C29_ARM V(OL2_TICK)<0.5
.rule OL2_C29_ARM OL2_C30_WAIT V(OL2_TICK)>0.5
.rule OL2_C30_WAIT OL2_C30_ARM V(OL2_TICK)<0.5
.rule OL2_C30_ARM OL2_C31_WAIT V(OL2_TICK)>0.5
.rule OL2_C31_WAIT OL2_C31_ARM V(OL2_TICK)<0.5
.rule OL2_C31_ARM OL2_C32_WAIT V(OL2_TICK)>0.5
.rule OL2_C32_WAIT OL2_C32_ARM V(OL2_TICK)<0.5
.rule OL2_C32_ARM OL2_C33_WAIT V(OL2_TICK)>0.5
.rule OL2_C33_WAIT OL2_C33_ARM V(OL2_TICK)<0.5
.rule OL2_C33_ARM OL2_C34_WAIT V(OL2_TICK)>0.5
.rule OL2_C34_WAIT OL2_C34_ARM V(OL2_TICK)<0.5
.rule OL2_C34_ARM OL2_C35_WAIT V(OL2_TICK)>0.5
.rule OL2_C35_WAIT OL2_C35_ARM V(OL2_TICK)<0.5
.rule OL2_C35_ARM OL2_C36_WAIT V(OL2_TICK)>0.5
.rule OL2_C36_WAIT OL2_C36_ARM V(OL2_TICK)<0.5
.rule OL2_C36_ARM OL2_C37_WAIT V(OL2_TICK)>0.5
.rule OL2_C37_WAIT OL2_C37_ARM V(OL2_TICK)<0.5
.rule OL2_C37_ARM OL2_C38_WAIT V(OL2_TICK)>0.5
.rule OL2_C38_WAIT OL2_C38_ARM V(OL2_TICK)<0.5
.rule OL2_C38_ARM OL2_C39_WAIT V(OL2_TICK)>0.5
.rule OL2_C39_WAIT OL2_C39_ARM V(OL2_TICK)<0.5
.rule OL2_C39_ARM OL2_C40_WAIT V(OL2_TICK)>0.5
.rule OL2_C40_WAIT OL2_C40_ARM V(OL2_TICK)<0.5
.rule OL2_C40_ARM OL2_C41_WAIT V(OL2_TICK)>0.5
.rule OL2_C41_WAIT OL2_C41_ARM V(OL2_TICK)<0.5
.rule OL2_C41_ARM OL2_C42_WAIT V(OL2_TICK)>0.5
.rule OL2_C42_WAIT OL2_C42_ARM V(OL2_TICK)<0.5
.rule OL2_C42_ARM OL2_C43_WAIT V(OL2_TICK)>0.5
.rule OL2_C43_WAIT OL2_C43_ARM V(OL2_TICK)<0.5
.rule OL2_C43_ARM OL2_C44_WAIT V(OL2_TICK)>0.5
.rule OL2_C44_WAIT OL2_C44_ARM V(OL2_TICK)<0.5
.rule OL2_C44_ARM OL2_C45_WAIT V(OL2_TICK)>0.5
.rule OL2_C45_WAIT OL2_C45_ARM V(OL2_TICK)<0.5
.rule OL2_C45_ARM OL2_C46_WAIT V(OL2_TICK)>0.5
.rule OL2_C46_WAIT OL2_C46_ARM V(OL2_TICK)<0.5
.rule OL2_C46_ARM OL2_C47_WAIT V(OL2_TICK)>0.5
.rule OL2_C47_WAIT OL2_C47_ARM V(OL2_TICK)<0.5
.rule OL2_C47_ARM OL2_C48_WAIT V(OL2_TICK)>0.5
.rule OL2_C48_WAIT OL2_C48_ARM V(OL2_TICK)<0.5
.rule OL2_C48_ARM OL2_C49_WAIT V(OL2_TICK)>0.5
.rule OL2_C49_WAIT OL2_C49_ARM V(OL2_TICK)<0.5
.rule OL2_C49_ARM OL2_C50_WAIT V(OL2_TICK)>0.5
.rule OL2_C50_WAIT OL2_C50_ARM V(OL2_TICK)<0.5
.rule OL2_C50_ARM OL2_C51_WAIT V(OL2_TICK)>0.5
.rule OL2_C51_WAIT OL2_C51_ARM V(OL2_TICK)<0.5
.rule OL2_C51_ARM OL2_C52_WAIT V(OL2_TICK)>0.5
.rule OL2_C52_WAIT OL2_C52_ARM V(OL2_TICK)<0.5
.rule OL2_C52_ARM OL2_C53_WAIT V(OL2_TICK)>0.5
.rule OL2_C53_WAIT OL2_C53_ARM V(OL2_TICK)<0.5
.rule OL2_C53_ARM OL2_C54_WAIT V(OL2_TICK)>0.5
.rule OL2_C54_WAIT OL2_C54_ARM V(OL2_TICK)<0.5
.rule OL2_C54_ARM OL2_C55_WAIT V(OL2_TICK)>0.5
.rule OL2_C55_WAIT OL2_C55_ARM V(OL2_TICK)<0.5
.rule OL2_C55_ARM OL2_C56_WAIT V(OL2_TICK)>0.5
.rule OL2_C56_WAIT OL2_C56_ARM V(OL2_TICK)<0.5
.rule OL2_C56_ARM OL2_C57_WAIT V(OL2_TICK)>0.5
.rule OL2_C57_WAIT OL2_C57_ARM V(OL2_TICK)<0.5
.rule OL2_C57_ARM OL2_C58_WAIT V(OL2_TICK)>0.5
.rule OL2_C58_WAIT OL2_C58_ARM V(OL2_TICK)<0.5
.rule OL2_C58_ARM OL2_C59_WAIT V(OL2_TICK)>0.5
.rule OL2_C59_WAIT OL2_C59_ARM V(OL2_TICK)<0.5
.rule OL2_C59_ARM OL2_C60_WAIT V(OL2_TICK)>0.5
.rule OL2_C60_WAIT OL2_C60_ARM V(OL2_TICK)<0.5
.rule OL2_C60_ARM OL2_C61_WAIT V(OL2_TICK)>0.5
.rule OL2_C61_WAIT OL2_C61_ARM V(OL2_TICK)<0.5
.rule OL2_C61_ARM OL2_C62_WAIT V(OL2_TICK)>0.5
.rule OL2_C62_WAIT OL2_C62_ARM V(OL2_TICK)<0.5
.rule OL2_C62_ARM OL2_C63_WAIT V(OL2_TICK)>0.5
.rule OL2_C63_WAIT OL2_C63_ARM V(OL2_TICK)<0.5
.rule OL2_C63_ARM OL2_C64_WAIT V(OL2_TICK)>0.5
.rule OL2_C64_WAIT OL2_C64_ARM V(OL2_TICK)<0.5
.rule OL2_C64_ARM OL2_C65_WAIT V(OL2_TICK)>0.5
.rule OL2_C65_WAIT OL2_C65_ARM V(OL2_TICK)<0.5
.rule OL2_C65_ARM OL2_C66_WAIT V(OL2_TICK)>0.5
.rule OL2_C66_WAIT OL2_C66_ARM V(OL2_TICK)<0.5
.rule OL2_C66_ARM OL2_C67_WAIT V(OL2_TICK)>0.5
.rule OL2_C67_WAIT OL2_C67_ARM V(OL2_TICK)<0.5
.rule OL2_C67_ARM OL2_C68_WAIT V(OL2_TICK)>0.5
.rule OL2_C68_WAIT OL2_C68_ARM V(OL2_TICK)<0.5
.rule OL2_C68_ARM OL2_C69_WAIT V(OL2_TICK)>0.5
.rule OL2_C69_WAIT OL2_C69_ARM V(OL2_TICK)<0.5
.rule OL2_C69_ARM OL2_C70_WAIT V(OL2_TICK)>0.5
.rule OL2_C70_WAIT OL2_C70_ARM V(OL2_TICK)<0.5
.rule OL2_C70_ARM OL2_C71_WAIT V(OL2_TICK)>0.5
.rule OL2_C71_WAIT OL2_C71_ARM V(OL2_TICK)<0.5
.rule OL2_C71_ARM OL2_C72_WAIT V(OL2_TICK)>0.5
.rule OL2_C72_WAIT OL2_C72_ARM V(OL2_TICK)<0.5
.rule OL2_C72_ARM OL2_C73_WAIT V(OL2_TICK)>0.5
.rule OL2_C73_WAIT OL2_C73_ARM V(OL2_TICK)<0.5
.rule OL2_C73_ARM OL2_C74_WAIT V(OL2_TICK)>0.5
.rule OL2_C74_WAIT OL2_C74_ARM V(OL2_TICK)<0.5
.rule OL2_C74_ARM OL2_C75_WAIT V(OL2_TICK)>0.5
.rule OL2_C75_WAIT OL2_C75_ARM V(OL2_TICK)<0.5
.rule OL2_C75_ARM OL2_C76_WAIT V(OL2_TICK)>0.5
.rule OL2_C76_WAIT OL2_C76_ARM V(OL2_TICK)<0.5
.rule OL2_C76_ARM OL2_C77_WAIT V(OL2_TICK)>0.5
.rule OL2_C77_WAIT OL2_C77_ARM V(OL2_TICK)<0.5
.rule OL2_C77_ARM OL2_C78_WAIT V(OL2_TICK)>0.5
.rule OL2_C78_WAIT OL2_C78_ARM V(OL2_TICK)<0.5
.rule OL2_C78_ARM OL2_C79_WAIT V(OL2_TICK)>0.5
.rule OL2_C79_WAIT OL2_C79_ARM V(OL2_TICK)<0.5
.rule OL2_C79_ARM OL2_C80_WAIT V(OL2_TICK)>0.5
.rule OL2_C80_WAIT OL2_C80_ARM V(OL2_TICK)<0.5
.rule OL2_C80_ARM OL2_C81_WAIT V(OL2_TICK)>0.5
.rule OL2_C81_WAIT OL2_C81_ARM V(OL2_TICK)<0.5
.rule OL2_C81_ARM OL2_C82_WAIT V(OL2_TICK)>0.5
.rule OL2_C82_WAIT OL2_C82_ARM V(OL2_TICK)<0.5
.rule OL2_C82_ARM OL2_C83_WAIT V(OL2_TICK)>0.5
.rule OL2_C83_WAIT OL2_C83_ARM V(OL2_TICK)<0.5
.rule OL2_C83_ARM OL2_C84_WAIT V(OL2_TICK)>0.5
.rule OL2_C84_WAIT OL2_C84_ARM V(OL2_TICK)<0.5
.rule OL2_C84_ARM OL2_C85_WAIT V(OL2_TICK)>0.5
.rule OL2_C85_WAIT OL2_C85_ARM V(OL2_TICK)<0.5
.rule OL2_C85_ARM OL2_C86_WAIT V(OL2_TICK)>0.5
.rule OL2_C86_WAIT OL2_C86_ARM V(OL2_TICK)<0.5
.rule OL2_C86_ARM OL2_C87_WAIT V(OL2_TICK)>0.5
.rule OL2_C87_WAIT OL2_C87_ARM V(OL2_TICK)<0.5
.rule OL2_C87_ARM OL2_C88_WAIT V(OL2_TICK)>0.5
.rule OL2_C88_WAIT OL2_C88_ARM V(OL2_TICK)<0.5
.rule OL2_C88_ARM OL2_C89_WAIT V(OL2_TICK)>0.5
.rule OL2_C89_WAIT OL2_C89_ARM V(OL2_TICK)<0.5
.rule OL2_C89_ARM OL2_C90_WAIT V(OL2_TICK)>0.5
.rule OL2_C90_WAIT OL2_C90_ARM V(OL2_TICK)<0.5
.rule OL2_C90_ARM OL2_C91_WAIT V(OL2_TICK)>0.5
.rule OL2_C91_WAIT OL2_C91_ARM V(OL2_TICK)<0.5
.rule OL2_C91_ARM OL2_C92_WAIT V(OL2_TICK)>0.5
.rule OL2_C92_WAIT OL2_C92_ARM V(OL2_TICK)<0.5
.rule OL2_C92_ARM OL2_C93_WAIT V(OL2_TICK)>0.5
.rule OL2_C93_WAIT OL2_C93_ARM V(OL2_TICK)<0.5
.rule OL2_C93_ARM OL2_C94_WAIT V(OL2_TICK)>0.5
.rule OL2_C94_WAIT OL2_C94_ARM V(OL2_TICK)<0.5
.rule OL2_C94_ARM OL2_C95_WAIT V(OL2_TICK)>0.5
.rule OL2_C95_WAIT OL2_C95_ARM V(OL2_TICK)<0.5
.rule OL2_C95_ARM OL2_C96_WAIT V(OL2_TICK)>0.5
.rule OL2_C96_WAIT OL2_C96_ARM V(OL2_TICK)<0.5
.rule OL2_C96_ARM OL2_C97_WAIT V(OL2_TICK)>0.5
.rule OL2_C97_WAIT OL2_C97_ARM V(OL2_TICK)<0.5
.rule OL2_C97_ARM OL2_C98_WAIT V(OL2_TICK)>0.5
.rule OL2_C98_WAIT OL2_C98_ARM V(OL2_TICK)<0.5
.rule OL2_C98_ARM OL2_C99_WAIT V(OL2_TICK)>0.5
.rule OL2_C99_WAIT OL2_C99_ARM V(OL2_TICK)<0.5
.rule OL2_C99_ARM OL2_C100_WAIT V(OL2_TICK)>0.5
.rule OL2_C100_WAIT OL2_C100_ARM V(OL2_TICK)<0.5
.rule OL2_C100_ARM OL2_C101_WAIT V(OL2_TICK)>0.5
.rule OL2_C101_WAIT OL2_C101_ARM V(OL2_TICK)<0.5
.rule OL2_C101_ARM OL2_C102_WAIT V(OL2_TICK)>0.5
.rule OL2_C102_WAIT OL2_C102_ARM V(OL2_TICK)<0.5
.rule OL2_C102_ARM OL2_C103_WAIT V(OL2_TICK)>0.5
.rule OL2_C103_WAIT OL2_C103_ARM V(OL2_TICK)<0.5
.rule OL2_C103_ARM OL2_C104_WAIT V(OL2_TICK)>0.5
.rule OL2_C104_WAIT OL2_C104_ARM V(OL2_TICK)<0.5
.rule OL2_C104_ARM OL2_C105_WAIT V(OL2_TICK)>0.5
.rule OL2_C105_WAIT OL2_C105_ARM V(OL2_TICK)<0.5
.rule OL2_C105_ARM OL2_C106_WAIT V(OL2_TICK)>0.5
.rule OL2_C106_WAIT OL2_C106_ARM V(OL2_TICK)<0.5
.rule OL2_C106_ARM OL2_C107_WAIT V(OL2_TICK)>0.5
.rule OL2_C107_WAIT OL2_C107_ARM V(OL2_TICK)<0.5
.rule OL2_C107_ARM OL2_C108_WAIT V(OL2_TICK)>0.5
.rule OL2_C108_WAIT OL2_C108_ARM V(OL2_TICK)<0.5
.rule OL2_C108_ARM OL2_C109_WAIT V(OL2_TICK)>0.5
.rule OL2_C109_WAIT OL2_C109_ARM V(OL2_TICK)<0.5
.rule OL2_C109_ARM OL2_C110_WAIT V(OL2_TICK)>0.5
.rule OL2_C110_WAIT OL2_C110_ARM V(OL2_TICK)<0.5
.rule OL2_C110_ARM OL2_C111_WAIT V(OL2_TICK)>0.5
.rule OL2_C111_WAIT OL2_C111_ARM V(OL2_TICK)<0.5
.rule OL2_C111_ARM OL2_C112_WAIT V(OL2_TICK)>0.5
.rule OL2_C112_WAIT OL2_C112_ARM V(OL2_TICK)<0.5
.rule OL2_C112_ARM OL2_C113_WAIT V(OL2_TICK)>0.5
.rule OL2_C113_WAIT OL2_C113_ARM V(OL2_TICK)<0.5
.rule OL2_C113_ARM OL2_C114_WAIT V(OL2_TICK)>0.5
.rule OL2_C114_WAIT OL2_C114_ARM V(OL2_TICK)<0.5
.rule OL2_C114_ARM OL2_C115_WAIT V(OL2_TICK)>0.5
.rule OL2_C115_WAIT OL2_C115_ARM V(OL2_TICK)<0.5
.rule OL2_C115_ARM OL2_C116_WAIT V(OL2_TICK)>0.5
.rule OL2_C116_WAIT OL2_C116_ARM V(OL2_TICK)<0.5
.rule OL2_C116_ARM OL2_C117_WAIT V(OL2_TICK)>0.5
.rule OL2_C117_WAIT OL2_C117_ARM V(OL2_TICK)<0.5
.rule OL2_C117_ARM OL2_C118_WAIT V(OL2_TICK)>0.5
.rule OL2_C118_WAIT OL2_C118_ARM V(OL2_TICK)<0.5
.rule OL2_C118_ARM OL2_C119_WAIT V(OL2_TICK)>0.5
.rule OL2_C119_WAIT OL2_C119_ARM V(OL2_TICK)<0.5
.rule OL2_C119_ARM OL2_C120_WAIT V(OL2_TICK)>0.5
.rule OL2_C120_WAIT OL2_C120_ARM V(OL2_TICK)<0.5
.rule OL2_C120_ARM OL2_C121_WAIT V(OL2_TICK)>0.5
.rule OL2_C121_WAIT OL2_C121_ARM V(OL2_TICK)<0.5
.rule OL2_C121_ARM OL2_C122_WAIT V(OL2_TICK)>0.5
.rule OL2_C122_WAIT OL2_C122_ARM V(OL2_TICK)<0.5
.rule OL2_C122_ARM OL2_C123_WAIT V(OL2_TICK)>0.5
.rule OL2_C123_WAIT OL2_C123_ARM V(OL2_TICK)<0.5
.rule OL2_C123_ARM OL2_C124_WAIT V(OL2_TICK)>0.5
.rule OL2_C124_WAIT OL2_C124_ARM V(OL2_TICK)<0.5
.rule OL2_C124_ARM OL2_C125_WAIT V(OL2_TICK)>0.5
.rule OL2_C125_WAIT OL2_C125_ARM V(OL2_TICK)<0.5
.rule OL2_C125_ARM OL2_C126_WAIT V(OL2_TICK)>0.5
.rule OL2_C126_WAIT OL2_C126_ARM V(OL2_TICK)<0.5
.rule OL2_C126_ARM OL2_C127_WAIT V(OL2_TICK)>0.5
.rule OL2_C127_WAIT OL2_C127_ARM V(OL2_TICK)<0.5
.rule OL2_C127_ARM OL2_C128_WAIT V(OL2_TICK)>0.5
.rule OL2_C128_WAIT OL2_C128_ARM V(OL2_TICK)<0.5
.rule OL2_C128_ARM OL2_C129_WAIT V(OL2_TICK)>0.5
.rule OL2_C129_WAIT OL2_C129_ARM V(OL2_TICK)<0.5
.rule OL2_C129_ARM OL2_C130_WAIT V(OL2_TICK)>0.5
.rule OL2_C130_WAIT OL2_C130_ARM V(OL2_TICK)<0.5
.rule OL2_C130_ARM OL2_C131_WAIT V(OL2_TICK)>0.5
.rule OL2_C131_WAIT OL2_C131_ARM V(OL2_TICK)<0.5
.rule OL2_C131_ARM OL2_C132_WAIT V(OL2_TICK)>0.5
.rule OL2_C132_WAIT OL2_C132_ARM V(OL2_TICK)<0.5
.rule OL2_C132_ARM OL2_C133_WAIT V(OL2_TICK)>0.5
.rule OL2_C133_WAIT OL2_C133_ARM V(OL2_TICK)<0.5
.rule OL2_C133_ARM OL2_C134_WAIT V(OL2_TICK)>0.5
.rule OL2_C134_WAIT OL2_C134_ARM V(OL2_TICK)<0.5
.rule OL2_C134_ARM OL2_C135_WAIT V(OL2_TICK)>0.5
.rule OL2_C135_WAIT OL2_C135_ARM V(OL2_TICK)<0.5
.rule OL2_C135_ARM OL2_C136_WAIT V(OL2_TICK)>0.5
.rule OL2_C136_WAIT OL2_C136_ARM V(OL2_TICK)<0.5
.rule OL2_C136_ARM OL2_C137_WAIT V(OL2_TICK)>0.5
.rule OL2_C137_WAIT OL2_C137_ARM V(OL2_TICK)<0.5
.rule OL2_C137_ARM OL2_C138_WAIT V(OL2_TICK)>0.5
.rule OL2_C138_WAIT OL2_C138_ARM V(OL2_TICK)<0.5
.rule OL2_C138_ARM OL2_C139_WAIT V(OL2_TICK)>0.5
.rule OL2_C139_WAIT OL2_C139_ARM V(OL2_TICK)<0.5
.rule OL2_C139_ARM OL2_C140_WAIT V(OL2_TICK)>0.5
.rule OL2_C140_WAIT OL2_C140_ARM V(OL2_TICK)<0.5
.rule OL2_C140_ARM OL2_C141_WAIT V(OL2_TICK)>0.5
.rule OL2_C141_WAIT OL2_C141_ARM V(OL2_TICK)<0.5
.rule OL2_C141_ARM OL2_C142_WAIT V(OL2_TICK)>0.5
.rule OL2_C142_WAIT OL2_C142_ARM V(OL2_TICK)<0.5
.rule OL2_C142_ARM OL2_C143_WAIT V(OL2_TICK)>0.5
.rule OL2_C143_WAIT OL2_C143_ARM V(OL2_TICK)<0.5
.rule OL2_C143_ARM OL2_C144_WAIT V(OL2_TICK)>0.5
.rule OL2_C144_WAIT OL2_C144_ARM V(OL2_TICK)<0.5
.rule OL2_C144_ARM OL2_C145_WAIT V(OL2_TICK)>0.5
.rule OL2_C145_WAIT OL2_C145_ARM V(OL2_TICK)<0.5
.rule OL2_C145_ARM OL2_C146_WAIT V(OL2_TICK)>0.5
.rule OL2_C146_WAIT OL2_C146_ARM V(OL2_TICK)<0.5
.rule OL2_C146_ARM OL2_C147_WAIT V(OL2_TICK)>0.5
.rule OL2_C147_WAIT OL2_C147_ARM V(OL2_TICK)<0.5
.rule OL2_C147_ARM OL2_C148_WAIT V(OL2_TICK)>0.5
.rule OL2_C148_WAIT OL2_C148_ARM V(OL2_TICK)<0.5
.rule OL2_C148_ARM OL2_C149_WAIT V(OL2_TICK)>0.5
.rule OL2_C149_WAIT OL2_C149_ARM V(OL2_TICK)<0.5
.rule OL2_C149_ARM OL2_C150_WAIT V(OL2_TICK)>0.5
.rule OL2_C150_WAIT OL2_C150_ARM V(OL2_TICK)<0.5
.rule OL2_C150_ARM OL2_C151_WAIT V(OL2_TICK)>0.5
.rule OL2_C151_WAIT OL2_C151_ARM V(OL2_TICK)<0.5
.rule OL2_C151_ARM OL2_C152_WAIT V(OL2_TICK)>0.5
.rule OL2_C152_WAIT OL2_C152_ARM V(OL2_TICK)<0.5
.rule OL2_C152_ARM OL2_C153_WAIT V(OL2_TICK)>0.5
.rule OL2_C153_WAIT OL2_C153_ARM V(OL2_TICK)<0.5
.rule OL2_C153_ARM OL2_C154_WAIT V(OL2_TICK)>0.5
.rule OL2_C154_WAIT OL2_C154_ARM V(OL2_TICK)<0.5
.rule OL2_C154_ARM OL2_C155_WAIT V(OL2_TICK)>0.5
.rule OL2_C155_WAIT OL2_C155_ARM V(OL2_TICK)<0.5
.rule OL2_C155_ARM OL2_C156_WAIT V(OL2_TICK)>0.5
.rule OL2_C156_WAIT OL2_C156_ARM V(OL2_TICK)<0.5
.rule OL2_C156_ARM OL2_C157_WAIT V(OL2_TICK)>0.5
.rule OL2_C157_WAIT OL2_C157_ARM V(OL2_TICK)<0.5
.rule OL2_C157_ARM OL2_C158_WAIT V(OL2_TICK)>0.5
.rule OL2_C158_WAIT OL2_C158_ARM V(OL2_TICK)<0.5
.rule OL2_C158_ARM OL2_C159_WAIT V(OL2_TICK)>0.5
.rule OL2_C159_WAIT OL2_C159_ARM V(OL2_TICK)<0.5
.rule OL2_C159_ARM OL2_C160_WAIT V(OL2_TICK)>0.5
.rule OL2_C160_WAIT OL2_C160_ARM V(OL2_TICK)<0.5
.rule OL2_C160_ARM OL2_C161_WAIT V(OL2_TICK)>0.5
.rule OL2_C161_WAIT OL2_C161_ARM V(OL2_TICK)<0.5
.rule OL2_C161_ARM OL2_C162_WAIT V(OL2_TICK)>0.5
.rule OL2_C162_WAIT OL2_C162_ARM V(OL2_TICK)<0.5
.rule OL2_C162_ARM OL2_C163_WAIT V(OL2_TICK)>0.5
.rule OL2_C163_WAIT OL2_C163_ARM V(OL2_TICK)<0.5
.rule OL2_C163_ARM OL2_C164_WAIT V(OL2_TICK)>0.5
.rule OL2_C164_WAIT OL2_C164_ARM V(OL2_TICK)<0.5
.rule OL2_C164_ARM OL2_C165_WAIT V(OL2_TICK)>0.5
.rule OL2_C165_WAIT OL2_C165_ARM V(OL2_TICK)<0.5
.rule OL2_C165_ARM OL2_C166_WAIT V(OL2_TICK)>0.5
.rule OL2_C166_WAIT OL2_C166_ARM V(OL2_TICK)<0.5
.rule OL2_C166_ARM OL2_C167_WAIT V(OL2_TICK)>0.5
.rule OL2_C167_WAIT OL2_C167_ARM V(OL2_TICK)<0.5
.rule OL2_C167_ARM OL2_C168_WAIT V(OL2_TICK)>0.5
.rule OL2_C168_WAIT OL2_C168_ARM V(OL2_TICK)<0.5
.rule OL2_C168_ARM OL2_C169_WAIT V(OL2_TICK)>0.5
.rule OL2_C169_WAIT OL2_C169_ARM V(OL2_TICK)<0.5
.rule OL2_C169_ARM OL2_C170_WAIT V(OL2_TICK)>0.5
.rule OL2_C170_WAIT OL2_C170_ARM V(OL2_TICK)<0.5
.rule OL2_C170_ARM OL2_C171_WAIT V(OL2_TICK)>0.5
.rule OL2_C171_WAIT OL2_C171_ARM V(OL2_TICK)<0.5
.rule OL2_C171_ARM OL2_C172_WAIT V(OL2_TICK)>0.5
.rule OL2_C172_WAIT OL2_C172_ARM V(OL2_TICK)<0.5
.rule OL2_C172_ARM OL2_C173_WAIT V(OL2_TICK)>0.5
.rule OL2_C173_WAIT OL2_C173_ARM V(OL2_TICK)<0.5
.rule OL2_C173_ARM OL2_C174_WAIT V(OL2_TICK)>0.5
.rule OL2_C174_WAIT OL2_C174_ARM V(OL2_TICK)<0.5
.rule OL2_C174_ARM OL2_C175_WAIT V(OL2_TICK)>0.5
.rule OL2_C175_WAIT OL2_C175_ARM V(OL2_TICK)<0.5
.rule OL2_C175_ARM OL2_C176_WAIT V(OL2_TICK)>0.5
.rule OL2_C176_WAIT OL2_C176_ARM V(OL2_TICK)<0.5
.rule OL2_C176_ARM OL2_C177_WAIT V(OL2_TICK)>0.5
.rule OL2_C177_WAIT OL2_C177_ARM V(OL2_TICK)<0.5
.rule OL2_C177_ARM OL2_C178_WAIT V(OL2_TICK)>0.5
.rule OL2_C178_WAIT OL2_C178_ARM V(OL2_TICK)<0.5
.rule OL2_C178_ARM OL2_C179_WAIT V(OL2_TICK)>0.5
.rule OL2_C179_WAIT OL2_C179_ARM V(OL2_TICK)<0.5
.rule OL2_C179_ARM OL2_C180_WAIT V(OL2_TICK)>0.5
.rule OL2_C180_WAIT OL2_C180_ARM V(OL2_TICK)<0.5
.rule OL2_C180_ARM OL2_C181_WAIT V(OL2_TICK)>0.5
.rule OL2_C181_WAIT OL2_C181_ARM V(OL2_TICK)<0.5
.rule OL2_C181_ARM OL2_C182_WAIT V(OL2_TICK)>0.5
.rule OL2_C182_WAIT OL2_C182_ARM V(OL2_TICK)<0.5
.rule OL2_C182_ARM OL2_C183_WAIT V(OL2_TICK)>0.5
.rule OL2_C183_WAIT OL2_C183_ARM V(OL2_TICK)<0.5
.rule OL2_C183_ARM OL2_C184_WAIT V(OL2_TICK)>0.5
.rule OL2_C184_WAIT OL2_C184_ARM V(OL2_TICK)<0.5
.rule OL2_C184_ARM OL2_C185_WAIT V(OL2_TICK)>0.5
.rule OL2_C185_WAIT OL2_C185_ARM V(OL2_TICK)<0.5
.rule OL2_C185_ARM OL2_C186_WAIT V(OL2_TICK)>0.5
.rule OL2_C186_WAIT OL2_C186_ARM V(OL2_TICK)<0.5
.rule OL2_C186_ARM OL2_C187_WAIT V(OL2_TICK)>0.5
.rule OL2_C187_WAIT OL2_C187_ARM V(OL2_TICK)<0.5
.rule OL2_C187_ARM OL2_C188_WAIT V(OL2_TICK)>0.5
.rule OL2_C188_WAIT OL2_C188_ARM V(OL2_TICK)<0.5
.rule OL2_C188_ARM OL2_C189_WAIT V(OL2_TICK)>0.5
.rule OL2_C189_WAIT OL2_C189_ARM V(OL2_TICK)<0.5
.rule OL2_C189_ARM OL2_C190_WAIT V(OL2_TICK)>0.5
.rule OL2_C190_WAIT OL2_C190_ARM V(OL2_TICK)<0.5
.rule OL2_C190_ARM OL2_C191_WAIT V(OL2_TICK)>0.5
.rule OL2_C191_WAIT OL2_C191_ARM V(OL2_TICK)<0.5
.rule OL2_C191_ARM OL2_C192_WAIT V(OL2_TICK)>0.5
.rule OL2_C192_WAIT OL2_C192_ARM V(OL2_TICK)<0.5
.rule OL2_C192_ARM OL2_C193_WAIT V(OL2_TICK)>0.5
.rule OL2_C193_WAIT OL2_C193_ARM V(OL2_TICK)<0.5
.rule OL2_C193_ARM OL2_C194_WAIT V(OL2_TICK)>0.5
.rule OL2_C194_WAIT OL2_C194_ARM V(OL2_TICK)<0.5
.rule OL2_C194_ARM OL2_C195_WAIT V(OL2_TICK)>0.5
.rule OL2_C195_WAIT OL2_C195_ARM V(OL2_TICK)<0.5
.rule OL2_C195_ARM OL2_C196_WAIT V(OL2_TICK)>0.5
.rule OL2_C196_WAIT OL2_C196_ARM V(OL2_TICK)<0.5
.rule OL2_C196_ARM OL2_C197_WAIT V(OL2_TICK)>0.5
.rule OL2_C197_WAIT OL2_C197_ARM V(OL2_TICK)<0.5
.rule OL2_C197_ARM OL2_C198_WAIT V(OL2_TICK)>0.5
.rule OL2_C198_WAIT OL2_C198_ARM V(OL2_TICK)<0.5
.rule OL2_C198_ARM OL2_C199_WAIT V(OL2_TICK)>0.5
.rule OL2_C199_WAIT OL2_C199_ARM V(OL2_TICK)<0.5
.rule OL2_C199_ARM OL2_C200_WAIT V(OL2_TICK)>0.5
.rule OL2_C200_WAIT OL2_C200_ARM V(OL2_TICK)<0.5

.output (OL2_COUNT) state
.endmach
ROL2_COUNT OL2_COUNT 0 1k

*====================================================================
* MACHINE OUTPUT READOUT (1V for logic high)
*====================================================================

RREQ1L REQ1L 0 1k
RREQ1H REQ1H 0 1k
RREQ2L REQ2L 0 1k
RREQ2H REQ2H 0 1k
RREQ3L REQ3L 0 1k
RREQ3H REQ3H 0 1k

RMACHINE_STATE MACHINE_STATE 0 1k


*====================================================================
* AC HALF-WAVE GATE REQUEST MAPPER -- NO FSM DECODER CHANGES
*
* Positive half: NREQxH=REQxH and NREQxL=REQxL.
* Negative half: NREQxH=REQxL and NREQxL=REQxH.
* Mapping precedes interlocked dead-time, so polarity reversal cannot
* bypass the complementary gate timing checks.
*====================================================================
B_NREQ1H NREQ1H 0 V=if(V(AC_NEG)>0.5,V(REQ1L),V(REQ1H))
B_NREQ1L NREQ1L 0 V=if(V(AC_NEG)>0.5,V(REQ1H),V(REQ1L))
B_NREQ2H NREQ2H 0 V=if(V(AC_NEG)>0.5,V(REQ2L),V(REQ2H))
B_NREQ2L NREQ2L 0 V=if(V(AC_NEG)>0.5,V(REQ2H),V(REQ2L))
B_NREQ3H NREQ3H 0 V=if(V(AC_NEG)>0.5,V(REQ3L),V(REQ3H))
B_NREQ3L NREQ3L 0 V=if(V(AC_NEG)>0.5,V(REQ3H),V(REQ3L))

*====================================================================
* DEAD-TIME
*====================================================================

B_DRV1H DRV1H 0 V=if(V(AC_ACTIVE)>0.5 & V(NREQ1H)>0.5&delay(V(NREQ1L),{TDT})<0.5,1,0)
B_DRV1L DRV1L 0 V=if(V(AC_ACTIVE)>0.5 & V(NREQ1L)>0.5&delay(V(NREQ1H),{TDT})<0.5,1,0)

B_DRV2H DRV2H 0 V=if(V(AC_ACTIVE)>0.5 & V(NREQ2H)>0.5&delay(V(NREQ2L),{TDT})<0.5,1,0)
B_DRV2L DRV2L 0 V=if(V(AC_ACTIVE)>0.5 & V(NREQ2L)>0.5&delay(V(NREQ2H),{TDT})<0.5,1,0)

B_DRV3H DRV3H 0 V=if(V(AC_ACTIVE)>0.5 & V(NREQ3H)>0.5&delay(V(NREQ3L),{TDT})<0.5,1,0)
B_DRV3L DRV3L 0 V=if(V(AC_ACTIVE)>0.5 & V(NREQ3L)>0.5&delay(V(NREQ3H),{TDT})<0.5,1,0)

*====================================================================
* GATE DRIVERS SIGNAL READOUT (1V for logic high)
*====================================================================

R1H_DISP DRV1H 0 1k
R1L_DISP DRV1L 0 1k
R2H_DISP DRV2H 0 1k
R2L_DISP DRV2L 0 1k
R3H_DISP DRV3H 0 1k
R3L_DISP DRV3L 0 1k


*====================================================================
* GATE DRIVERS
*====================================================================

A1H DRV1H 0 0 0 0 0 OUT1H 0 BUF Vhigh=5.5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}
A1L DRV1L 0 0 0 0 0 OUT1L 0 BUF Vhigh=5.5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}

A2H DRV2H 0 0 0 0 0 OUT2H 0 BUF Vhigh=5.5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}
A2L DRV2L 0 0 0 0 0 OUT2L 0 BUF Vhigh=5.5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}

A3H DRV3H 0 0 0 0 0 OUT3H 0 BUF Vhigh=5.5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}
A3L DRV3L 0 0 0 0 0 OUT3L 0 BUF Vhigh=5.5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}


*====================================================================
* FLOATING GATE DRIVERS
*====================================================================

BG1H G1H S1H V=V(OUT1H)
BG1L G1L 0 V=V(OUT1L)

BG2H G2H S2H V=V(OUT2H)
BG2L G2L S2L V=V(OUT2L)

BG3H G3H SWN V=V(OUT3H)
BG3L G3L S3L V=V(OUT3L)
