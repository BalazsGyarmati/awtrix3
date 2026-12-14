#include "Apps.h"

#include <map>
#include "icons.h"
#include "MatrixDisplayUi.h"
#include "Functions.h"
#include "MenuManager.h"
#include "PeripheryManager.h"
#include <WiFi.h>
#include "effects.h"
#include "MQTTManager.h"
#include "Overlays.h"
#include "timer.h"

const uint8_t bigdigits_mask[12][7] = {
    {132, 48, 48, 48, 48, 48, 132},      // 0
    {204, 140, 204, 204, 204, 204, 0},   // 1
    {132, 48, 240, 196, 156, 48, 0},     // 2
    {132, 48, 240, 196, 240, 48, 132},   // 3
    {228, 196, 132, 36, 0, 228, 192},    // 4
    {0, 60, 4, 240, 240, 48, 132},       // 5
    {196, 156, 60, 4, 48, 48, 132},      // 6
    {0, 48, 240, 228, 204, 204, 204},    // 7
    {132, 48, 48, 132, 48, 48, 132},     // 8
    {132, 48, 48, 128, 240, 228, 140},   // 9
    {252, 204, 204, 252, 204, 204, 252}, // :
    {252, 252, 252, 252, 252, 252, 252}  // ; (blank)
};

uint32_t COLOR_HOUR_ON = 0xFF0000;   // Rot
uint32_t COLOR_MINUTE_ON = 0x00FF00; // Grün
uint32_t COLOR_SECOND_ON = 0x0000FF; // Blau
uint32_t COLOR_OFF = 0xFFFFFF;       // Weiß

uint16_t nativeAppsCount;

int WEATHER_CODE;
String WEATHER_TEMP;
String WEATHER_HUM;

std::vector<std::pair<String, AppCallback>> Apps;
String currentCustomApp;
std::map<String, CustomApp> customApps;

CustomApp *getCustomAppByName(String name)
{
    return customApps.count(name) ? &customApps[name] : nullptr;
}

String getAppNameByFunction(AppCallback AppFunction)
{
    for (const auto &appPair : Apps)
    {
        if (appPair.second == AppFunction)
        {
            return appPair.first;
        }
    }

    return "";
}

String getAppNameAtIndex(int index)
{
    if (index >= 0 && index < Apps.size())
    {
        return Apps[index].first;
    }
    else
    {
        return "";
    }
}

int findAppIndexByName(const String &name)
{
    auto it = std::find_if(Apps.begin(), Apps.end(), [&name](const std::pair<String, AppCallback> &appPair)
                           { return appPair.first == name; });
    if (it != Apps.end())
    {
        return std::distance(Apps.begin(), it);
    }
    return -1;
}

const char *getTimeFormat()
{
    if (TIME_MODE == 0)
    {
        return TIME_FORMAT.c_str();
    }
    else
    {
        if (TIME_FORMAT.length() > 5)
        {
            return TIME_FORMAT[2] == ' ' ? "%H %M" : "%H:%M";
        }
        else
        {
            return TIME_FORMAT.c_str();
        }
    }
}

void TimeApp(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    if (notifyFlag)
        return;
    CURRENT_APP = "Time";
    currentCustomApp = "";
    const char *timeformat = getTimeFormat();
    static File BIGTIME_BG_GIF;
    static bool BIGTIME_BG_ISGIF = false;
    if (BIGTIME_BG_GIF && TIME_MODE != 5)
    {
        BIGTIME_BG_GIF.close();

        BIGTIME_BG_ISGIF = false;
    }
    if (TIME_MODE == 5)
    {
        char t[20];
        strftime(t, sizeof(t), timeformat, timer_localtime());

        static uint16_t BIGTIME_BG_CURRENTFRAME = 0;
        if (!BIGTIME_BG_ISGIF)
        {
            if (LittleFS.exists("/bigtime.gif"))
            {
                BIGTIME_BG_GIF = LittleFS.open("/bigtime.gif");
                BIGTIME_BG_ISGIF = true;
            }
        }

        if (BIGTIME_BG_ISGIF)
        {
            gifPlayer->playGif(0 + x, 0 + y, &BIGTIME_BG_GIF, BIGTIME_BG_CURRENTFRAME);
            BIGTIME_BG_CURRENTFRAME = gifPlayer->getFrame();
        }
        else
        {
            DisplayManager.drawFilledRect(0 + x, 0 + y, 32, 8, TEXTCOLOR_888);
        }

        t[2] = (timeformat[2] == ' ' && timer_time() % 2) ? ';' : ':';
        t[0] = t[0] == ' ' ? ';' : t[0];
        for (int i = 0; i < 5; i++)
        {
            int xx = i * 7 - (i > 2 ? 2 : 0) - (i == 2);
            matrix->drawBitmap(xx + x, y, bigdigits_mask[t[i] - '0'], 6, 7, 0);
        }

        matrix->drawFastHLine(0 + x, 7 + y, 32, 0);
        matrix->drawFastVLine(6 + x, 0 + y, 7, 0);
        matrix->drawFastVLine(25 + x, 0 + y, 7, 0);
        return;
    }
    else if (TIME_MODE == 6)
    {

        struct tm *currentTime = timer_localtime();
        int hour = currentTime->tm_hour;
        int minute = currentTime->tm_min;
        int second = currentTime->tm_sec;

        auto drawBit = [&](int bit, int x1, int y1, uint32_t colorOn, uint32_t colorOff)
        {
            bool isSet = bit;
            uint32_t color = isSet ? colorOn : colorOff;
            for (int dx = 0; dx < 2; dx++)
            {
                for (int dy = 0; dy < 2; dy++)
                {
                    matrix->drawPixel(x1 + dx + x, y1 + dy + y, color);
                }
            }
        };

        for (int i = 0; i < 6; i++)
        {
            int bitValue = (hour >> (6 - 1 - i)) & 1;
            int x1 = 5 + i * 4;
            int y1 = 0;
            drawBit(bitValue, x1 + x, y1 + y, COLOR_HOUR_ON, COLOR_OFF);
        }

        for (int i = 0; i < 6; i++)
        {
            int bitValue = (minute >> (6 - 1 - i)) & 1;
            int x1 = 5 + i * 4;
            int y1 = 3;
            drawBit(bitValue, x1 + x, y1 + y, COLOR_MINUTE_ON, COLOR_OFF);
        }

        for (int i = 0; i < 6; i++)
        {
            int bitValue = (second >> (6 - 1 - i)) & 1;
            int x1 = 5 + i * 4;
            int y1 = 6;
            drawBit(bitValue, x1 + x, y1 + y, COLOR_SECOND_ON, COLOR_OFF);
        }

        return;
    }

    if (TIME_COLOR > 0)
    {
        DisplayManager.setTextColor(TIME_COLOR);
    }
    else
    {
        DisplayManager.getInstance().resetTextColor();
    }

    char t[20];
    if (timeformat[2] == ' ')
    {
        // blink separator
        char t2[20];
        strcpy(t2, timeformat);
        if (timer_time() % 2)
        {
            t2[2] = ' ';
        }
        else
        {
            t2[2] = ':';
        }
        strftime(t, sizeof(t), t2, timer_localtime());
    }
    else
    {
        strftime(t, sizeof(t), timeformat, timer_localtime());
    }

    int16_t wdPosY;
    int16_t timePosY;
    if (TIME_MODE == 2 || TIME_MODE == 4)
    {
        // week days on top line
        wdPosY = 0;
        timePosY = 7;
    }
    else
    {
        // week days on bottom line
        wdPosY = 7;
        timePosY = 6;
    }

    // time
    DisplayManager.printText(12 + x, timePosY + y, t, TIME_MODE == 0, 2);

    // day of month in calendar box
    if (TIME_MODE > 0)
    {
        int offset;
        char day_str[3];
        sprintf(day_str, "%d", timer_localtime()->tm_mday);

        // calendar box
        DisplayManager.drawFilledRect(x, y, 9, 8, CALENDAR_BODY_COLOR);
        if (TIME_MODE <= 2)
        {
            DisplayManager.drawFilledRect(x, y, 9, 2, CALENDAR_HEADER_COLOR);
        }
        else
        {
            DisplayManager.drawLine(1, 0, 2, 0, 0x000000);
            DisplayManager.drawLine(6, 0, 7, 0, 0x000000);
        }

        // day of month
        if (timer_localtime()->tm_mday < 10)
            offset = 3;
        else
            offset = 1;
        DisplayManager.setCursor(offset + x, 7 + y);
        DisplayManager.setTextColor(CALENDAR_TEXT_COLOR);
        DisplayManager.matrixPrint(day_str);
    }

    if (!SHOW_WEEKDAY)
        return;

    // line of week days
    uint8_t LINE_WIDTH = TIME_MODE > 0 ? 2 : 3;
    uint8_t LINE_SPACING = 1;
    uint8_t LINE_START = TIME_MODE > 0 ? 10 : 2;
    uint8_t dayOffset = START_ON_MONDAY ? 0 : 1;
    for (int i = 0; i <= 6; i++)
    {
        int lineStart = LINE_START + i * (LINE_WIDTH + LINE_SPACING);
        int lineEnd = lineStart + LINE_WIDTH - 1;

        uint32_t color;
        if (i == (timer_localtime()->tm_wday + 6 + dayOffset) % 7)
            color = WDC_ACTIVE; // current day
        else
            color = WDC_INACTIVE; // other days

        DisplayManager.drawLine(lineStart + x, wdPosY + y, lineEnd + x, wdPosY + y, color);
    }
}

// ######## Flame effect for the temperature box ########
// Above TEMP_FLAME_MIN the 9x8 temperature box turns into a fire instead of being
// painted in a flat red. A noise field provides the heat: the digits take their color
// from it (so they flicker between orange, yellow and white), the free pixels around
// them show a dimmed, red-only version of the same fire, and background pixels that are
// enclosed by glyph strokes are forced black so the number stays readable.
#define FLAME_W 9
#define FLAME_H 8
#define FLAME_TICK_MS 45     // animation step, decoupled from the app draw rate
#define FLAME_XSCALE 70      // noise scale across the box
#define FLAME_YSCALE 55      // noise scale along the box
#define FLAME_SPEED 26       // how fast the flames rise
#define FLAME_FALLOFF 26     // heat lost per row towards the top
#define FLAME_GAIN 200       // overall heat amount
#define FLAME_INK_FLOOR 130  // digits never get darker than this palette index
#define FLAME_BG_CAP 170     // keeps the background in the red part of the palette
#define FLAME_BG_SCALE 105   // background brightness

static uint8_t flameHeat[FLAME_W][FLAME_H];
static uint16_t flameNoiseTime = 0;
static uint32_t flameLastTick = 0;
static uint16_t flameInk[FLAME_H];   // digit pixels
static uint16_t flameGuard[FLAME_H]; // background pixels that must stay black
static int flameMaskTemp = INT16_MIN;

static inline bool flameIsInk(int8_t c, int8_t r)
{
    return c >= 0 && c < FLAME_W && r >= 0 && r < FLAME_H && (flameInk[r] & (1 << c));
}

// Builds the ink and guard masks for the currently displayed value. Only recalculated
// when the shown temperature changes.
static void flameBuildMasks(int tempInt, const char *tempStr, int textX, int degreeX, int minusX, int minusW)
{
    if (tempInt == flameMaskTemp)
        return;
    flameMaskTemp = tempInt;

    memset(flameInk, 0, sizeof(flameInk));
    DisplayManager.getTextMask(textX, 6, tempStr, flameInk, FLAME_H, FLAME_W);

    if (degreeX >= 0 && degreeX < FLAME_W)
        flameInk[0] |= (1 << degreeX);

    for (int i = 0; i < minusW; i++)
    {
        if (minusX + i >= 0 && minusX + i < FLAME_W)
            flameInk[4] |= (1 << (minusX + i));
    }

    for (int8_t r = 0; r < FLAME_H; r++)
    {
        flameGuard[r] = 0;
        for (int8_t c = 0; c < FLAME_W; c++)
        {
            if (flameIsInk(c, r))
                continue;
            // A background pixel that has ink on both sides is either a hole inside a
            // glyph or the gap between two digits - lighting it up would blur the number.
            bool horizontal = flameIsInk(c - 1, r) && flameIsInk(c + 1, r);
            bool vertical = flameIsInk(c, r - 1) && flameIsInk(c, r + 1);
            if (horizontal || vertical)
                flameGuard[r] |= (1 << c);
        }
    }
}

// Advances the fire. Time based on purpose: during app transitions the app callback runs
// twice per frame, so a per-call step would make the flames run at double speed.
static void flameTick(uint8_t intensity)
{
    uint32_t now = millis();
    if (now - flameLastTick < FLAME_TICK_MS)
        return;
    flameLastTick = now;

    flameNoiseTime += FLAME_SPEED + (intensity >> 4);
    uint8_t gain = qadd8(FLAME_GAIN, intensity >> 2);

    for (uint8_t c = 0; c < FLAME_W; c++)
    {
        for (uint8_t r = 0; r < FLAME_H; r++)
        {
            uint8_t heat = inoise8(c * FLAME_XSCALE, r * FLAME_YSCALE + flameNoiseTime);
            heat = scale8(heat, gain);
            flameHeat[c][r] = qsub8(heat, (FLAME_H - 1 - r) * FLAME_FALLOFF);
        }
    }
}

static void flameRender(int16_t x, int16_t y)
{
    for (uint8_t r = 0; r < FLAME_H; r++)
    {
        for (uint8_t c = 0; c < FLAME_W; c++)
        {
            uint8_t heat = flameHeat[c][r];
            CRGB color;

            if (flameInk[r] & (1 << c))
            {
                color = ColorFromPalette(HeatColors_p, FLAME_INK_FLOOR + scale8(heat, 255 - FLAME_INK_FLOOR), 255, LINEARBLEND);
            }
            else if (flameGuard[r] & (1 << c))
            {
                continue; // stays black
            }
            else
            {
                color = ColorFromPalette(HeatColors_p, scale8(heat, FLAME_BG_CAP), FLAME_BG_SCALE, LINEARBLEND);
                if (!color.r && !color.g && !color.b)
                    continue;
            }

            DisplayManager.drawPixel(x + c, y + r, ((uint32_t)color.r << 16) | ((uint32_t)color.g << 8) | color.b);
        }
    }
}

// ######## Snow effect for the temperature box ########
// At TEMP_SNOW_MAX and below, snow falls behind the white number onto a snow-covered
// bottom row. Shares the ink and guard masks with the flame effect.
#define SNOW_ROW_MS 180 // time a flake needs to fall one row
#define SNOW_CYCLE 12   // rows until a flake starts over; more than the box height, so there are gaps
#define SNOW_INK 0xFFFFFF

struct SnowFlake
{
    uint8_t col;
    uint8_t start;  // row offset within the cycle
    uint8_t bright; // near flakes are brighter than far ones
};

static const SnowFlake snowFlakes[] = {
    {0, 0, 190}, {2, 5, 115}, {6, 3, 190}, {7, 8, 115}, {1, 9, 115}, {4, 10, 190}, {6, 11, 115}, {8, 5, 190}};

static const uint32_t snowGround[FLAME_W] = {
    0xAFCBF8, 0x9EB9E9, 0x7897CF, 0xA1BCEB, 0xB0CCF9, 0x7F9ED5, 0x89A8DC, 0xB8D1FF, 0x8FADE0};

static void snowPixel(int16_t x, int16_t y, int c, int r, uint8_t level)
{
    if (r < 0 || r >= FLAME_H - 1 || !level)
        return;
    if ((flameInk[r] | flameGuard[r]) & (1 << c))
        return;
    DisplayManager.drawPixel(x + c, y + r, ((uint32_t)scale8(150, level) << 16) | ((uint32_t)scale8(190, level) << 8) | level);
}

static void snowRender(int16_t x, int16_t y, int degreeX)
{
    // Position in 1/256 rows, derived from the clock so that the speed does not depend
    // on how often the app is drawn.
    const uint32_t cycleMs = (uint32_t)SNOW_CYCLE * SNOW_ROW_MS;
    uint32_t phase = (millis() % cycleMs) * 256 / SNOW_ROW_MS;

    for (const SnowFlake &flake : snowFlakes)
    {
        int pos = (phase + flake.start * 256) % (SNOW_CYCLE * 256);
        int row = (pos >> 8) - 2;
        uint8_t frac = pos & 0xFF;
        // A flake between two rows lights both, which makes the fall look smooth.
        snowPixel(x, y, flake.col, row, scale8(flake.bright, 255 - frac));
        snowPixel(x, y, flake.col, row + 1, scale8(flake.bright, frac));
    }

    for (uint8_t c = 0; c < FLAME_W; c++)
        DisplayManager.drawPixel(x + c, y + FLAME_H - 1, snowGround[c]);

    for (uint8_t r = 0; r < FLAME_H; r++)
    {
        for (uint8_t c = 0; c < FLAME_W; c++)
        {
            if (flameInk[r] & (1 << c))
                DisplayManager.drawPixel(x + c, y + r, SNOW_INK);
        }
    }
    // With two digits and a minus sign the degree symbol sits right next to the box.
    DisplayManager.drawPixel(x + degreeX, y, SNOW_INK);
}

// Helper function to get temperature color based on gradient
uint32_t getTempColor(float temp)
{
    if (temp < 0)
        return 0xFFFFFF;  // white (below 0°C)
    else if (temp < 10)
        return 0x0000FF;  // deep blue (0-10°C)
    else if (temp < 19)
        return 0x00BFFF;  // light blue (10-18°C)
    else if (temp < 27)
        return 0x00FF00;  // green (19-26°C)
    else if (temp < 32)
        return 0xFF8C00;  // orange (27-32°C)
    else
        return 0xFF0000;  // red (32°C+)
}

// Helper function to draw temperature display with gauge bar
void drawTemperatureBox(int16_t x, int16_t y, uint8_t timeMode)
{
    // Get temperature value (MQTT with fallback to internal sensor)
    float tempValue = MQTT_TEMP_AVAILABLE ? MQTT_TEMP_VALUE : CURRENT_TEMP;
    
    int tempInt = (int)round(tempValue);
    if (tempInt > 99) tempInt = 99;
    if (tempInt < -99) tempInt = -99;
    
    // Get color based on temperature gradient (same for text and gauge)
    uint32_t tempColor = getTempColor(tempValue);
    
    // Format temperature - use absolute value and draw minus separately
    char temp_str[4];
    int offset;
    int absTemp = (tempInt < 0) ? -tempInt : tempInt;

    if (absTemp < 10)
    {
        // Single digit: center it
        sprintf(temp_str, "%d", absTemp);
        offset = 3;
    }
    else
    {
        // Double digit: left align
        sprintf(temp_str, "%d", absTemp);
        offset = 1;
    }

    // Minus sign for negative temps: 2px wide below -10, 1px otherwise
    int minusX = -1;
    int minusW = 0;
    if (tempInt < 0)
    {
        minusX = 0;
        minusW = (absTemp < 10) ? 2 : 1;
        offset += 1;
    }

    // Degree symbol position (single pixel after the number)
    int degreeX = (absTemp < 10) ? offset + 4 : offset + 7;

    // Hot enough for the flame effect: the whole box burns instead of the flat red
    // number plus gauge bar (the bar is saturated above 32°C anyway). The threshold is
    // compared against the rounded value, so the effect and the number always agree.
    if (TEMP_FLAME && tempInt >= TEMP_FLAME_MIN)
    {
        flameBuildMasks(tempInt, temp_str, offset, degreeX, minusX, minusW);
        flameTick(constrain((tempInt - TEMP_FLAME_MIN) * 32, 0, 255));
        flameRender(x, y);
        return;
    }

    // Cold enough for snow: compared against the rounded value as well.
    if (TEMP_SNOW && tempInt <= TEMP_SNOW_MAX)
    {
        flameBuildMasks(tempInt, temp_str, offset, degreeX, minusX, minusW);
        snowRender(x, y, degreeX);
        return;
    }

    // Draw minus sign for negative temps
    if (minusW > 0)
    {
        if (minusW == 2)
            DisplayManager.drawLine(x + minusX, 4 + y, x + minusX + 1, 4 + y, tempColor);
        else
            DisplayManager.drawPixel(x + minusX, 4 + y, tempColor);
    }

    // Position text on top (y+6 for baseline)
    DisplayManager.setCursor(offset + x, 6 + y);
    DisplayManager.setTextColor(tempColor);
    DisplayManager.matrixPrint(temp_str);
    
    // Degree symbol as single pixel after the number, on the top line
    DisplayManager.drawPixel(degreeX + x, y, tempColor);
    
    // Draw gauge bar on bottom line (9 pixels wide, 1 pixel height)
    // Below 0 = 1px white, 0-32 = 1-9 colored pixels, 32+ = 9 red pixels
    int fillPixels;
    if (tempInt < 0)
        fillPixels = 1;
    else if (tempInt >= 32)
        fillPixels = 9;
    else
        fillPixels = 1 + (tempInt * 8 / 32);  // 1-9 pixels for 0-32°C
    
    uint32_t grayColor = 0x666666;
    for (int i = 0; i < 9; i++)
    {
        if (i < fillPixels)
            DisplayManager.drawPixel(i + x, 7 + y, tempColor);
        else
            DisplayManager.drawPixel(i + x, 7 + y, grayColor);
    }
}

void TempTimeApp(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    if (notifyFlag)
        return;
    CURRENT_APP = "TempTime";
    currentCustomApp = "";
    
    // Skip special time modes (bigtime, binary) - use regular time display
    if (TIME_MODE == 5 || TIME_MODE == 6)
    {
        // For special modes, just show regular time with temp box
        if (TIME_COLOR > 0)
        {
            DisplayManager.setTextColor(TIME_COLOR);
        }
        else
        {
            DisplayManager.getInstance().resetTextColor();
        }
        
        char t[20];
        const char *timeformat = getTimeFormat();
        strftime(t, sizeof(t), timeformat, timer_localtime());
        DisplayManager.printText(12 + x, 6 + y, t, false, 2);
        
        // Draw temperature box
        drawTemperatureBox(x, y, 1);
        
        if (!SHOW_WEEKDAY)
            return;
        
        // Week days on bottom
        uint8_t LINE_WIDTH = 2;
        uint8_t LINE_SPACING = 1;
        uint8_t LINE_START = 10;
        uint8_t dayOffset = START_ON_MONDAY ? 0 : 1;
        for (int i = 0; i <= 6; i++)
        {
            int lineStart = LINE_START + i * (LINE_WIDTH + LINE_SPACING);
            int lineEnd = lineStart + LINE_WIDTH - 1;
            uint32_t color = (i == (timer_localtime()->tm_wday + 6 + dayOffset) % 7) ? WDC_ACTIVE : WDC_INACTIVE;
            DisplayManager.drawLine(lineStart + x, 7 + y, lineEnd + x, 7 + y, color);
        }
        return;
    }

    if (TIME_COLOR > 0)
    {
        DisplayManager.setTextColor(TIME_COLOR);
    }
    else
    {
        DisplayManager.getInstance().resetTextColor();
    }

    const char *timeformat = getTimeFormat();
    char t[20];
    if (timeformat[2] == ' ')
    {
        // blink separator
        char t2[20];
        strcpy(t2, timeformat);
        if (timer_time() % 2)
        {
            t2[2] = ' ';
        }
        else
        {
            t2[2] = ':';
        }
        strftime(t, sizeof(t), t2, timer_localtime());
    }
    else
    {
        strftime(t, sizeof(t), timeformat, timer_localtime());
    }

    int16_t wdPosY;
    int16_t timePosY;
    if (TIME_MODE == 2 || TIME_MODE == 4)
    {
        // week days on top line
        wdPosY = 0;
        timePosY = 7;
    }
    else
    {
        // week days on bottom line
        wdPosY = 7;
        timePosY = 6;
    }

    // time
    DisplayManager.printText(12 + x, timePosY + y, t, TIME_MODE == 0, 2);

    // temperature box (instead of calendar)
    if (TIME_MODE > 0)
    {
        drawTemperatureBox(x, y, TIME_MODE);
    }

    if (!SHOW_WEEKDAY)
        return;

    // line of week days
    uint8_t LINE_WIDTH = TIME_MODE > 0 ? 2 : 3;
    uint8_t LINE_SPACING = 1;
    uint8_t LINE_START = TIME_MODE > 0 ? 10 : 2;
    uint8_t dayOffset = START_ON_MONDAY ? 0 : 1;
    for (int i = 0; i <= 6; i++)
    {
        int lineStart = LINE_START + i * (LINE_WIDTH + LINE_SPACING);
        int lineEnd = lineStart + LINE_WIDTH - 1;

        uint32_t color;
        if (i == (timer_localtime()->tm_wday + 6 + dayOffset) % 7)
            color = WDC_ACTIVE; // current day
        else
            color = WDC_INACTIVE; // other days

        DisplayManager.drawLine(lineStart + x, wdPosY + y, lineEnd + x, wdPosY + y, color);
    }
}

void DateApp(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    if (notifyFlag)
        return;
    CURRENT_APP = "Date";
    currentCustomApp = "";
    if (DATE_COLOR > 0)
    {
        DisplayManager.setTextColor(DATE_COLOR);
    }
    else
    {
        DisplayManager.getInstance().resetTextColor();
    }
    char d[20];
    strftime(d, sizeof(d), DATE_FORMAT.c_str(), timer_localtime());
    DisplayManager.printText(0 + x, 6 + y, d, true, 2);
    if (!SHOW_WEEKDAY)
        return;
    int dayOffset = START_ON_MONDAY ? 0 : 1;
    for (int i = 0; i <= 6; i++)
    {
        if (i == (timer_localtime()->tm_wday + 6 + dayOffset) % 7)
        {
            DisplayManager.drawLine((2 + i * 4) + x, y + 7, (i * 4 + 4) + x, y + 7, WDC_ACTIVE);
        }
        else
        {
            DisplayManager.drawLine((2 + i * 4) + x, y + 7, (i * 4 + 4) + x, y + 7, WDC_INACTIVE);
        }
    }
}

void TempApp(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    if (notifyFlag)
        return;
    CURRENT_APP = "Temperature";
    currentCustomApp = "";
    if (TEMP_COLOR > 0)
    {
        DisplayManager.setTextColor(TEMP_COLOR);
    }
    else
    {
        DisplayManager.getInstance().resetTextColor();
    }
    matrix->drawRGBBitmap(x, y, icon_234, 8, 8);

    if (TEMP_DECIMAL_PLACES > 0)
        DisplayManager.setCursor(8 + x, 6 + y);
    else
        DisplayManager.setCursor(12 + x, 6 + y);

    if (IS_CELSIUS)
    {
        DisplayManager.matrixPrint(CURRENT_TEMP, TEMP_DECIMAL_PLACES);
        DisplayManager.matrixPrint(utf8ascii("°C"));
    }
    else
    {
        double tempF = (CURRENT_TEMP * 9 / 5) + 32;
        DisplayManager.matrixPrint(tempF, TEMP_DECIMAL_PLACES);
        DisplayManager.matrixPrint(utf8ascii("°F"));
    }
}

void HumApp(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    if (notifyFlag)
        return;
    CURRENT_APP = "Humidity";
    currentCustomApp = "";
    if (HUM_COLOR > 0)
    {
        DisplayManager.setTextColor(HUM_COLOR);
    }
    else
    {
        DisplayManager.getInstance().resetTextColor();
    }
    matrix->drawRGBBitmap(x, y + 1, icon_2075, 8, 8);
    DisplayManager.setCursor(14 + x, 6 + y);
    int humidity = CURRENT_HUM;
    DisplayManager.matrixPrint(humidity, 0);
    DisplayManager.matrixPrint("%");
}

#ifndef awtrix2_upgrade
void BatApp(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    if (notifyFlag)
        return;
    CURRENT_APP = "Battery";
    currentCustomApp = "";
    if (BAT_COLOR > 0)
    {
        DisplayManager.setTextColor(BAT_COLOR);
    }
    else
    {
        DisplayManager.getInstance().resetTextColor();
    }
    matrix->drawRGBBitmap(x, y, icon_1486, 8, 8);
    DisplayManager.setCursor(14 + x, 6 + y);
    DisplayManager.matrixPrint(BATTERY_PERCENT, 0); // Ausgabe des Ladezustands
    DisplayManager.matrixPrint("%");
}
#endif

String replacePlaceholders(String text)
{
    int start = 0;
    while ((start = text.indexOf("{{", start)) != -1)
    {
        int end = text.indexOf("}}", start);
        if (end == -1)
        {
            break;
        }
        String placeholder = text.substring(start + 2, end);
        String topic = placeholder;
        text.replace("{{" + placeholder + "}}", MQTTManager.getValueForTopic(topic));
        start = end + 2;
    }
    return text;
}

void ShowCustomApp(String name, FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    // Abort if notifyFlag is set
    if (notifyFlag)
    {
        return;
    }

    // Get custom App by ID
    CustomApp *ca = getCustomAppByName(name);

    // Abort if custom App not found
    if (ca == nullptr)
    {
        return;
    }

    if (!DisplayManager.appIsSwitching)
    {
        if (ca->duration > 0)
        {
            DisplayManager.setAppTime(ca->duration);
        }
    }

    DisplayManager.drawFilledRect(x, y, 32, 8, ca->background);

    if (ca->effect > -1)
    {
        callEffect(matrix, x, y, ca->effect);
    }

    CURRENT_APP = ca->name;
    currentCustomApp = name;

    if ((ca->iconName.length() > 0) && !ca->icon)
    {
        const char *extensions[] = {".jpg", ".gif"};
        bool isGifFlags[] = {false, true};

        for (int i = 0; i < 2; i++)
        {
            String filePath = "/ICONS/" + ca->iconName + extensions[i];
            if (LittleFS.exists(filePath))
            {
                ca->isGif = isGifFlags[i];
                ca->icon = LittleFS.open(filePath);
                ca->currentFrame = 0;
                break;
            }
        }
    }

    bool hasIcon = ca->icon || ca->jpegDataSize > 0;

    uint16_t textWidth = 0;
    if (!ca->fragments.empty())
    {
        for (const auto &fragment : ca->fragments)
        {
            String replacedFragment = replacePlaceholders(fragment);
            textWidth += getTextWidth(replacedFragment.c_str(), ca->textCase);
        }
    }
    else
    {
        String replacedText = replacePlaceholders(ca->text);
        textWidth = getTextWidth(replacedText.c_str(), ca->textCase);
    }

    uint16_t availableWidth = (hasIcon) ? 24 : 32;

    bool noScrolling = textWidth <= availableWidth;
    int iconWidth;
    auto renderFirst = [&]()
    {
        if (hasIcon)
        {
            if (ca->pushIcon > 0 && !noScrolling)
            {
                if (ca->iconPosition < 0 && ca->iconWasPushed == false && ca->scrollposition > 8)
                {
                    if (state->appState == FIXED)
                        ca->iconPosition += movementFactor;
                }
                if (ca->scrollposition < (9 - ca->textOffset) && !ca->iconWasPushed)
                {
                    ca->iconPosition = ca->scrollposition - 9 + ca->textOffset;

                    if (ca->iconPosition <= -9 - ca->textOffset)
                    {
                        ca->iconWasPushed = true;
                    }
                }
            }
            if (ca->isGif)
            {
                iconWidth = gifPlayer->playGif(x + ca->iconPosition + ca->iconOffset, y, &ca->icon, ca->currentFrame);
                ca->currentFrame = gifPlayer->getFrame();
            }
            else
            {
                iconWidth = 8;
                if (ca->jpegDataSize > 0)
                {
                    DisplayManager.drawJPG(x + ca->iconPosition + ca->iconOffset, y, ca->jpegDataBuffer, ca->jpegDataSize);
                }
                else
                {
                    DisplayManager.drawJPG(x + ca->iconPosition + ca->iconOffset, y, ca->icon);
                }
            }
            if (!noScrolling)
            {
                if (ca->progress > -1)
                {
                    DisplayManager.drawLine(iconWidth + x + ca->iconPosition, 0 + y, iconWidth + x + ca->iconPosition, 6 + y, ca->background);
                }
                else
                {
                    DisplayManager.drawLine(iconWidth + x + ca->iconPosition, 0 + y, iconWidth + x + ca->iconPosition, 7 + y, ca->background);
                }
            }
        }

        if (ca->drawInstructions.length() > 0)
        {
            DisplayManager.processDrawInstructions(x, y, ca->drawInstructions);
        }

        if (ca->progress > -1)
        {
            DisplayManager.drawProgressBar((hasIcon ? 8 : 0), 7 + y, ca->progress, ca->pColor, ca->pbColor);
        }

        if (ca->barSize > 0)
        {
            DisplayManager.drawBarChart(x, y, ca->barData, ca->barSize, hasIcon, ca->color, ca->barBG);
        }

        if (ca->lineSize > 0)
        {
            DisplayManager.drawLineChart(x, y, ca->lineData, ca->lineSize, hasIcon, ca->color);
        }
    };

    if (ca->topText)
    {
        renderFirst();
    }

    if ((ca->repeat > 0) && (textWidth > availableWidth) && (state->appState == FIXED))
    {
        DisplayManager.setAutoTransition(false);
    }
    else
    {
        DisplayManager.setAutoTransition(true);
    }

    if (textWidth > availableWidth && !(state->appState == IN_TRANSITION))
    {
        if (ca->scrollposition + ca->textOffset <= (-textWidth))
        {
            if (ca->iconWasPushed && ca->pushIcon == 2)
            {
                ca->iconWasPushed = false;
            }
            if ((ca->currentRepeat + 1 >= ca->repeat) && (ca->repeat > 0))
            {
                DisplayManager.setAutoTransition(true);
                ca->currentRepeat = 0;
                DisplayManager.nextApp();
                ca->scrollDelay = 0;
                ca->scrollposition = 9 + ca->textOffset;
                return;
            }
            else if (ca->repeat > 0)
            {
                ++ca->currentRepeat;
            }
            ca->scrollDelay = 0;
            ca->scrollposition = 9 + ca->textOffset;
        }
    }
    if (!noScrolling)
    {
        if ((ca->scrollDelay > MATRIX_FPS) || ((hasIcon ? ca->textOffset + 9 : ca->textOffset) > 31))
        {
            if (state->appState == FIXED && !ca->noScrolling)
            {
                if (ca->scrollSpeed == -1)
                {
                    ca->scrollposition -= movementFactor * ((float)SCROLL_SPEED / 100);
                }
                else
                {
                    ca->scrollposition -= movementFactor * (ca->scrollSpeed / 100);
                }
            }
        }
        else
        {
            ++ca->scrollDelay;
            if (hasIcon)
            {
                if (ca->iconWasPushed && ca->pushIcon == 1)
                {
                    ca->scrollposition = 0 + ca->textOffset;
                }
                else
                {
                    ca->scrollposition = 9 + ca->textOffset;
                }
            }
            else
            {
                ca->scrollposition = 0 + ca->textOffset;
            }
        }
    }

    int16_t textX;
    if (ca->center)
    {
        textX = hasIcon ? ((24 - textWidth) / 2) + 9 : ((32 - textWidth) / 2);
    }
    else
    {
        textX = hasIcon ? 9 : 0;
    }

    String text = replacePlaceholders(ca->text);

    if (noScrolling)
    {
        ca->repeat = -1; // Disable repeat if text is too short for scrolling

        if (!ca->fragments.empty())
        {
            int16_t fragmentX = textX + ca->textOffset;
            for (size_t i = 0; i < ca->fragments.size(); ++i)
            {
                String text = replacePlaceholders(ca->fragments[i]);
                DisplayManager.setTextColor(TextEffect(ca->colors[i], ca->fade, ca->blink));
                DisplayManager.printText(x + fragmentX, y + 6, text.c_str(), false, ca->textCase);
                fragmentX += getTextWidth(text.c_str(), ca->textCase);
            }
        }
        else
        {
            String text = replacePlaceholders(ca->text);
            if (ca->rainbow)
            {
                DisplayManager.HSVtext(x + textX + ca->textOffset, 6 + y, text.c_str(), false, ca->textCase);
            }
            else if (ca->gradient[0] > -1 && ca->gradient[1] > -1)
            {
                DisplayManager.GradientText(x + textX + ca->textOffset, 6 + y, text.c_str(), ca->gradient[0], ca->gradient[1], false, ca->textCase);
            }
            else
            {
                DisplayManager.setTextColor(TextEffect(ca->color, ca->fade, ca->blink));
                DisplayManager.printText(x + textX + ca->textOffset, y + 6, text.c_str(), false, ca->textCase);
            }
        }
    }
    else
    {
        if (!ca->fragments.empty())
        {
            int16_t fragmentX = ca->scrollposition + ca->textOffset;
            for (size_t i = 0; i < ca->fragments.size(); ++i)
            {
                String text = replacePlaceholders(ca->fragments[i]);
                DisplayManager.setTextColor(TextEffect(ca->colors[i], ca->fade, ca->blink));
                DisplayManager.printText(x + fragmentX, y + 6, text.c_str(), false, ca->textCase);
                fragmentX += getTextWidth(text.c_str(), ca->textCase);
            }
        }
        else
        {
            if (ca->rainbow)
            {
                DisplayManager.HSVtext(x + ca->scrollposition + ca->textOffset, 6 + y, text.c_str(), false, ca->textCase);
            }
            else if (ca->gradient[0] > -1 && ca->gradient[1] > -1)
            {
                DisplayManager.GradientText(x + ca->scrollposition + ca->textOffset, 6 + y, text.c_str(), ca->gradient[0], ca->gradient[1], false, ca->textCase);
            }
            else
            {
                DisplayManager.setTextColor(TextEffect(ca->color, ca->fade, ca->blink));
                DisplayManager.printText(x + ca->scrollposition + ca->textOffset, 6 + y, text.c_str(), false, ca->textCase);
            }
        }
    }

    if (!ca->topText)
    {
        renderFirst();
    }

    if (ca->lifeTimeEnd)
    {
        DisplayManager.drawRect(x, y, 32 + x, 8 + y, 0x6e0700);
    }

    if (!ca->overlay == NONE)
    {
        EffectOverlay(matrix, x, y, ca->overlay);
    }

    DisplayManager.getInstance().resetTextColor();
}

// Unattractive to have a function for every customapp wich does the same, but currently still no other option found TODO

void CApp1(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp1);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp2(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp2);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp3(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp3);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp4(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp4);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp5(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp5);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp6(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp6);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp7(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp7);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp8(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp8);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp9(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp9);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp10(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp10);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp11(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp11);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp12(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp12);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp13(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp13);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp14(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp14);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp15(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp15);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp16(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp16);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp17(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp17);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp18(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp18);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp19(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp19);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void CApp20(FastLED_NeoMatrix *matrix, MatrixDisplayUiState *state, int16_t x, int16_t y, GifPlayer *gifPlayer)
{
    String name = getAppNameByFunction(CApp20);
    ShowCustomApp(name, matrix, state, x, y, gifPlayer);
}

void (*customAppCallbacks[20])(FastLED_NeoMatrix *, MatrixDisplayUiState *, int16_t, int16_t, GifPlayer *) = {CApp1, CApp2, CApp3, CApp4, CApp5, CApp6, CApp7, CApp8, CApp9, CApp10, CApp11, CApp12, CApp13, CApp14, CApp15, CApp16, CApp17, CApp18, CApp19, CApp20};
