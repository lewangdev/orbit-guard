#pragma once

// Keep only the selected string literal, including in printf-style IDF logs.
#if defined(ORBIT_LOG_EN) && ORBIT_LOG_EN
#define BSP_TEXT(zh, en) en
#else
#define BSP_TEXT(zh, en) zh
#endif
