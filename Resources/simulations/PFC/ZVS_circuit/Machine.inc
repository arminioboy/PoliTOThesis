*====================================================================
* Machine.inc
*====================================================================
* EVENT-BASED 3-PHASE / 6-FET CONTROLLER
*
* ARCHITECTURE
*     Event based. No predefined switching frequency.
*
* CURRENT REFERENCE / EVENTS
*     REF_EVT = ISENSE crossing upward through IREF
*     ZVS_EVT = ISENSE crossing downward through I_ZVS
*
* OPERATING REGIONS
*     R0 = 0 L-FET ON  (H-region)
*     R1 = 1 L-FET ON  {L1, L2, L3}
*     R2 = 2 L-FET ON  {L12, L23, L31}
*     R3 = 3 L-FET ON  {L123}
*
* PHASE INDEX
*     phase 1 -> phase 2 -> phase 3 -> phase 1 -> ...
*
* IMPORTANT
*     The phase index is independent of the number of L-FETs ON.
*     Therefore the same electrical R3 output pattern (all L ON)
*     exists in three internal states: L123_P1, L123_P2, L123_P3.
*     These states determine which phase is commutated on the next REF
*     event, preserving the 1 -> 2 -> 3 phase progression.
*
* RESET
*     1L + 2L + 3L ON
*     Initial phase = 1
*
* GATE DRIVE
*     Internal OUTxH/L are 0/5 V logic/power gate commands.
*     The external schematic gate networks provide the gate-current
*     limiting / asymmetric turn-on-turn-off resistance paths.
*
*====================================================================


*====================================================================
* PARAMETERS
*====================================================================

.param RSENSE=1m
.param I_ZVS=1u
.param TDT=17n
.param T_RISE=6.5n
.param T_FALL=4.5n
.param T_EVENT=2n
.param T_ARM=100n


*====================================================================
* CURRENT SENSE
*====================================================================

B_ISENSE ISENSE 0 V=V(CS_P,CS_N)/RSENSE


*====================================================================
* ZVS THRESHOLD DISPLAY
*
* ZVS_SIG is only a display node.
* The real comparator is B_ZVS_CMP below.
*====================================================================

B_ZVS_DISPLAY ZVS_SIG 0 V={I_ZVS}


*====================================================================
* REF COMPARATOR
*
* IREF = V(VREF)
*
* Therefore:
*     1 V = 1 A
*
* REF_CMP = 1 when:
*     ISENSE > IREF
*
* Its rising edge is the required upward crossing of ISENSE through
* the instantaneous current reference IREF.
*====================================================================

B_REF_CMP REF_CMP 0 V=if(V(ISENSE)>V(VREF),1,0)


*====================================================================
* ZVS COMPARATOR
*
* ZVS_CMP = 1 when:
*     ISENSE < I_ZVS
*
* Its rising edge corresponds to ISENSE crossing downward through
* I_ZVS.
*====================================================================

B_ZVS_CMP ZVS_CMP 0 V=if(V(ISENSE)<{I_ZVS},1,0)


*====================================================================
* REF EVENT GENERATOR
*
* Generates a finite positive pulse only at a LOW->HIGH transition
* of REF_CMP.
*
* The initial comparator condition is ignored before T_ARM.
*====================================================================

B_REF_EVT REF_EVT 0 V=if(time>{T_ARM}&V(REF_CMP)>0.5&delay(V(REF_CMP),{T_EVENT})<0.5,1,0)


*====================================================================
* ZVS EVENT GENERATOR
*
* Generates a finite positive pulse only at a LOW->HIGH transition
* of ZVS_CMP.
*
* The initial comparator condition is ignored before T_ARM.
*====================================================================

B_ZVS_EVT ZVS_EVT 0 V=if(time>{T_ARM}&V(ZVS_CMP)>0.5&delay(V(ZVS_CMP),{T_EVENT})<0.5,1,0)


*====================================================================
* STATE MACHINE
*====================================================================
*
* The machine has two logical coordinates:
*
*     1) OPERATING REGION = number of L-FETs that are ON
*
*        R0 : 0 L-FET ON   -> H1/H2/H3
*        R1 : 1 L-FET ON   -> L1/L2/L3
*        R2 : 2 L-FET ON   -> L12/L23/L31
*        R3 : 3 L-FET ON   -> L123_P1/L123_P2/L123_P3
*
*     2) PHASE = 1, 2, 3
*
*        The phase advances cyclically 1 -> 2 -> 3 -> 1.
*
* ZVS increases the number of L-FETs ON while keeping the same phase:
*
*     H1 -> L1 -> L12 -> L123_P1
*     H2 -> L2 -> L23 -> L123_P2
*     H3 -> L3 -> L31 -> L123_P3
*
* REF decreases the number of L-FETs ON and advances the phase:
*
*     H1  -> H2  -> H3  -> H1
*     L1  -> H2  -> H3  -> H1
*     L12 -> L2  -> H3  -> H1  (through the corresponding path)
*     L23 -> L3  -> H1
*     L31 -> L1  -> H2
*
* In R3, all L-FETs have identical electrical state, so the phase is
* stored explicitly in three internal states:
*
*     L123_P1 --REF--> L23  (remove 1L, turn 1H ON)
*     L123_P2 --REF--> L31  (remove 2L, turn 2H ON)
*     L123_P3 --REF--> L12  (remove 3L, turn 3H ON)
*
* This is what makes the phase progression explicit also in the
* three-L-FET operating region.
*
* Every event transition first enters a WAIT state.  The destination
* output pattern is already requested in the WAIT state; the 17 ns
* complementary dead-time is enforced by the driver stage below.
*====================================================================

.machine 200p


*====================================================================
* FUNCTIONAL STATES
*====================================================================
*
* 0   RESET_ALL_L   = R3, phase 1 (startup state)
*
* R0:  1 H1          = phase 1
*      2 H2          = phase 2
*      3 H3          = phase 3
*
* R1:  4 L1          = phase 1
*      5 L2          = phase 2
*      6 L3          = phase 3
*
* R2:  7 L12         = phase 1
*      8 L23         = phase 2
*      9 L31         = phase 3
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
* RESET
*====================================================================
*
* Electrical pattern:
*     1L + 2L + 3L ON
*     all H-FETs OFF
*
* Internal phase = 1.
*
* Only REF can leave the reset state.
*
* First REF commutates phase 1:
*     1L OFF
*     1H ON
*     RESET_ALL_L -> L23
*
*====================================================================

.rule RESET_ALL_L W_RESET_REF V(REF_EVT)>0.5
.rule W_RESET_REF L23 V(REF_EVT)<0.5


*====================================================================
* REGION R0 : 0 L-FET ON
*
* H1/H2/H3 have the same electrical gate pattern:
*     1H + 2H + 3H ON
*     1L + 2L + 3L OFF
*
* Their internal state stores the phase index.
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
* REGION R1 : EXACTLY 1 L-FET ON
*
* State/output patterns:
*
*     L1 : 1L ON, 1H OFF, 2H ON, 3H ON
*     L2 : 2L ON, 2H OFF, 1H ON, 3H ON
*     L3 : 3L ON, 3H OFF, 1H ON, 2H ON
*
* Thus every Hx/Lx pair remains complementary.
*
* ZVS increases the region while preserving phase:
*     L1 -> L12
*     L2 -> L23
*     L3 -> L31
*
* REF returns to R0 and advances phase:
*     L1 -> H2
*     L2 -> H3
*     L3 -> H1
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
* REGION R2 : EXACTLY 2 L-FET ON
*
* State/output patterns:
*
*     L12 : 1L + 2L ON, 1H + 2H OFF, 3H ON
*     L23 : 2L + 3L ON, 2H + 3H OFF, 1H ON
*     L31 : 3L + 1L ON, 3H + 1H OFF, 2H ON
*
* Phase sequence:
*     L12 (phase 1) -> L23 (phase 2) -> L31 (phase 3) -> L12
*
* ZVS increases to R3 without changing the phase index.
* REF decreases to R1 and advances the phase index.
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
* REGION R3 : ALL 3 L-FETs ON
*
* Electrical output pattern is identical for the three internal phase
* states:
*
*     1L + 2L + 3L ON
*     1H + 2H + 3H OFF
*
* The internal state nevertheless stores the phase to be commutated by
* the next REF event.  This prevents the controller from always
* removing 1L first and thereby losing the 1 -> 2 -> 3 phase advance.
*
*     L123_P1 --REF--> L23   (remove 1L, turn 1H ON)
*     L123_P2 --REF--> L31   (remove 2L, turn 2H ON)
*     L123_P3 --REF--> L12   (remove 3L, turn 3H ON)
*
* There is no ZVS transition in R3 because all three L-FETs are
* already ON.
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
* OUTPUT DECODE
*
* Each output is derived from the electrical state that belongs to the
* current functional state or to the destination of the active WAIT
* state.
*
* Hx/Lx complementarity is therefore guaranteed by construction:
*
*     H1 ON <=> 1L OFF
*     H2 ON <=> 2L OFF
*     H3 ON <=> 3L OFF
*
* The three L-FET operating regions are therefore explicit in the
* decoder:
*
*     R1 = exactly one L output active
*     R2 = exactly two L outputs active
*     R3 = all three L outputs active
*
*====================================================================


*====================================================================
* 1L
*
* ON in R3, L1, L12 and L31, plus WAIT states whose destination
* contains 1L.
*====================================================================

.output (REQ1L) state==0|state==4|state==7|state==9|state==10|state==11|state==12|state==22|state==28|state==32|state==34|state==36|state==37|state==38|state==40|state==41


*====================================================================
* 1H
*
* ON in all H states and in states where 1L is OFF, including the
* complementary positions of L2/L3/L23 and the relevant WAIT states.
*====================================================================

.output (REQ1H) state==1|state==2|state==3|state==5|state==6|state==8|state==20|state==21|state==23|state==24|state==25|state==26|state==27|state==29|state==30|state==31|state==33|state==35|state==39


*====================================================================
* 2L
*====================================================================

.output (REQ2L) state==0|state==5|state==7|state==8|state==10|state==11|state==12|state==20|state==24|state==28|state==30|state==33|state==34|state==36|state==38|state==39|state==41


*====================================================================
* 2H
*
* ON in all H states and in the complementary positions of L1/L3/L31.
*====================================================================

.output (REQ2H) state==1|state==2|state==3|state==4|state==6|state==9|state==21|state==22|state==23|state==25|state==26|state==27|state==29|state==31|state==32|state==35|state==37|state==40


*====================================================================
* 3L
*====================================================================

.output (REQ3L) state==0|state==6|state==8|state==9|state==10|state==11|state==12|state==20|state==26|state==30|state==32|state==34|state==35|state==36|state==38|state==39|state==40


*====================================================================
* 3H
*
* ON in all H states and in the complementary positions of L1/L2/L12.
*====================================================================

.output (REQ3H) state==1|state==2|state==3|state==4|state==5|state==7|state==21|state==22|state==23|state==24|state==25|state==27|state==28|state==29|state==31|state==33|state==37|state==41


*====================================================================
* EXPLICIT OPERATING-REGION READOUTS
*
* These nodes are diagnostic signals and do not participate in the
* control loop. They make the three L-FET operating regions directly
* observable in LTspice:
*
*     REGION_R1 = exactly 1 L-FET ON
*     REGION_R2 = exactly 2 L-FETs ON
*     REGION_R3 = all 3 L-FETs ON
*
* A separate R0_H node identifies the all-H state.
*====================================================================

.output (R0_H) state==1|state==2|state==3|state==21|state==23|state==25|state==27|state==29|state==31
.output (REGION_R1) state==4|state==5|state==6|state==22|state==24|state==26|state==33|state==35|state==37
.output (REGION_R2) state==7|state==8|state==9|state==28|state==30|state==32|state==39|state==40|state==41
.output (REGION_R3) state==0|state==10|state==11|state==12|state==34|state==36|state==38


*====================================================================
* EXPLICIT PHASE READOUTS
*
* PHASE_n indicates the phase carried by the current functional state
* or its WAIT-state destination.
*
*     PHASE_1 -> L1/L12/L123_P1/H1 path
*     PHASE_2 -> L2/L23/L123_P2/H2 path
*     PHASE_3 -> L3/L31/L123_P3/H3 path
*====================================================================

.output (PHASE_1) state==0|state==1|state==4|state==7|state==10|state==22|state==25|state==28|state==31|state==34|state==37|state==41
.output (PHASE_2) state==2|state==5|state==8|state==11|state==20|state==21|state==24|state==27|state==30|state==33|state==36|state==39
.output (PHASE_3) state==3|state==6|state==9|state==12|state==23|state==26|state==29|state==32|state==35|state==38|state==40


*====================================================================
* MACHINE STATE READOUT
*====================================================================

.output (MACHINE_STATE) state

.endmach
*====================================================================
* MACHINE OUTPUT READOUT
*
* Each .output is implemented as a current source by LTspice, so the
* resistors below provide the required readout impedances and make the
* machine signals directly plottable as voltages.
*====================================================================

RREQ1L REQ1L 0 1k
RREQ1H REQ1H 0 1k
RREQ2L REQ2L 0 1k
RREQ2H REQ2H 0 1k
RREQ3L REQ3L 0 1k
RREQ3H REQ3H 0 1k

RR0_H R0_H 0 1k
RREGION_R1 REGION_R1 0 1k
RREGION_R2 REGION_R2 0 1k
RREGION_R3 REGION_R3 0 1k

RPHASE_1 PHASE_1 0 1k
RPHASE_2 PHASE_2 0 1k
RPHASE_3 PHASE_3 0 1k

RMACHINE_STATE MACHINE_STATE 0 1k


*====================================================================
* DEAD-TIME / COMPLEMENTARY INTERLOCK
*
* 17 ns between the turn-off request of one device and the turn-on
* request of its complementary device.
*
* Because the decoder itself never requests Hx and Lx simultaneously
* in a valid functional pattern, these equations implement the actual
* non-overlap interval during each commutation.
*====================================================================

B_DRV1H DRV1H 0 V=if(V(REQ1H)>0.5&delay(V(REQ1L),{TDT})<0.5,1,0)
B_DRV1L DRV1L 0 V=if(V(REQ1L)>0.5&delay(V(REQ1H),{TDT})<0.5,1,0)

B_DRV2H DRV2H 0 V=if(V(REQ2H)>0.5&delay(V(REQ2L),{TDT})<0.5,1,0)
B_DRV2L DRV2L 0 V=if(V(REQ2L)>0.5&delay(V(REQ2H),{TDT})<0.5,1,0)

B_DRV3H DRV3H 0 V=if(V(REQ3H)>0.5&delay(V(REQ3L),{TDT})<0.5,1,0)
B_DRV3L DRV3L 0 V=if(V(REQ3L)>0.5&delay(V(REQ3H),{TDT})<0.5,1,0)


*====================================================================
* 5 V GATE BUFFER
*
* EPC2304 requires 5 V VGS.
*====================================================================

A1H DRV1H 0 0 0 0 0 OUT1H 0 BUF Vhigh=5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}
A1L DRV1L 0 0 0 0 0 OUT1L 0 BUF Vhigh=5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}

A2H DRV2H 0 0 0 0 0 OUT2H 0 BUF Vhigh=5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}
A2L DRV2L 0 0 0 0 0 OUT2L 0 BUF Vhigh=5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}

A3H DRV3H 0 0 0 0 0 OUT3H 0 BUF Vhigh=5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}
A3L DRV3L 0 0 0 0 0 OUT3L 0 BUF Vhigh=5 Vlow=0 Ref=0.5 Trise={T_RISE} Tfall={T_FALL}


*====================================================================
* FLOATING GATE-SOURCE OUTPUTS
*
* These are the logic-to-gate voltage sources referenced to each
* physical switch source node. The external netlist then connects the
* corresponding OUTxH/L signals to the asymmetric resistor/diode gate
* networks used to limit and shape gate current.
*====================================================================

BG1H G1H S1H V=V(OUT1H)
BG1L G1L 0 V=V(OUT1L)

BG2H G2H S2H V=V(OUT2H)
BG2L G2L S2L V=V(OUT2L)

BG3H G3H S3H V=V(OUT3H)
BG3L G3L S3L V=V(OUT3L)


*====================================================================
* END
*====================================================================
