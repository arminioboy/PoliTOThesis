/* PLECS C-Script / Code declarations
 * Port-accurate translation of Machine_overlap_dual_boundary_AC_v4.inc
 * The main LTspice .machine transition rules and .output decoders are generated
 * from the actual v4 file; the 200-state .machine counters are integers 0...200.
 * Gate outputs are ideal 0/1 switch commands; no analog gate-voltage modeling.
 * Source: user-provided Machine_overlap_dual_boundary_AC_v4.inc
 */
#include <math.h>
#include <float.h>

/* TUNABLE DEFAULT PARAMETERS — edit here. Units are SI. */
#define AC_ENABLE (1)
#define AC_BLANK_ENABLE (1)
#define AC_ZERO_V (10.0)
#define WD_ENABLE (1)
#define T_WD (5e-6)
#define TDT (40e-9)
#define T_EVENT (2e-9)
#define OL_ENABLE (1)
#define OL_USE_VEQ (1)
#define OL_ENTRY_BAND (6.0)
#define OL_REARM_BAND (15.0)
#define OL_CYCLES (80)
#define OL_EXIT_BAND (18.0)
#define OL_EXIT_HOLD (5e-6)
#define OL_EXIT_SETTLE (120e-9)
#define OL_ERR_MAX (12.0)
#define OL_GRID_MARGIN (3.0)
#define OL_CURRENT_MARGIN (2.0)
#define OL_EXIT_TMAX ((0.7*T_WD))
#define OL_MIDTIME (200e-9)
#define OL_MIN_TIME (120e-9)
#define OL_MAX_TIME (2e-6)
#define OL_I_WARN (120.0)
#define OL_SESSION_WARN (1e-3)
#define OL2_ENABLE (1)
#define OL2_USE_VEQ (1)
#define OL2_ENTRY_BAND (6.0)
#define OL2_REARM_BAND (15.0)
#define OL2_CYCLES (80)
#define OL2_EXIT_BAND (18.0)
#define OL2_EXIT_HOLD (5e-6)
#define OL2_EXIT_SETTLE (120e-9)
#define OL2_ERR_MAX (12.0)
#define OL2_GRID_MARGIN (3.0)
#define OL2_CURRENT_MARGIN (2.0)
#define OL2_EXIT_TMAX ((0.7*T_WD))
#define OL2_MIDTIME (200e-9)
#define OL2_MIN_TIME (120e-9)
#define OL2_MAX_TIME (2e-6)
#define OL2_SESSION_WARN (1e-3)
#define LG_H (13.7e-6)
#define LB_H (2.7e-6)
#define VO_NOMINAL (400.0)
#define FSM_POST_TICK (200e-12)
#define OL_LEQ (LG_H*LB_H/(LG_H+LB_H))
#define D(i) DiscState(i)
#define ABS(x) fabs(x)
#define MIN(a,b) fmin((a),(b))
#define MAX(a,b) fmax((a),(b))
#define D_STATE D(0)
#define D_STATE_ENTER D(1)
#define D_OL_COUNT D(2)
#define D_OL2_COUNT D(3)
#define D_SAFE1_UP_START D(4)
#define D_SAFE1_DN_START D(5)
#define D_SAFE2_UP_START D(6)
#define D_SAFE2_DN_START D(7)
#define D_REF_CMP_PREV D(8)
#define D_ZVS_CMP_PREV D(9)
#define D_REF_UNTIL D(10)
#define D_ZVS_UNTIL D(11)
#define D_OL_SESSION_START D(12)
#define D_OL2_SESSION_START D(13)
#define D_PREV_REQ1H D(14)
#define D_REQ1H_ON_START D(15)
#define D_PREV_REQ1L D(16)
#define D_REQ1L_ON_START D(17)
#define D_PREV_REQ2H D(18)
#define D_REQ2H_ON_START D(19)
#define D_PREV_REQ2L D(20)
#define D_REQ2L_ON_START D(21)
#define D_PREV_REQ3H D(22)
#define D_REQ3H_ON_START D(23)
#define D_PREV_REQ3L D(24)
#define D_REQ3L_ON_START D(25)
#define IN_V_GRID_LN InputSignal(0,0)
#define IN_V_L0 InputSignal(1,0)
#define IN_V_LC0 InputSignal(2,0)
#define IN_V_SWN0 InputSignal(3,0)
#define IN_V_DC InputSignal(4,0)
#define IN_I_LEG InputSignal(5,0)
#define IN_I_REF InputSignal(6,0)
#define IN_I_ZVS InputSignal(7,0)
#define IN_I_LG InputSignal(8,0)
#define IN_I_LB InputSignal(9,0)
#define DBG_MACHINE_STATE (0)
#define DBG_OL_COUNT (1)
#define DBG_OL2_COUNT (2)
#define DBG_AC_NEG (3)
#define DBG_AC_ACTIVE (4)
#define DBG_AC_VIN (5)
#define DBG_AC_VCB (6)
#define DBG_AC_VSWN (7)
#define DBG_AC_ILEG (8)
#define DBG_AC_REF (9)
#define DBG_AC_IZVS_PHYS (10)
#define DBG_OL_VEQ (11)
#define DBG_OL_WINDOW (12)
#define DBG_OL2_WINDOW (13)
#define DBG_REF_EVT (14)
#define DBG_ZVS_EVT (15)
#define DBG_WD_EXPIRED (16)
#define DBG_WD_AGE_US (17)
#define DBG_OL_AGE_US (18)
#define DBG_OL_EXIT_UP (19)
#define DBG_OL_EXIT_DN (20)
#define DBG_OL2_EXIT_UP (21)
#define DBG_OL2_EXIT_DN (22)
#define DBG_OL_TREF_US (23)
#define DBG_OL_TZVS_US (24)
#define DBG_OL2_TREF_US (25)
#define DBG_OL2_TZVS_US (26)
#define DBG_OL_SESSION_US (27)
#define DBG_OL2_SESSION_US (28)
#define DBG_OL_I_ALARM (29)
#define DBG_OL_LONG_ALARM (30)
#define DBG_OL2_LONG_ALARM (31)
#define DBG_VCB_TRACKING_ERROR (32)
#define DBG_REF_CMP (33)
#define DBG_ZVS_CMP (34)
#define DBG_OL_SAFE_UP (35)
#define DBG_OL_SAFE_DN (36)
#define DBG_OL2_SAFE_UP (37)
#define DBG_OL2_SAFE_DN (38)
#define OUT_G1H OutputSignal(0,0)
#define OUT_G1L OutputSignal(1,0)
#define OUT_G2H OutputSignal(2,0)
#define OUT_G2L OutputSignal(3,0)
#define OUT_G3H OutputSignal(4,0)
#define OUT_G3L OutputSignal(5,0)
/* Output terminal 6 is a vector of 39 diagnostics. */
#define DEBUG(n) OutputSignal(6,n)

/* The following mask is generated FROM EACH .output REQ command. */
static int plecs_req_low(int pair,int s) {
 switch(pair) {
  case 1: switch(s) {
    case 0: return 1;
    case 4: return 1;
    case 7: return 1;
    case 9: return 1;
    case 10: return 1;
    case 11: return 1;
    case 12: return 1;
    case 22: return 1;
    case 28: return 1;
    case 32: return 1;
    case 34: return 1;
    case 36: return 1;
    case 37: return 1;
    case 38: return 1;
    case 40: return 1;
    case 41: return 1;
    case 50: return 1;
    case 52: return 1;
    case 53: return 1;
    case 54: return 1;
    case 55: return 1;
    case 60: return 1;
    case 62: return 1;
    case 65: return 1;
    case 70: return 1;
    case 73: return 1;
    case 75: return 1;
    case 80: return 1;
    default: return 0;
  }
  case 2: switch(s) {
    case 0: return 1;
    case 5: return 1;
    case 7: return 1;
    case 8: return 1;
    case 10: return 1;
    case 11: return 1;
    case 12: return 1;
    case 20: return 1;
    case 24: return 1;
    case 28: return 1;
    case 30: return 1;
    case 33: return 1;
    case 34: return 1;
    case 36: return 1;
    case 38: return 1;
    case 39: return 1;
    case 41: return 1;
    case 50: return 1;
    case 51: return 1;
    case 53: return 1;
    case 54: return 1;
    case 55: return 1;
    case 60: return 1;
    case 61: return 1;
    case 63: return 1;
    case 71: return 1;
    case 73: return 1;
    case 74: return 1;
    case 81: return 1;
    default: return 0;
  }
  case 3: switch(s) {
    case 0: return 1;
    case 6: return 1;
    case 8: return 1;
    case 9: return 1;
    case 10: return 1;
    case 11: return 1;
    case 12: return 1;
    case 20: return 1;
    case 26: return 1;
    case 30: return 1;
    case 32: return 1;
    case 34: return 1;
    case 35: return 1;
    case 36: return 1;
    case 38: return 1;
    case 39: return 1;
    case 40: return 1;
    case 51: return 1;
    case 52: return 1;
    case 53: return 1;
    case 54: return 1;
    case 55: return 1;
    case 61: return 1;
    case 62: return 1;
    case 64: return 1;
    case 72: return 1;
    case 74: return 1;
    case 75: return 1;
    case 82: return 1;
    default: return 0;
  }
 default:return 0;
 }
}
static void plecs_norm(double *pol, double *vin, double *cb,
                       double *vswn, double *ileg, double *ref,
                       double *zvsphys)
{
 int neg = AC_ENABLE && IN_V_GRID_LN < 0.0;
 *pol = neg ? -1.0 : 1.0;
 *vin  = neg ? IN_V_DC-IN_V_L0 : IN_V_L0;
 *cb   = neg ? IN_V_DC-IN_V_LC0: IN_V_LC0;
 *vswn = neg ? IN_V_DC-IN_V_SWN0:IN_V_SWN0;
 *ileg = (*pol)*IN_I_LEG;
 *ref  = (*pol)*IN_I_REF;
 *zvsphys = (*pol)*IN_I_ZVS;
}
static double plecs_first_bound(int upper) {return VO_NOMINAL * (upper ? 2.0/3.0 : 1.0/3.0);}
static double plecs_tref(double ref, double ileg, double veq, double vswn) {
 return MAX(0.,(ref-ileg)*OL_LEQ/MAX(0.1,veq-vswn));
}
static double plecs_tzvs(double zvs, double ileg, double veq, double vswn) {
 return MAX(0.,(ileg-zvs)*OL_LEQ/MAX(0.1,vswn-veq));
}
static void plecs_deadline(double *n, double t, double now) {
 if (t > now + 2e-14 && t < *n) *n = t;
}
