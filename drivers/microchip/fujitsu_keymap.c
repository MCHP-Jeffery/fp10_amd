/*
 * Copyright (c) 2020 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
© [2024] Microchip Technology Inc. and its subsidiaries

Subject to your compliance with the terms and conditions of the license 
agreement accompanying this software, you may use this Microchip software 
and any derivatives exclusively with Microchip products. You are responsible 
for complying with third party license terms applicable to your use of 
third party software (including open source software) that may accompany 
this Microchip software. 

THE SOFTWARE IS “AS IS.” NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, 
APPLY TO THIS SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT, 
MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT WILL MICROCHIP 
BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, INCIDENTAL OR CONSEQUENTIAL LOSS, 
DAMAGE, COST OR EXPENSE OF ANY KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER 
CAUSED, EVEN IF MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE 
FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP’S TOTAL LIABILITY ON 
ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT EXCEED AMOUNT OF FEES, IF ANY, YOU PAID 
DIRECTLY TO MICROCHIP FOR THIS SOFTWARE.
*/

#include "kbs_keymap.h"
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>

/* Below is the keymap for the fujitsu keyboard we borrowed from MCHP */

/****************************************************************************/
/*  Fujitsu keyboard model N860-7401-TOO1                                   */
/*                                                                          */
/*  Sense7  Sense6  Sense5  Sense4  Sense3  Sense2  Sense1  Sense0          */
/*+---------------------------------------------------------------+         */
/*|       | Capslk|       |   1!  |  Tab  |   F1  |   `~  |       | Scan  0 */
/*|       |  (30) |       |  (2)  |  (16) | (112) |  (1)  |       | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*|       |   W   |   Q   |   F7  |       |  Esc  |   F6  |   F5  | Scan  1 */
/*|       |  (18) |  (17) | (118) |       | (110) | (117) | (116) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*|       |   F8  |       |   2@  |   F4  |   F3  |       |   F2  | Scan  2 */
/*|       | (119) |       |  (3)  | (115) | (114) |       | (113) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*|       |   R   |   E   |   3#  |   4$  |   C   |   F   |   V   | Scan  3 */
/*|       |  (20) |  (19) |  (4)  |  (5)  |  (48) |  (34) |  (49) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*|   N   |   Y   |   6^  |   5%  |   B   |   T   |   H   |   G   | Scan  4 */
/*|  (51) |  (22) |  (7)  |  (6)  | (50)  |  (21) |  (36) |  (35) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*| SpaceB|   M   |   A   |   7&  |   J   |   D   |   S   |   U   | Scan  5 */
/*|  (61) |  (52) |  (31) |  (8)  |  (37) |  (33) |  (32) |  (23) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*|   F9  |   I   |   ,<  |   8*  |       |   Z   |   X   |   K   | Scan  6 */
/*| (120) |  (24) |  (53) |  (9)  |       |  (46) |  (47) |  (38) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*|       |   =+  |   ]}  |   9(  |   L   |       |  CRSL |   O   | Scan  7 */
/*|       |  (13) |  (28) |  (10) |  (39) |       |  (79) |  (25) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*|   -_  |   0)  |   /?  |   [{  |   ;:  |       |       |   '"  | Scan  8 */
/*|  (12) |  (11) |  (55) |  (27) |  (40) |       |       |  (41) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*|  F10  | Pause | NumLK |   P   |       |       |       |       | Scan  9 */
/*| (121) | (126) |  (90) |  (26) |       |       |       |       | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*| BkSpac|   \|  |  F11  |   .>  |       |       | W-Appl|  CRSD | Scan 10 */
/*|  (15) |  (29) | (122) |  (54) |       |       |  (71) |  (84) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*| Enter | Delete| Insert|  F12  |       |       |  CRSU |  CRSR | Scan 11 */
/*|  (43) |  (76) |  (75) | (123) |       |       |  (83) |  (89) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*|       | R-WIN |       |       |       |       | L-WIN |   Fn  | Scan 12 */
/*|       |  (127 |       |       |       |       | (127) | (255) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*|       |       |       | RShift| LShift|       |       |       | Scan 13 */
/*|       |       |       |  (57) |  (44) |       |       |       | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*|       |       |       |       |       |       | L Alt | R Alt | Scan 14 */
/*|       |       |       |       |       |       |  (60) |  (62) | (KEY #) */
/*|-------+-------+-------+-------+-------+-------+-------+-------|         */
/*| R Ctrl|       |       |       |       | L Ctrl|       |       | Scan 15 */
/*|  (64) |       |       |       |       |  (58) |       |       | (KEY #) */
/*+---------------------------------------------------------------+         */
/*                                                                          */
/****************************************************************************/

/* This should be aligned with Kconfig MAX row/columns */
#define MAX_MTX_KEY_COLS	CONFIG_KSCAN_XEC_COLUMN_SIZE
#define MAX_MTX_KEY_ROWS	CONFIG_KSCAN_XEC_ROW_SIZE

LOG_MODULE_DECLARE(hid_i2c_pkt_prep, CONFIG_HID_I2C_LOG_LEVEL);

struct km_api *fujitsu_init(void);
int fujitsu_get_keynum(uint8_t col, uint8_t row);
int fujitsu_get_fn_key(uint8_t key_num, struct fn_data *data,
			       bool pressed);


struct km_api fujitu_keyboard_api = {
	.get_keynum = fujitsu_get_keynum,
	.get_fnkey = fujitsu_get_fn_key,
};

#if 1
/* for NV N1x platform */
// 	{KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD},
//   ksi0,     ksi1,     ksi2,     ksi3,     ksi4,     ksi5,     ksi6,     ksi7
	#if 1
/* N1x M19NCC */
const uint8_t keymap[MAX_MTX_KEY_COLS][MAX_MTX_KEY_ROWS] = {
//   ksi0,     ksi1,     ksi2,     ksi3,     ksi4,     ksi5,     ksi6,     ksi7 
	{35,       21,       20,       6,        34,       5,        49,       50},			// kso 00
	{45,       30,       18,       112,      32,       3,        47,       131},		// kso 01
	{115,      114,      19,       113,      33,       4,        48,       KEY_RSVD},	// kso 02
	{110,      16,       17,       1,        31,       2,        46,       125},		// kso 03
	{KEY_RSVD, KEY_RSVD, 85,       31,       86,       127,      100,      98},			// kso 04
	{KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, 255,       KEY_RSVD, KEY_RSVD, KEY_RSVD},	// kso 05
	{KEY_RSVD, 44,       KEY_RSVD, 46, KEY_RSVD, KEY_RSVD, 57,       KEY_RSVD},	// kso 06
	{KEY_RSVD, KEY_RSVD, KEY_RSVD, 58,       KEY_RSVD, KEY_RSVD, 64,       KEY_RSVD},	// kso 07
	{60,       KEY_RSVD, 90,       KEY_RSVD, KEY_RSVD, 124,      KEY_RSVD, 62},			// kso 08
	{83,       104,      107,      75,       108,      76,       105,      79},			// kso 09
	{93,       95,       92,       KEY_RSVD, 91,       123,      97,       89},			// kso 10
	{99,       106,      103,      KEY_RSVD, 101,      122,      102,      84},			// kso 11
	{116,      15,       14,       120,      29,       121,      43,       61},			// kso 12
	{41,       27,       26,       12,       40,       11,       42,       55},			// kso 13
	{132,      118,      25,       119,      39,       10,       54,       133},		// kso 14
	{117,      28,       24,       13,       38,       9,        53,       56},			// kso 15
	{36,       22,       23,       7,        37,       8,        52,       51},			// kso 16
};
	#else
/* Fujitsu */
const uint8_t keymap[MAX_MTX_KEY_COLS][MAX_MTX_KEY_ROWS] = {
//   ksi0,     ksi1,     ksi2,     ksi3,     ksi4,     ksi5,     ksi6,     ksi7 
	{KEY_RSVD, 1,        112,      16,       2,        KEY_RSVD, 30,       KEY_RSVD},		// kso 00
	{116,      117,      110,      KEY_RSVD, 118,      17,       18,       KEY_RSVD},		// kso 01
	{113,      KEY_RSVD, 114,      115,      3,        KEY_RSVD, 119,      KEY_RSVD},		// kso 02
	{49,       34,       48,       5,        4,        19,       20,       KEY_RSVD},		// kso 03
	{35,       36,       21,       50,       6,        7,        22,       51},				// kso 04
	{23,       32,       33,       37,       8,        31,       52,       61},				// kso 05
	{38,       47,       46,       KEY_RSVD, 9,        53,       24,       120},			// kso 06
	{25,       79,       KEY_RSVD, 39,       10,       28,       13,       KEY_RSVD},		// kso 07
	{41,       KEY_RSVD, KEY_RSVD, 40,       27,       55,       11,       12},				// kso 08
	{KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, 26,       90,       126,      121},			// kso 09
	{84,       71,       KEY_RSVD, KEY_RSVD, 54,       122,      29,       15},				// kso 10
	{89,       83,       KEY_RSVD, KEY_RSVD, 123,      75,       76,       43},				// kso 11
	{255,      127,      KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, 127,      KEY_RSVD},		// kso 12
	{KEY_RSVD, KEY_RSVD, KEY_RSVD, 44,       57,       KEY_RSVD, KEY_RSVD, KEY_RSVD},		// kso 13
	{62,       60,       KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD},		// kso 14
	{KEY_RSVD, KEY_RSVD, 58,       KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, 64},				// kso 15
};
	#endif
#else
const uint8_t keymap[MAX_MTX_KEY_COLS][MAX_MTX_KEY_ROWS] = {
	{KEY_RSVD, 1, 112, 16, 2, KEY_RSVD, 30, KEY_RSVD},
	{116, 117, 110, KEY_RSVD, 118, 17, 18, KEY_RSVD},
	{113, KEY_RSVD, 114, 115, 3, KEY_RSVD, 119, KEY_RSVD},
	{49, 34, 48, 5, 4, 19, 20, KEY_RSVD},
	{35, 36, 21, 50, 6, 7, 22, 51},
	{23, 32, 33, 37, 8, 31, 52, 61},
	{38, 47, 46, KEY_RSVD, 9, 53, 24, 120},
	{25, 79, KEY_RSVD, 39, 10, 28, 13, KEY_RSVD},
	{41, KEY_RSVD, KEY_RSVD, 40, 27, 55, 11, 12},
	{KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, 26, 90, 126, 121},
	{84, 71, KEY_RSVD, KEY_RSVD, 54, 122, 29, 15},
	{89, 83, KEY_RSVD, KEY_RSVD, 123, 75, 76, 43},
	{255, 127, KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, 127, KEY_RSVD},
	{KEY_RSVD, KEY_RSVD, KEY_RSVD, 44, 57, KEY_RSVD, KEY_RSVD, KEY_RSVD},
	{62, 60, KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD},
	{KEY_RSVD, KEY_RSVD, 58, KEY_RSVD, KEY_RSVD, KEY_RSVD, KEY_RSVD, 64},
};
#endif

int fujitsu_get_keynum(uint8_t col, uint8_t row)
{
	if (col > MAX_MTX_KEY_COLS &&
	    row > MAX_MTX_KEY_ROWS) {
		return -EINVAL;
	}

	return keymap[col][row];
}

int fujitsu_get_fn_key(uint8_t key_num, struct fn_data *data,
			      bool pressed)
{
	LOG_INF("key_num %d",key_num);
	switch (key_num) {
	/* Multimedia scan code set 2: Mute */
	case KM_F1_KEY:
		// >> R
		//data->type = FN_SCAN_CODE;
		//if (pressed) {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0x23U;
		//	data->sc.len = 2U;
		//} else {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0xF0U;
		//	data->sc.code[2] = 0x23U;
		//	data->sc.len = 3U;
		//}
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x3BU;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		// << R
		break;
	/* Multimedia scan code set 2: Volume down */
	case KM_F2_KEY:
		// >> R
		//data->type = FN_SCAN_CODE;
		//if (pressed) {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0x21U;
		//	data->sc.len = 2U;
		//} else {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0xF0U;
		//	data->sc.code[2] = 0x21U;
		//	data->sc.len = 3U;
		//}
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x3CU;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		// << R
		break;
	/* Multimedia scan code set 2: Volume up */
	case KM_F3_KEY:
		// >> R
		//data->type = FN_SCAN_CODE;
		//if (pressed) {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0x32U;
		//	data->sc.len = 2U;
		//} else {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0xF0U;
		//	data->sc.code[2] = 0x32U;
		//	data->sc.len = 3U;
		//}
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x3DU;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		// << R
		break;
	/* Multimedia scan code set 2: Play pause */
	case KM_F4_KEY:
		// >> R
		//data->type = FN_SCAN_CODE;
		//if (pressed) {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0x34U;
		//	data->sc.len = 2U;
		//} else {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0xF0U;
		//	data->sc.code[2] = 0x34U;
		//	data->sc.len = 3U;
		//}
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x3EU;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		// << R
		break;
	/* Scan code set 2: Insert key */
	case KM_F5_KEY:
		// >> R
		//data->type = FN_SCAN_CODE;
		//if (pressed) {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0x70U;
		//	data->sc.len = 2U;
		//} else {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0xF0U;
		//	data->sc.code[2] = 0x70U;
		//	data->sc.len = 3U;
		//}
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x3FU;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		// << R
		break;
	/* Scan code set 2: Print screen */
	case KM_F6_KEY:
		// >> R
		//data->type = FN_SCAN_CODE;
		//if (pressed) {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0x12U;
		//	data->sc.code[2] = 0xE0U;
		//	data->sc.code[3] = 0x7CU;
		//	data->sc.len = 4U;
		//} else {
		//	data->sc.code[0] = 0xE0U;
		//	data->sc.code[1] = 0xF0U;
		//	data->sc.code[2] = 0x7CU;
		//	data->sc.code[3] = 0xE0U;
		//	data->sc.code[4] = 0xF0U;
		//	data->sc.code[5] = 0x12U;
		//	data->sc.len = 6U;
		//}
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x40U;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		// << R
		break;
	/* Toogle display */
	case KM_F7_KEY:
		// >> R
		/* Do nothing. As long as the length is 0 we don't care
		 * to indicate whether the type is a scan code or an sci
		 */
		//data->type = FN_SCAN_CODE;
		//data->sc.len = 0U;
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x41U;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		// << R
		break;
	/* Scan code set 2: Numlock */
	case KM_F8_KEY:
		// >> R
		//data->type = FN_SCAN_CODE;
		//if (pressed) {
		//	data->sc.code[0] = 0x77U;
		//	data->sc.len = 1U;
		//} else {
		//	data->sc.code[0] = 0xF0U;
		//	data->sc.code[1] = 0x77U;
		//	data->sc.len = 2U;
		//}
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x42U;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		// << R
		break;
	/* SCI: Brightness down */
	case KM_F9_KEY:
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x43U;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		break;
	/* SCI: Brightness up */
	case KM_F10_KEY:
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x44U;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		data->type = SCI_CODE;
		break;
	/* SCI: Mail */
	case KM_F11_KEY:
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x45U;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		break;
	/* Scan code set 2: Scroll lock */
	case KM_F12_KEY:
		// >> R
		//data->type = FN_SCAN_CODE;
		//if (pressed) {
		//	data->sc.code[0] = 0x7EU;
		//	data->sc.len = 1U;
		//} else {
		//	data->sc.code[0] = 0xF0U;
		//	data->sc.code[1] = 0x7EU;
		//	data->sc.len = 2U;
		//}
		data->type = SCI_CODE;
		if (pressed) {
			data->sci_code = 0x46U;
			data->sc.len = 1U;
		} else {
			/* Clients must do nothng with braek code */
			data->sc.len = 0U;
		}
		// << R
		break;
	/* Scan code set 2: Home via left arrow */
	case KM_LFT_ARROW_KEY:
		data->type = FN_SCAN_CODE;
		if (pressed) {
			data->sc.code[0] = 0xE0U;
			data->sc.code[1] = 0xC6U;
			data->sc.len = 2U;
		} else {
			data->sc.code[0] = 0xE0U;
			data->sc.code[1] = 0xF0U;
			data->sc.code[2] = 0x6CU;
			data->sc.len = 3U;
			}
		break;
	/* Scan code set 2: End via right arrow */
	case KM_RGT_ARROW_KEY:
		data->type = FN_SCAN_CODE;
		if (pressed) {
			data->sc.code[0] = 0xE0U;
			data->sc.code[1] = 0x69U;
			data->sc.len = 2U;
		} else {
			data->sc.code[0] = 0xE0U;
			data->sc.code[1] = 0xF0U;
			data->sc.code[2] = 0x69U;
			data->sc.len = 3U;
			}
		break;
	/* Scan code set 2: Page up via up arrow */
	case KM_UP_ARROW_KEY:
		data->type = FN_SCAN_CODE;
		if (pressed) {
			data->sc.code[0] = 0xE0U;
			data->sc.code[1] = 0x7DU;
			data->sc.len = 2U;
		} else {
			data->sc.code[0] = 0xE0U;
			data->sc.code[1] = 0xF0U;
			data->sc.code[2] = 0x7D;
			data->sc.len = 3U;
			}
		break;
	/* Scan code set 2: Page down via down arrow */
	case KM_DN_ARROW_KEY:
		data->type = FN_SCAN_CODE;
		if (pressed) {
			data->sc.code[0] = 0xE0U;
			data->sc.code[1] = 0x7AU;
			data->sc.len = 2U;
		} else {
			data->sc.code[0] = 0xE0U;
			data->sc.code[1] = 0xF0U;
			data->sc.code[2] = 0x7AU;
			data->sc.len = 3U;
			}
		break;

	case KM_FC_RGB_KILL_SW:
		data->type = VW_CODE;
		if (pressed) {
			LOG_INF("fn+x");
			data->sc.code[0] = 0;
			data->sc.len = 1U;
		} else {
			/* Skip break code */
			data->sc.len = 0U;
		}
	break;
	case KM_FC_IR_KILL_SW:
		data->type = VW_CODE;
		if (pressed) {
			LOG_INF("fn+c");
			data->sc.code[0] = 1;
			data->sc.len = 1U;
		} else {
			/* Skip break code */
			data->sc.len = 0U;
		}
	break;
	case KM_RC_RGB_KILL_SW:
		data->type = VW_CODE;
		if (pressed) {
			LOG_INF("fn+z");
			data->sc.code[0] = 2;
			data->sc.len = 1U;
		} else {
			/* Skip break code */
			data->sc.len = 0U;
		}
	break;

	default:
		return -EINVAL;
	}

	return 0;
}

struct km_api *fujitsu_init(void)
{
	return &fujitu_keyboard_api;
}
