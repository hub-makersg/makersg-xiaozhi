#pragma once

// Màn 240 x 320 (2.8", LAND) và màn 320 x 480 (3.5", 4.0", PORT) dùng hai bộ hình khác nhau, mỗi bộ
// dùng cho cả hai chiều đặt máy. Mỗi bo chỉ biên dịch bộ của
// mình; bản chạy thử trên máy tính (tests/) biên dịch cả hai.
#ifdef MAKERSG_UI_PC
#define MAKERSG_UI_LAND 1
#define MAKERSG_UI_PORT 1
#else
#include "config.h"
#define MAKERSG_UI_LAND (DISPLAY_WIDTH <= 240 || DISPLAY_HEIGHT <= 240)
#define MAKERSG_UI_PORT (!MAKERSG_UI_LAND)
#endif
