/* PLECS C-Script / Update function. Exactly one main .rule per call.
 * The original separate .machine counters become bounded integer variables.
 */
{
  const double now = CurrentTime;
  const int s = (int)(D_STATE + 0.5);
  const double age = MAX(0., now-D_STATE_ENTER);
  double pol,vin,cb,vswn,ileg,ref,zvs_phys;
  plecs_norm(&pol,&vin,&cb,&vswn,&ileg,&ref,&zvs_phys);
  const int neg = pol < 0.0;
  const int active = !(AC_BLANK_ENABLE && fabs(IN_V_GRID_LN) < AC_ZERO_V);
  const double veq = (LB_H*vin+LG_H*cb)/(LG_H+LB_H);
  const double b1 = plecs_first_bound(0);
  const double b2 = plecs_first_bound(1);
  const double mon1 = OL_USE_VEQ ? veq: vin;
  const double mon2 = OL2_USE_VEQ ? veq: vin;
  const int ol_window = OL_ENABLE && active && vin>0. && fabs(mon1-b1)<OL_ENTRY_BAND;
  const int ol2_window = OL2_ENABLE && active && vin>0. && fabs(mon2-b2)<OL2_ENTRY_BAND;
  const int safe1up = OL_ENABLE && active && veq>b1+OL_EXIT_BAND && vin>b1+OL_GRID_MARGIN && fabs(cb-vin)<OL_ERR_MAX;
  const int safe1dn = OL_ENABLE && active && veq<b1-OL_EXIT_BAND && vin<b1-OL_GRID_MARGIN && fabs(cb-vin)<OL_ERR_MAX;
  const int safe2up = OL2_ENABLE && active && veq>b2+OL2_EXIT_BAND && vin>b2+OL2_GRID_MARGIN && fabs(cb-vin)<OL2_ERR_MAX;
  const int safe2dn = OL2_ENABLE && active && veq<b2-OL2_EXIT_BAND && vin<b2-OL_GRID_MARGIN && fabs(cb-vin)<OL2_ERR_MAX;
  const double t_ref = plecs_tref(ref,ileg,veq,vswn);
  const double t_zvs = plecs_tzvs(IN_I_ZVS,ileg,veq,vswn);
  const int cmp_ref = ileg > ref;
  const int cmp_zvs = ileg < IN_I_ZVS;
  const int wd_expired = WD_ENABLE && (s<20) && age>=T_WD && active;
  const int wd_ref = wd_expired && (s==0 || (s>=10 && s<=12) || (s>=4 && s<=9 && ileg>=0.));
  const int wd_zvs = wd_expired && ((s>=1 && s<=3) || (s>=4 && s<=9 && ileg<0.));

  /* Register comparator rising edges: emulate LTspice delayed-comparator T_EVENT pulse. */
  if (cmp_ref && !D_REF_CMP_PREV) D_REF_UNTIL = now + T_EVENT;
  if (cmp_zvs && !D_ZVS_CMP_PREV) D_ZVS_UNTIL = now + T_EVENT;
  D_REF_CMP_PREV = cmp_ref;
  D_ZVS_CMP_PREV = cmp_zvs;
  /* Re-evaluate pulse availability after current-step rising-edge registration. */
  const int this_ref_evt = active && ((cmp_ref && now < D_REF_UNTIL) || wd_ref);
  const int this_zvs_evt = active && ((cmp_zvs && now < D_ZVS_UNTIL) || wd_zvs);

  /* Persistent safe-exit qualification. -1 means unsafe/not counting. */
  if (safe1up) {if (D_SAFE1_UP_START<0.) D_SAFE1_UP_START=now;} else D_SAFE1_UP_START=-1.;
  if (safe1dn) {if (D_SAFE1_DN_START<0.) D_SAFE1_DN_START=now;} else D_SAFE1_DN_START=-1.;
  if (safe2up) {if (D_SAFE2_UP_START<0.) D_SAFE2_UP_START=now;} else D_SAFE2_UP_START=-1.;
  if (safe2dn) {if (D_SAFE2_DN_START<0.) D_SAFE2_DN_START=now;} else D_SAFE2_DN_START=-1.;

  /* Recompute guards against updated qualification timestamps. */
  const int exit1up = D_OL_COUNT>=OL_CYCLES && safe1up && D_SAFE1_UP_START>=0. && now-D_SAFE1_UP_START>=OL_EXIT_HOLD && age>=OL_EXIT_SETTLE && ileg < ref-OL_CURRENT_MARGIN && veq>vswn && t_ref<OL_EXIT_TMAX;
  const int exit1dn = D_OL_COUNT>=OL_CYCLES && safe1dn && D_SAFE1_DN_START>=0. && now-D_SAFE1_DN_START>=OL_EXIT_HOLD && age>=OL_EXIT_SETTLE && ileg > IN_I_ZVS+OL_CURRENT_MARGIN && vswn>veq && t_zvs<OL_EXIT_TMAX;
  const int exit2up = D_OL2_COUNT>=OL2_CYCLES && safe2up && D_SAFE2_UP_START>=0. && now-D_SAFE2_UP_START>=OL2_EXIT_HOLD && age>=OL2_EXIT_SETTLE && ileg < ref-OL2_CURRENT_MARGIN && veq>vswn && t_ref<OL2_EXIT_TMAX;
  const int exit2dn = D_OL2_COUNT>=OL2_CYCLES && safe2dn && D_SAFE2_DN_START>=0. && now-D_SAFE2_DN_START>=OL2_EXIT_HOLD && age>=OL2_EXIT_SETTLE && ileg > IN_I_ZVS+OL2_CURRENT_MARGIN && vswn>veq && t_zvs<OL2_EXIT_TMAX;

  int next = s;
  /* Original first .rule uses wildcard reset, all remaining rules preserve order. */
  if ((1) && (active<0.5 && s>0.5)) next = 0;  /* * -> RESET_ALL_L */
  else if ((s==7) && (ol_window>0.5 && D_OL_COUNT<0.5)) next = 50;  /* L12 -> OL_LO_12 */
  else if ((s==8) && (ol_window>0.5 && D_OL_COUNT<0.5)) next = 51;  /* L23 -> OL_LO_23 */
  else if ((s==9) && (ol_window>0.5 && D_OL_COUNT<0.5)) next = 52;  /* L31 -> OL_LO_31 */
  else if ((s==50) && (exit1up>0.5)) next = 7;  /* OL_LO_12 -> L12 */
  else if ((s==51) && (exit1up>0.5)) next = 8;  /* OL_LO_23 -> L23 */
  else if ((s==52) && (exit1up>0.5)) next = 9;  /* OL_LO_31 -> L31 */
  else if ((s==60) && (exit1dn>0.5)) next = 7;  /* OL_HI_12 -> L12 */
  else if ((s==61) && (exit1dn>0.5)) next = 8;  /* OL_HI_23 -> L23 */
  else if ((s==62) && (exit1dn>0.5)) next = 9;  /* OL_HI_31 -> L31 */
  else if ((s==50) && (age>=OL_MIDTIME)) next = 53;  /* OL_LO_12 -> OL_Z_1 */
  else if ((s==51) && (age>=OL_MIDTIME)) next = 54;  /* OL_LO_23 -> OL_Z_2 */
  else if ((s==52) && (age>=OL_MIDTIME)) next = 55;  /* OL_LO_31 -> OL_Z_3 */
  else if ((s==53) && (age>=OL_MIN_TIME && (ileg>=ref || age>=OL_MAX_TIME))) next = 61;  /* OL_Z_1 -> OL_HI_23 */
  else if ((s==54) && (age>=OL_MIN_TIME && (ileg>=ref || age>=OL_MAX_TIME))) next = 62;  /* OL_Z_2 -> OL_HI_31 */
  else if ((s==55) && (age>=OL_MIN_TIME && (ileg>=ref || age>=OL_MAX_TIME))) next = 60;  /* OL_Z_3 -> OL_HI_12 */
  else if ((s==60) && (age>=OL_MIDTIME)) next = 63;  /* OL_HI_12 -> OL_U_12 */
  else if ((s==61) && (age>=OL_MIDTIME)) next = 64;  /* OL_HI_23 -> OL_U_23 */
  else if ((s==62) && (age>=OL_MIDTIME)) next = 65;  /* OL_HI_31 -> OL_U_31 */
  else if ((s==63) && (age>=OL_MIN_TIME && (ileg<=IN_I_ZVS || age>=OL_MAX_TIME))) next = 51;  /* OL_U_12 -> OL_LO_23 */
  else if ((s==64) && (age>=OL_MIN_TIME && (ileg<=IN_I_ZVS || age>=OL_MAX_TIME))) next = 52;  /* OL_U_23 -> OL_LO_31 */
  else if ((s==65) && (age>=OL_MIN_TIME && (ileg<=IN_I_ZVS || age>=OL_MAX_TIME))) next = 50;  /* OL_U_31 -> OL_LO_12 */
  else if ((s==4) && (ol2_window>0.5 && D_OL2_COUNT<0.5)) next = 70;  /* L1 -> OL2_LO_1 */
  else if ((s==5) && (ol2_window>0.5 && D_OL2_COUNT<0.5)) next = 71;  /* L2 -> OL2_LO_2 */
  else if ((s==6) && (ol2_window>0.5 && D_OL2_COUNT<0.5)) next = 72;  /* L3 -> OL2_LO_3 */
  else if ((s==70) && (exit2up>0.5)) next = 4;  /* OL2_LO_1 -> L1 */
  else if ((s==71) && (exit2up>0.5)) next = 5;  /* OL2_LO_2 -> L2 */
  else if ((s==72) && (exit2up>0.5)) next = 6;  /* OL2_LO_3 -> L3 */
  else if ((s==80) && (exit2dn>0.5)) next = 4;  /* OL2_HI_1 -> L1 */
  else if ((s==81) && (exit2dn>0.5)) next = 5;  /* OL2_HI_2 -> L2 */
  else if ((s==82) && (exit2dn>0.5)) next = 6;  /* OL2_HI_3 -> L3 */
  else if ((s==70) && (age>=OL2_MIDTIME)) next = 73;  /* OL2_LO_1 -> OL2_Z_12 */
  else if ((s==71) && (age>=OL2_MIDTIME)) next = 74;  /* OL2_LO_2 -> OL2_Z_23 */
  else if ((s==72) && (age>=OL2_MIDTIME)) next = 75;  /* OL2_LO_3 -> OL2_Z_31 */
  else if ((s==73) && (age>=OL2_MIN_TIME && (ileg>=ref || age>=OL2_MAX_TIME))) next = 81;  /* OL2_Z_12 -> OL2_HI_2 */
  else if ((s==74) && (age>=OL2_MIN_TIME && (ileg>=ref || age>=OL2_MAX_TIME))) next = 82;  /* OL2_Z_23 -> OL2_HI_3 */
  else if ((s==75) && (age>=OL2_MIN_TIME && (ileg>=ref || age>=OL2_MAX_TIME))) next = 80;  /* OL2_Z_31 -> OL2_HI_1 */
  else if ((s==80) && (age>=OL2_MIDTIME)) next = 83;  /* OL2_HI_1 -> OL2_U_1 */
  else if ((s==81) && (age>=OL2_MIDTIME)) next = 84;  /* OL2_HI_2 -> OL2_U_2 */
  else if ((s==82) && (age>=OL2_MIDTIME)) next = 85;  /* OL2_HI_3 -> OL2_U_3 */
  else if ((s==83) && (age>=OL2_MIN_TIME && (ileg<=IN_I_ZVS || age>=OL2_MAX_TIME))) next = 71;  /* OL2_U_1 -> OL2_LO_2 */
  else if ((s==84) && (age>=OL2_MIN_TIME && (ileg<=IN_I_ZVS || age>=OL2_MAX_TIME))) next = 72;  /* OL2_U_2 -> OL2_LO_3 */
  else if ((s==85) && (age>=OL2_MIN_TIME && (ileg<=IN_I_ZVS || age>=OL2_MAX_TIME))) next = 70;  /* OL2_U_3 -> OL2_LO_1 */
  else if ((s==0) && (this_ref_evt>0.5)) next = 20;  /* RESET_ALL_L -> W_RESET_REF */
  else if ((s==20) && (this_ref_evt<0.5)) next = 8;  /* W_RESET_REF -> L23 */
  else if ((s==1) && (this_ref_evt>0.5)) next = 21;  /* H1 -> W_H1_REF */
  else if ((s==1) && (this_zvs_evt>0.5)) next = 22;  /* H1 -> W_H1_ZVS */
  else if ((s==21) && (this_ref_evt<0.5)) next = 2;  /* W_H1_REF -> H2 */
  else if ((s==22) && (this_zvs_evt<0.5)) next = 4;  /* W_H1_ZVS -> L1 */
  else if ((s==2) && (this_ref_evt>0.5)) next = 23;  /* H2 -> W_H2_REF */
  else if ((s==2) && (this_zvs_evt>0.5)) next = 24;  /* H2 -> W_H2_ZVS */
  else if ((s==23) && (this_ref_evt<0.5)) next = 3;  /* W_H2_REF -> H3 */
  else if ((s==24) && (this_zvs_evt<0.5)) next = 5;  /* W_H2_ZVS -> L2 */
  else if ((s==3) && (this_ref_evt>0.5)) next = 25;  /* H3 -> W_H3_REF */
  else if ((s==3) && (this_zvs_evt>0.5)) next = 26;  /* H3 -> W_H3_ZVS */
  else if ((s==25) && (this_ref_evt<0.5)) next = 1;  /* W_H3_REF -> H1 */
  else if ((s==26) && (this_zvs_evt<0.5)) next = 6;  /* W_H3_ZVS -> L3 */
  else if ((s==4) && (this_ref_evt>0.5)) next = 27;  /* L1 -> W_L1_REF */
  else if ((s==4) && (this_zvs_evt>0.5)) next = 28;  /* L1 -> W_L1_ZVS */
  else if ((s==27) && (this_ref_evt<0.5)) next = 2;  /* W_L1_REF -> H2 */
  else if ((s==28) && (this_zvs_evt<0.5)) next = 7;  /* W_L1_ZVS -> L12 */
  else if ((s==5) && (this_ref_evt>0.5)) next = 29;  /* L2 -> W_L2_REF */
  else if ((s==5) && (this_zvs_evt>0.5)) next = 30;  /* L2 -> W_L2_ZVS */
  else if ((s==29) && (this_ref_evt<0.5)) next = 3;  /* W_L2_REF -> H3 */
  else if ((s==30) && (this_zvs_evt<0.5)) next = 8;  /* W_L2_ZVS -> L23 */
  else if ((s==6) && (this_ref_evt>0.5)) next = 31;  /* L3 -> W_L3_REF */
  else if ((s==6) && (this_zvs_evt>0.5)) next = 32;  /* L3 -> W_L3_ZVS */
  else if ((s==31) && (this_ref_evt<0.5)) next = 1;  /* W_L3_REF -> H1 */
  else if ((s==32) && (this_zvs_evt<0.5)) next = 9;  /* W_L3_ZVS -> L31 */
  else if ((s==7) && (this_ref_evt>0.5)) next = 33;  /* L12 -> W_L12_REF */
  else if ((s==7) && (this_zvs_evt>0.5)) next = 34;  /* L12 -> W_L12_ZVS */
  else if ((s==33) && (this_ref_evt<0.5)) next = 5;  /* W_L12_REF -> L2 */
  else if ((s==34) && (this_zvs_evt<0.5)) next = 10;  /* W_L12_ZVS -> L123_P1 */
  else if ((s==8) && (this_ref_evt>0.5)) next = 35;  /* L23 -> W_L23_REF */
  else if ((s==8) && (this_zvs_evt>0.5)) next = 36;  /* L23 -> W_L23_ZVS */
  else if ((s==35) && (this_ref_evt<0.5)) next = 6;  /* W_L23_REF -> L3 */
  else if ((s==36) && (this_zvs_evt<0.5)) next = 11;  /* W_L23_ZVS -> L123_P2 */
  else if ((s==9) && (this_ref_evt>0.5)) next = 37;  /* L31 -> W_L31_REF */
  else if ((s==9) && (this_zvs_evt>0.5)) next = 38;  /* L31 -> W_L31_ZVS */
  else if ((s==37) && (this_ref_evt<0.5)) next = 4;  /* W_L31_REF -> L1 */
  else if ((s==38) && (this_zvs_evt<0.5)) next = 12;  /* W_L31_ZVS -> L123_P3 */
  else if ((s==10) && (this_ref_evt>0.5)) next = 39;  /* L123_P1 -> W_L123_P1_REF */
  else if ((s==39) && (this_ref_evt<0.5)) next = 8;  /* W_L123_P1_REF -> L23 */
  else if ((s==11) && (this_ref_evt>0.5)) next = 40;  /* L123_P2 -> W_L123_P2_REF */
  else if ((s==40) && (this_ref_evt<0.5)) next = 9;  /* W_L123_P2_REF -> L31 */
  else if ((s==12) && (this_ref_evt>0.5)) next = 41;  /* L123_P3 -> W_L123_P3_REF */
  else if ((s==41) && (this_ref_evt<0.5)) next = 7;  /* W_L123_P3_REF -> L12 */

  /* Count a completed overlap iteration exactly at its U->LO transition. */
  if (next!=s) {
    if ((s>=63 && s<=65) && (next>=50 && next<=52) && D_OL_COUNT<200.) D_OL_COUNT += 1.;
    if ((s>=83 && s<=85) && (next>=70 && next<=72) && D_OL2_COUNT<200.) D_OL2_COUNT += 1.;
    D_STATE = next;
    D_STATE_ENTER = now;
  }

  /* Re-arm after leaving an overlap, with the same monitored-voltage bands. */
  if ((int)(D_STATE+0.5)<50 && D_OL_COUNT>0. && fabs(mon1-b1)>OL_REARM_BAND) D_OL_COUNT=0.;
  if (!((int)(D_STATE+0.5)>=70 && (int)(D_STATE+0.5)<=85) && D_OL2_COUNT>0. && fabs(mon2-b2)>OL2_REARM_BAND) D_OL2_COUNT=0.;

  /* Diagnostic overlap session length. */
  if (D_STATE>=50 && D_STATE<=65) {if (D_OL_SESSION_START<0.) D_OL_SESSION_START=now;}
  else D_OL_SESSION_START=-1.;
  if (D_STATE>=70 && D_STATE<=85) {if (D_OL2_SESSION_START<0.) D_OL2_SESSION_START=now;}
  else D_OL2_SESSION_START=-1.;

  /* Update gate requests and their onset timestamps. H/L polarity mapping
   * is the same XOR mapping as LTspice v4; six timing paths are independent. */
  for (int pair=1; pair<=3; ++pair) {
    int low = plecs_req_low(pair,(int)(D_STATE+0.5));
    int high = !low;
    int h = neg ? low:high;
    int l = neg ? high:low;
    if (!active) {h=0;l=0;}
    switch (pair) {
      case 1:
        if (h && !D_PREV_REQ1H) D_REQ1H_ON_START=now;
        if (l && !D_PREV_REQ1L) D_REQ1L_ON_START=now;
        D_PREV_REQ1H=h;
        D_PREV_REQ1L=l;
        break;
      case 2:
        if (h && !D_PREV_REQ2H) D_REQ2H_ON_START=now;
        if (l && !D_PREV_REQ2L) D_REQ2L_ON_START=now;
        D_PREV_REQ2H=h;
        D_PREV_REQ2L=l;
        break;
      case 3:
        if (h && !D_PREV_REQ3H) D_REQ3H_ON_START=now;
        if (l && !D_PREV_REQ3L) D_REQ3L_ON_START=now;
        D_PREV_REQ3H=h;
        D_PREV_REQ3L=l;
        break;
    }
  }

  /* Schedule precise time-driven transitions; continuous ZC signals handle
   * all input-dependent thresholds. Required for T_EVENT and nanosecond dwell. */
  double hit=DBL_MAX;
  if (next!=s) plecs_deadline(&hit,now+FSM_POST_TICK,now);
  const int new_s=(int)(D_STATE+0.5);
  const double start=D_STATE_ENTER;
  if (new_s<=12) plecs_deadline(&hit,start+T_WD,now);
  if ((new_s>=50 && new_s<=52) || (new_s>=60 && new_s<=62)) plecs_deadline(&hit,start+OL_MIDTIME,now);
  if ((new_s>=53 && new_s<=55) || (new_s>=63 && new_s<=65)) {
    plecs_deadline(&hit,start+OL_MIN_TIME,now);
    plecs_deadline(&hit,start+OL_MAX_TIME,now);
  }
  if ((new_s>=70 && new_s<=72) || (new_s>=80 && new_s<=82)) plecs_deadline(&hit,start+OL2_MIDTIME,now);
  if ((new_s>=73 && new_s<=75) || (new_s>=83 && new_s<=85)) {
    plecs_deadline(&hit,start+OL2_MIN_TIME,now);
    plecs_deadline(&hit,start+OL2_MAX_TIME,now);
  }
  if (D_REF_UNTIL>now) plecs_deadline(&hit,D_REF_UNTIL,now);
  if (D_ZVS_UNTIL>now) plecs_deadline(&hit,D_ZVS_UNTIL,now);
  if (safe1up && D_SAFE1_UP_START>=0.) plecs_deadline(&hit,D_SAFE1_UP_START+OL_EXIT_HOLD,now);
  if (safe1dn && D_SAFE1_DN_START>=0.) plecs_deadline(&hit,D_SAFE1_DN_START+OL_EXIT_HOLD,now);
  if (safe2up && D_SAFE2_UP_START>=0.) plecs_deadline(&hit,D_SAFE2_UP_START+OL2_EXIT_HOLD,now);
  if (safe2dn && D_SAFE2_DN_START>=0.) plecs_deadline(&hit,D_SAFE2_DN_START+OL2_EXIT_HOLD,now);
  if (new_s>=50 && new_s<=85) {
    plecs_deadline(&hit,start+OL_EXIT_SETTLE,now);
    plecs_deadline(&hit,start+OL2_EXIT_SETTLE,now);
  }
  if (D_PREV_REQ1H>0.5) plecs_deadline(&hit,D_REQ1H_ON_START+TDT,now);
  if (D_PREV_REQ1L>0.5) plecs_deadline(&hit,D_REQ1L_ON_START+TDT,now);
  if (D_PREV_REQ2H>0.5) plecs_deadline(&hit,D_REQ2H_ON_START+TDT,now);
  if (D_PREV_REQ2L>0.5) plecs_deadline(&hit,D_REQ2L_ON_START+TDT,now);
  if (D_PREV_REQ3H>0.5) plecs_deadline(&hit,D_REQ3H_ON_START+TDT,now);
  if (D_PREV_REQ3L>0.5) plecs_deadline(&hit,D_REQ3L_ON_START+TDT,now);
  NextSampleHit=hit;
}
