#pragma once

// ============================================================
// Hardware pin assignments
// ============================================================

#define LED_STRIP_PIN       16    // WS2811 strip      → GPIO 16
#define LED_STARS_PIN        4    // TM1814 stars       → GPIO 4  (ch 0)
#define LED_DESKLIGHT_PIN    3    // TM1814 desk light  → GPIO 3  (ch 1)

#define DMX_TX_PIN          20    // Built-in SIT3088 RS-485 TX
#define DMX_DE_PIN          34    // SIT3088 direction-enable (HIGH = transmit)

// ============================================================
// LED counts
// ============================================================

#define LED_WS2811_COUNT        70
#define LED_TM1814_STARS_COUNT   8
#define LED_TM1814_DESK_COUNT   17

// ============================================================
// DMX / PX709 addressing
// ============================================================

#define DMX_START_ADDR      1
#define DMX_NUM_CHANNELS    4

// PX709 channel map (confirmed via DMX master test)
#define DMX_CH_WHITE        1
#define DMX_CH_BLUE         2
#define DMX_CH_GREEN        3
#define DMX_CH_RED          4

// ============================================================
// Preset slots
// ============================================================

#define PRESET_MAX          8
#define PRESET_INITIAL      4

// ============================================================
// Downlight CCT calibration
// 4 CCT points × 2 brightness rows — bilinear interpolation.
// CCT slider:  0=warm  64=white  191=mid  255=cool
// ============================================================

// 100% brightness row (slider = 255)
#define DL_100_WARM_R   255
#define DL_100_WARM_G    52
#define DL_100_WARM_B     9
#define DL_100_WARM_W     0

#define DL_100_WHITE_R  255
#define DL_100_WHITE_G   60
#define DL_100_WHITE_B   21
#define DL_100_WHITE_W    0

#define DL_100_MID_R     60
#define DL_100_MID_G     96
#define DL_100_MID_B    255
#define DL_100_MID_W      0

#define DL_100_COOL_R    58
#define DL_100_COOL_G    96
#define DL_100_COOL_B   255
#define DL_100_COOL_W     0

// 25% brightness row (slider = 64)
#define DL_25_WARM_R     56
#define DL_25_WARM_G     33
#define DL_25_WARM_B      4
#define DL_25_WARM_W      0

#define DL_25_WHITE_R    64
#define DL_25_WHITE_G    53
#define DL_25_WHITE_B    18
#define DL_25_WHITE_W     0

#define DL_25_MID_R      49
#define DL_25_MID_G      58
#define DL_25_MID_B      64
#define DL_25_MID_W       0

#define DL_25_COOL_R     40
#define DL_25_COOL_G     58
#define DL_25_COOL_B     64
#define DL_25_COOL_W      0

// Brightness slider value that maps to the 25% row
#define DL_LOW_BRI       64

// CCT segment boundaries
#define DL_CCT_WHITE     64
#define DL_CCT_MID      191
