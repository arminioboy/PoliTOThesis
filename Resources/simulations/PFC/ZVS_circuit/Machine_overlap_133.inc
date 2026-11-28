*====================================================================
* PARAMETERS
*
* RSENSE: current sensor impedance
* I_ZVS: zvs current thresold, currently does not work for negatives currents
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
* 133V OVERLAP EXPERIMENT - controlled 0/133 and 133/266 pairs
*
* Operates only near the first level boundary. The normal FSM is
* unchanged outside this mode. Overlap commutations may be hard-switched.
*
* OL_USE_VEQ = 0 : sense Vin (V(L)); 1 : sense Veq of the iTCM branch.
* OL_ENTRY_BAND is a half-width, centered on Vo/3.
* OL_REARM_BAND > OL_ENTRY_BAND prevents repeated triggering.
* OL_CYCLES can be set from 1 to 20; one cycle includes both bands.
* OL_MIDTIME applies to 133V holding states.
* OL_MIN_TIME prevents a second command before previous dead time.
* OL_MAX_TIME bounds the current-threshold waits at 0V and 266V.
*====================================================================
.param OL_ENABLE=1
.param OL_USE_VEQ=1
.param OL_CENTER={Vo/3}
.param OL_ENTRY_BAND=6
.param OL_REARM_BAND=15
.param OL_CYCLES=20
.param OL_MIDTIME=200n
.param OL_MIN_TIME=120n
.param OL_MAX_TIME=2u
.param OL_EDGE=8n
.param OL_TICK_DELAY=5n

* Equivalent voltage where the leg-current slope is zero:
* di_leg/dt = (1/Lg + 1/Lb)*(Veq - V(SWN)), ignoring Rser.
B_OL_VEQ OL_VEQ 0 V=(2.7*V(L)+13.7*V(LC))/16.4
B_OL_MON OL_MON 0 V=if({OL_USE_VEQ}>0.5,V(OL_VEQ),V(L))
B_OL_WINDOW OL_WINDOW 0 V=if({OL_ENABLE}>0.5 & V(L)>0 & abs(V(OL_MON)-{OL_CENTER})<{OL_ENTRY_BAND},1,0)

* Timer resets at every global power-FSM state change.
B_OL_CHANGE OL_CHANGE 0 V=if(abs(V(MACHINE_STATE)-delay(V(MACHINE_STATE),{OL_EDGE}))>0.5,1,0)
B_OL_AGE OL_AGE 0 V=idt(1,0,V(OL_CHANGE)>0.5)
B_OL_AGE_US OL_AGE_US 0 V=1e6*V(OL_AGE)

* Every return from 266 V to a 133 V LOW-band state completes
* one whole 0/133 -> 133/266 overlap pair.
B_OL_TICK OL_TICK 0 V=if((V(MACHINE_STATE)>49.5 & V(MACHINE_STATE)<52.5) & (delay(V(MACHINE_STATE),{OL_TICK_DELAY})>62.5 & delay(V(MACHINE_STATE),{OL_TICK_DELAY})<65.5),1,0)

* The counter is rearmed only AFTER leaving overlap and AFTER the
* monitored voltage has moved outside the wider reset band.
B_OL_REARM OL_REARM 0 V=if(V(MACHINE_STATE)<20 & V(OL_COUNT)>0.5 & abs(V(OL_MON)-{OL_CENTER})>{OL_REARM_BAND},1,0)

*====================================================================
* CURRENT SENSE
*====================================================================

B_ISENSE ISENSE 0 V=V(CS_P,CS_N)/RSENSE


*====================================================================
* WATCHDOG (EXPERIMENTAL)
*====================================================================

B_WD_CHANGE WD_CHANGE 0 V=if(abs(V(MACHINE_STATE)-delay(V(MACHINE_STATE),{T_WD_EDGE}))>0.5,1,0)
B_WD_AGE WD_AGE 0 V=idt(1,0,V(WD_CHANGE)>0.5)
B_WD_EXPIRED WD_EXPIRED 0 V=if({WD_ENABLE}>0.5 & V(WD_AGE)>={T_WD} & V(MACHINE_STATE)<20,1,0)

B_WD_REF WD_REF 0 V=if(V(WD_EXPIRED)>0.5 & (V(MACHINE_STATE)<0.5 | (V(MACHINE_STATE)>9.5 & V(MACHINE_STATE)<12.5) | (V(MACHINE_STATE)>3.5 & V(MACHINE_STATE)<9.5 & V(ISENSE)>=0)),1,0)
B_WD_ZVS WD_ZVS 0 V=if(V(WD_EXPIRED)>0.5 & ((V(MACHINE_STATE)>0.5 & V(MACHINE_STATE)<3.5) | (V(MACHINE_STATE)>3.5 & V(MACHINE_STATE)<9.5 & V(ISENSE)<0)),1,0)

* Display age in microseconds as V(WD_US), for convenient plotting.
B_WD_US WD_US 0 V=1e6*V(WD_AGE)

*====================================================================
* REF EVENT GENERATOR
*====================================================================

B_REF_CMP REF_CMP 0 V=if(V(ISENSE)>V(VREF),1,0)
B_REF_EVT REF_EVT 0 V=if((V(REF_CMP)>0.5&delay(V(REF_CMP),{T_EVENT})<0.5)|V(WD_REF)>0.5,1,0)


*====================================================================
* ZVS EVENT GENERATOR
*====================================================================

B_ZVS_CMP ZVS_CMP 0 V=if(V(ISENSE)<V(I_ZVS),1,0)
B_ZVS_EVT ZVS_EVT 0 V=if((V(ZVS_CMP)>0.5&delay(V(ZVS_CMP),{T_EVENT})<0.5)|V(WD_ZVS)>0.5,1,0)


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
* The 0V and 266V states use CURRENT-LEVEL COMPARISONS instead of
* edge-triggered REF_EVT/ZVS_EVT, plus a maximum dwell timeout.
*====================================================================

* Entry: no gate change, since OL_LO_* matches the ordinary L** state.
.rule L12 OL_LO_12 V(OL_WINDOW)>0.5 & V(OL_COUNT)<0.5
.rule L23 OL_LO_23 V(OL_WINDOW)>0.5 & V(OL_COUNT)<0.5
.rule L31 OL_LO_31 V(OL_WINDOW)>0.5 & V(OL_COUNT)<0.5

* Completion: return to the SAME physical 133V state, without a gate change.
.rule OL_LO_12 L12 V(OL_COUNT)>({OL_CYCLES}-0.5)
.rule OL_LO_23 L23 V(OL_COUNT)>({OL_CYCLES}-0.5)
.rule OL_LO_31 L31 V(OL_COUNT)>({OL_CYCLES}-0.5)

* The controlled 133V -> 0V commutations (not necessarily ZVS).
.rule OL_LO_12 OL_Z_1 V(OL_AGE)>={OL_MIDTIME}
.rule OL_LO_23 OL_Z_2 V(OL_AGE)>={OL_MIDTIME}
.rule OL_LO_31 OL_Z_3 V(OL_AGE)>={OL_MIDTIME}

* 0V -> 133V: use upper current threshold, subject to minimum dwell.
* Maximum dwell fallback prevents hanging if REF cannot be attained.
.rule OL_Z_1 OL_HI_23 V(OL_AGE)>={OL_MIN_TIME} & (V(ISENSE)>=V(VREF) | V(OL_AGE)>={OL_MAX_TIME})
.rule OL_Z_2 OL_HI_31 V(OL_AGE)>={OL_MIN_TIME} & (V(ISENSE)>=V(VREF) | V(OL_AGE)>={OL_MAX_TIME})
.rule OL_Z_3 OL_HI_12 V(OL_AGE)>={OL_MIN_TIME} & (V(ISENSE)>=V(VREF) | V(OL_AGE)>={OL_MAX_TIME})

* The controlled 133V -> 266V commutations (not necessarily ZVS).
.rule OL_HI_12 OL_U_12 V(OL_AGE)>={OL_MIDTIME}
.rule OL_HI_23 OL_U_23 V(OL_AGE)>={OL_MIDTIME}
.rule OL_HI_31 OL_U_31 V(OL_AGE)>={OL_MIDTIME}

* 266V -> 133V: use lower current threshold with maximum dwell.
* This transition increments the overlap-cycle counter (OL_TICK).
.rule OL_U_12 OL_LO_23 V(OL_AGE)>={OL_MIN_TIME} & (V(ISENSE)<=V(I_ZVS) | V(OL_AGE)>={OL_MAX_TIME})
.rule OL_U_23 OL_LO_31 V(OL_AGE)>={OL_MIN_TIME} & (V(ISENSE)<=V(I_ZVS) | V(OL_AGE)>={OL_MAX_TIME})
.rule OL_U_31 OL_LO_12 V(OL_AGE)>={OL_MIN_TIME} & (V(ISENSE)<=V(I_ZVS) | V(OL_AGE)>={OL_MAX_TIME})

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

.output (REQ1L) state==0|state==4|state==7|state==9|state==10|state==11|state==12|state==22|state==28|state==32|state==34|state==36|state==37|state==38|state==40|state==41|state==50|state==52|state==53|state==54|state==55|state==60|state==62|state==65

*------------------------------
* 1H
*------------------------------

.output (REQ1H) state==1|state==2|state==3|state==5|state==6|state==8|state==20|state==21|state==23|state==24|state==25|state==26|state==27|state==29|state==30|state==31|state==33|state==35|state==39|state==51|state==61|state==63|state==64


*------------------------------
* 2L
*------------------------------

.output (REQ2L) state==0|state==5|state==7|state==8|state==10|state==11|state==12|state==20|state==24|state==28|state==30|state==33|state==34|state==36|state==38|state==39|state==41|state==50|state==51|state==53|state==54|state==55|state==60|state==61|state==63


*------------------------------
* 2H
*------------------------------

.output (REQ2H) state==1|state==2|state==3|state==4|state==6|state==9|state==21|state==22|state==23|state==25|state==26|state==27|state==29|state==31|state==32|state==35|state==37|state==40|state==52|state==62|state==64|state==65


*------------------------------
* 3L
*------------------------------

.output (REQ3L) state==0|state==6|state==8|state==9|state==10|state==11|state==12|state==20|state==26|state==30|state==32|state==34|state==35|state==36|state==38|state==39|state==40|state==51|state==52|state==53|state==54|state==55|state==61|state==62|state==64


*------------------------------
* 3H
*------------------------------

.output (REQ3H) state==1|state==2|state==3|state==4|state==5|state==7|state==21|state==22|state==23|state==24|state==25|state==27|state==28|state==29|state==31|state==33|state==37|state==41|state==50|state==60|state==63|state==65


*====================================================================
* MACHINE STATE READOUT (1mA output)
*====================================================================

.output (MACHINE_STATE) state

.endmach

*====================================================================
* EXACT OVERLAP-PAIR COUNTER (SEPARATE .machine)
*
* No analog integration or floating-point floor() used for cycle count.
* Each 266V -> 133V OL_TICK is counted once; WAIT states prevent
* counting the same narrow pulse more than once.
* Value on OL_COUNT is integer 0..20 (1k output resistor below).
* The fixed maximum is 20; parameter OL_CYCLES selects any 1..20.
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

.output (OL_COUNT) state
.endmach
ROL_COUNT OL_COUNT 0 1k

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
* DEAD-TIME
*====================================================================

B_DRV1H DRV1H 0 V=if(V(REQ1H)>0.5&delay(V(REQ1L),{TDT})<0.5,1,0)
B_DRV1L DRV1L 0 V=if(V(REQ1L)>0.5&delay(V(REQ1H),{TDT})<0.5,1,0)

B_DRV2H DRV2H 0 V=if(V(REQ2H)>0.5&delay(V(REQ2L),{TDT})<0.5,1,0)
B_DRV2L DRV2L 0 V=if(V(REQ2L)>0.5&delay(V(REQ2H),{TDT})<0.5,1,0)

B_DRV3H DRV3H 0 V=if(V(REQ3H)>0.5&delay(V(REQ3L),{TDT})<0.5,1,0)
B_DRV3L DRV3L 0 V=if(V(REQ3L)>0.5&delay(V(REQ3H),{TDT})<0.5,1,0)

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
