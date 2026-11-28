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
.param T_WD=7u
.param T_WD_EDGE=10n
.param WD_ENABLE=1


*====================================================================
* CURRENT SENSE
*====================================================================

B_ISENSE ISENSE 0 V=V(CS_P,CS_N)/RSENSE


*====================================================================
* MAXIMUM STATE DWELL WATCHDOG (EXPERIMENTAL)
*
* State readout uses a 1mA .machine output and 1kohm resistor,
* so V(MACHINE_STATE) numerically equals the state number.
* State 0..12 = active states. State 20..41 = waiting states.
*
* Timer resets on EVERY state transition (including wait states).
* It only causes an event after T_WD in the SAME ACTIVE state.
*
* Direction selection (first experiment, NOT guaranteed ZVS):
* - State 0 (SWN=0): REF, the only allowed event.
* - States 10..12 (SWN=0): REF, the only allowed event.
* - States 1..3 (SWN=400): ZVS, to lower the voltage.
* - States 4..9 (SWN=133 or 266): REF for Ileg>=0,
*   ZVS for Ileg<0. This favors commutation current polarity.
*
* IMPORTANT: the watchdog current may be less than that needed
* to complete Coss commutation in the dead time. Validate VDS!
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

.output (REQ1L) state==0|state==4|state==7|state==9|state==10|state==11|state==12|state==22|state==28|state==32|state==34|state==36|state==37|state==38|state==40|state==41

*------------------------------
* 1H
*------------------------------

.output (REQ1H) state==1|state==2|state==3|state==5|state==6|state==8|state==20|state==21|state==23|state==24|state==25|state==26|state==27|state==29|state==30|state==31|state==33|state==35|state==39


*------------------------------
* 2L
*------------------------------

.output (REQ2L) state==0|state==5|state==7|state==8|state==10|state==11|state==12|state==20|state==24|state==28|state==30|state==33|state==34|state==36|state==38|state==39|state==41


*------------------------------
* 2H
*------------------------------

.output (REQ2H) state==1|state==2|state==3|state==4|state==6|state==9|state==21|state==22|state==23|state==25|state==26|state==27|state==29|state==31|state==32|state==35|state==37|state==40


*------------------------------
* 3L
*------------------------------

.output (REQ3L) state==0|state==6|state==8|state==9|state==10|state==11|state==12|state==20|state==26|state==30|state==32|state==34|state==35|state==36|state==38|state==39|state==40


*------------------------------
* 3H
*------------------------------

.output (REQ3H) state==1|state==2|state==3|state==4|state==5|state==7|state==21|state==22|state==23|state==24|state==25|state==27|state==28|state==29|state==31|state==33|state==37|state==41


*====================================================================
* MACHINE STATE READOUT (1mA output)
*====================================================================

.output (MACHINE_STATE) state

.endmach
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
