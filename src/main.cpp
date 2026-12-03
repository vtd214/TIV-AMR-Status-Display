#include <Arduino.h>
#include <TFT_eSPI.h>
#include <Preferences.h>
#include "telemetry.h"

// ==========================================
// HARDWARE
// ==========================================

TFT_eSPI tft;
TFT_eSprite tile(&tft);
Preferences prefs;

uint16_t calData[5] = {
    269, 3406, 433, 3223, 3
};

// ==========================================
// COLOR PALETTE
// ==========================================

const uint16_t BG     = 0x0883;
const uint16_t PANEL  = 0x10E5;
const uint16_t MUTED  = 0x94B7;
const uint16_t WHITE  = 0xF79E;
const uint16_t GREEN  = 0x4F50;
const uint16_t RED    = 0xFA49;
const uint16_t YELLOW = 0xFDC8;
const uint16_t TRACK  = 0x31EB;
const uint16_t ACTIVE = 0x120B;

uint16_t accent = 0x3DFF;

// ==========================================
// SETTINGS
// ==========================================

bool autoFull = true;
bool animate = true;
bool purple = false;
bool prefsOK = false;
bool overrideFull = false;

int lowBattery = 20;

enum Page {
    HOME,
    MOTORS,
    SYSTEM,
    SETTINGS,
    FULL
};

Page page = HOME;

enum Status {
    LOST,
    FAULT,
    RUN,
    IDLE,
    UNKNOWN
};

// ==========================================
// ROBOT STATUS
// ==========================================

Status status() {

    if (!telemetry.connected())
        return LOST;

    if (telemetry.fault == 1)
        return FAULT;

    if (telemetry.moving())
        return RUN;

    if (telemetry.motionKnown())
        return IDLE;

    return UNKNOWN;
}

const char* statusText(Status s) {

    switch (s) {

        case LOST:
            return "LINK LOST";

        case FAULT:
            return "SYSTEM FAULT";

        case RUN:
            return "RUNNING";

        case IDLE:
            return "STANDBY";

        default:
            return "MOTION N/A";
    }
}

uint16_t statusColor(Status s) {

    return s == RUN ? GREEN
         : s == IDLE ? YELLOW
         : s == UNKNOWN ? MUTED
         : RED;
}

const char* modeText() {

    if (!telemetry.connected() ||
        telemetry.mode < 0)
        return "MODE N/A";

    return telemetry.mode
           ? "AUTO MODE"
           : "MANUAL MODE";
}

const char* sourceText() {

    if (!telemetry.received)
        return "NO SOURCE";

    return telemetry.live
           ? "LIVE SOURCE"
           : "SIMULATION";
}

// ==========================================
// DRAWING UTILITIES
// ==========================================

template<class D>
void txt(
    D& d,
    const String& s,
    int x,
    int y,
    uint16_t fg,
    uint16_t bg,
    int font = 2,
    int datum = TL_DATUM
) {

    d.setTextSize(1);
    d.setTextFont(font);
    d.setTextDatum(datum);
    d.setTextColor(fg, bg);
    d.drawString(s, x, y);
}

void panel(int x, int y, int w, int h) {

    tft.fillRoundRect(
        x, y, w, h, 8, PANEL
    );
}

template<class D>
void bar(
    D& d,
    int x,
    int y,
    int w,
    int h,
    float pct,
    uint16_t color
) {

    d.fillRoundRect(
        x, y, w, h, h / 2, TRACK
    );

    int n = int(
        w * constrain(
            pct, 0.0f, 100.0f
        ) / 100
    );

    if (n >= h) {

        d.fillRoundRect(
            x, y, n, h, h / 2, color
        );

    } else if (n > 0) {

        d.fillRect(x, y, n, h, color);
    }
}

// ==========================================
// SPRITE RENDERING
// ==========================================

template<class F>
void region(
    int x,
    int y,
    int w,
    int h,
    uint16_t bg,
    F draw
) {
    tft.fillRect(x, y, w, h, bg);
    draw(tft, x, y);
}

// ==========================================
// HEADER
// ==========================================

void header() {

    txt(tft, "TIV",
        12, 8, accent, BG, 4);

    txt(tft, "AMR-01",
        75, 10, WHITE, BG, 2);

    txt(tft, "STATUS DISPLAY",
        75, 27, MUTED, BG, 1);

    tft.drawFastHLine(
        12, 47, 456, TRACK
    );
}

void linkHeader() {

    bool link = telemetry.connected();

    region(
        320, 8, 148, 34, BG,

        [&](auto& d, int x, int y) {

            d.fillCircle(
                x + 5,
                y + 9,
                4,
                link ? GREEN : RED
            );

            txt(
                d,
                link ? "USB ONLINE" : "OFFLINE",
                x + 145,
                y + 1,
                link ? GREEN : RED,
                BG,
                2,
                TR_DATUM
            );

            txt(
                d,
                sourceText(),
                x + 145,
                y + 20,
                MUTED,
                BG,
                1,
                TR_DATUM
            );
        }
    );
}

void alertHeader() {

    Status s = status();

    bool low =
        telemetry.connected() &&
        telemetry.battery >= 0 &&
        telemetry.battery < lowBattery;

    region(
        190, 8, 125, 34, BG,

        [&](auto& d, int x, int y) {

            txt(
                d,
                statusText(s),
                x + 62,
                y + 5,
                statusColor(s),
                BG,
                1,
                MC_DATUM
            );

            if (low) {

                txt(
                    d,
                    "LOW BATTERY",
                    x + 62,
                    y + 21,
                    RED,
                    BG,
                    1,
                    MC_DATUM
                );
            }
        }
    );
}

// ==========================================
// NAVIGATION BAR
// ==========================================

void nav() {

    const char* names[] = {
        "HOME",
        "MOTORS",
        "SYSTEM",
        "SETTINGS"
    };

    for (int i = 0; i < 4; i++) {

        int x = 12 + i * 115;

        uint16_t b =
            page == i ? ACTIVE : PANEL;

        tft.fillRoundRect(
            x, 282, 111, 34, 6, b
        );

        if (page == i) {

            tft.drawRoundRect(
                x, 282, 111, 34, 6, accent
            );
        }

        txt(
            tft,
            names[i],
            x + 55,
            299,
            page == i ? accent : MUTED,
            b,
            2,
            MC_DATUM
        );
    }
}

// ==========================================
// HOME PAGE - STATIC ELEMENTS
// ==========================================

void homeStatic() {

    panel(12, 56, 456, 60);

    panel(12, 124, 224, 104);
    panel(244, 124, 224, 104);

    txt(tft, "BATTERY",
        24, 132, MUTED, PANEL);

    txt(tft, "VELOCITY",
        256, 132, MUTED, PANEL);

    txt(tft, "Power system",
        24, 208, MUTED, PANEL);

    txt(tft, "Linear velocity",
        256, 208, MUTED, PANEL);

    panel(12, 235, 148, 39);
    panel(166, 235, 148, 39);
    panel(320, 235, 148, 39);

    txt(tft, "STM32",
        23, 238, MUTED, PANEL, 1);

    txt(tft, "ROS 2",
        177, 238, MUTED, PANEL, 1);

    txt(tft, "USB",
        331, 238, MUTED, PANEL, 1);

    txt(tft, "N/A",
        23, 251, MUTED, PANEL);

    txt(tft, "N/A",
        177, 251, MUTED, PANEL);
}

// ==========================================
// HOME PAGE - DYNAMIC STATUS
// ==========================================

void homeStatus() {

    Status s = status();

    uint16_t c = statusColor(s);

    region(
        20, 61, 440, 50, PANEL,

        [&](auto& d, int x, int y) {

            d.drawCircle(
                x + 18, y + 25, 12, c
            );

            d.drawFastHLine(
                x + 11, y + 25, 14, c
            );

            txt(
                d, "ROBOT STATUS",
                x + 40, y + 1,
                MUTED, PANEL, 1
            );

            txt(
                d, statusText(s),
                x + 40, y + 16,
                c, PANEL, 4
            );

            d.fillRoundRect(
                x + 323,
                y + 8,
                115, 32, 6, ACTIVE
            );

            txt(
                d, modeText(),
                x + 380, y + 24,
                accent, ACTIVE,
                2, MC_DATUM
            );
        }
    );
}

// ==========================================
// BATTERY CARD
// ==========================================

void batteryTile() {

    bool known =
        telemetry.connected() &&
        telemetry.battery >= 0;

    int b = telemetry.battery;

    uint16_t c =
        b < lowBattery ? RED
        : b < 40 ? YELLOW
        : GREEN;

    region(
        24, 151, 200, 55, PANEL,

        [&](auto& d, int x, int y) {

            txt(
                d,
                known ? String(b) + "%" : "N/A",
                x, y,
                known ? c : MUTED,
                PANEL, 4
            );

            bar(
                d,
                x, y + 41,
                200, 8,
                known ? b : 0,
                c
            );
        }
    );
}

// ==========================================
// VELOCITY CARD
// ==========================================

void velocityTile() {

    bool known =
        telemetry.connected() &&
        telemetry.speed >= 0;

    region(
        256, 151, 200, 55, PANEL,

        [&](auto& d, int x, int y) {

            txt(
                d,
                known
                    ? String(telemetry.speed, 2)
                      + " m/s"
                    : "N/A",
                x, y,
                known ? WHITE : MUTED,
                PANEL, 4
            );

            bar(
                d,
                x, y + 41,
                200, 8,
                known
                    ? telemetry.speed * 100
                    : 0,
                accent
            );
        }
    );
}

void usbTile() {

    bool link = telemetry.connected();

    region(
        331, 250, 126, 20, PANEL,

        [&](auto& d, int x, int y) {

            txt(
                d,
                link ? "CONNECTED" : "TIMEOUT",
                x, y,
                link ? GREEN : RED,
                PANEL
            );
        }
    );
}

// ==========================================
// MOTORS PAGE
// ==========================================

void motorsStatic() {

    txt(
        tft, "MOTOR MONITOR",
        12, 54, accent, BG, 4
    );

    for (int i = 0; i < 4; i++) {

        int x = 12 + i % 2 * 232;
        int y = 88 + i / 2 * 94;

        panel(x, y, 224, 84);

        txt(
            tft,
            "MOTOR " + String(i + 1),
            x + 12, y + 6,
            MUTED, PANEL
        );
    }
}

void motorTile(int i) {

    int x = 24 + i % 2 * 232;
    int y = 113 + i / 2 * 94;

    bool known =
        telemetry.connected() &&
        telemetry.rpm[i] != 32767;

    int r = telemetry.rpm[i];

    region(
        x, y, 200, 54, PANEL,

        [&](auto& d, int a, int b) {

            txt(
                d,
                known
                    ? String(r) + " RPM"
                    : "N/A",
                a, b,
                known ? WHITE : MUTED,
                PANEL, 4
            );

            txt(
                d,
                !known ? "NO DATA"
                : abs(r) > 3 ? "ROTATING"
                : "STOPPED",
                a, b + 32,
                !known ? MUTED
                : abs(r) > 3 ? accent
                : YELLOW,
                PANEL
            );
        }
    );
}

// ==========================================
// SYSTEM DIAGNOSTICS
// ==========================================

void systemStatic() {

    txt(
        tft, "SYSTEM DIAGNOSTICS",
        12, 54, accent, BG, 4
    );

    const char* labels[] = {

        "ESP32",
        "USB telemetry",
        "Raspberry Pi",
        "STM32 / RS485",
        "BMI088 / LiDAR",
        "ROS 2 / Nav2"
    };

    for (int i = 0; i < 6; i++) {

        int y = 83 + i * 31;

        panel(12, y, 456, 27);

        txt(
            tft,
            labels[i],
            24, y + 5,
            WHITE, PANEL
        );

        if (i != 1) {

            txt(
                tft,
                i == 0 ? "ONLINE" : "N/A",
                455, y + 5,
                i == 0 ? GREEN : MUTED,
                PANEL,
                2,
                TR_DATUM
            );
        }
    }
}

void systemLink() {

    region(
        300, 117, 155, 20, PANEL,

        [&](auto& d, int x, int y) {

            txt(
                d,
                telemetry.connected()
                    ? "CONNECTED"
                    : "TIMEOUT",
                x + 155, y,
                telemetry.connected()
                    ? GREEN
                    : RED,
                PANEL,
                2,
                TR_DATUM
            );
        }
    );
}

// ==========================================
// SETTINGS PAGE
// ==========================================

void settings() {

    txt(
        tft, "DISPLAY SETTINGS",
        12, 54, accent, BG, 4
    );

    const char* labels[] = {

        "Auto running screen",
        "Animation",
        "Color theme",
        "Low battery threshold",
        "Touch calibration"
    };

    String vals[] = {

        autoFull ? "ON" : "OFF",
        animate ? "ON" : "OFF",
        purple ? "PURPLE" : "CYAN",
        String(lowBattery) + "%",
        "SAVED"
    };

    for (int i = 0; i < 5; i++) {

        int y = 86 + i * 37;

        panel(12, y, 456, 32);

        txt(
            tft,
            labels[i],
            24, y + 8,
            WHITE, PANEL
        );

        txt(
            tft,
            vals[i],
            454, y + 8,
            accent, PANEL,
            2, TR_DATUM
        );
    }

    txt(
        tft,
        prefsOK
          ? "V3.0 | Tap a row to change"
          : "V3.0 | Settings not persistent",
        12, 272,
        MUTED, BG, 1
    );
}

void saveSettings() {

    if (prefsOK) {

        prefs.putBool("auto", autoFull);

        prefs.putBool("anim", animate);

        prefs.putBool("purple", purple);

        prefs.putInt("low", lowBattery);
    }
}

// ==========================================
// FULL SCREEN RUNNING
// ==========================================

void fullStatic() {

    txt(
        tft, "AMR RUNNING",
        240, 196,
        GREEN, BG,
        4, MC_DATUM
    );

    txt(
        tft, "MOTION ACTIVE",
        240, 222,
        MUTED, BG,
        2, MC_DATUM
    );

    txt(
        tft, "Tap anywhere for dashboard",
        240, 307,
        MUTED, BG,
        2, MC_DATUM
    );
}

// ==========================================
// RUNNING ANIMATION
// ==========================================

void fullAnim() {

    int phase =
        animate ? (millis() / 120) % 12 : 0;

    region(
        180, 59, 120, 120, BG,

        [&](auto& d, int x, int y) {

            int cx = x + 60;
            int cy = y + 60;

            d.drawCircle(
                cx, cy, 50, TRACK
            );

            for (int i = 0; i < 12; i++) {

                float a = i * PI / 6;

                int px =
                    cx + int(49 * cosf(a));

                int py =
                    cy + int(49 * sinf(a));

                d.fillCircle(
                    px, py, 5,
                    (i - phase + 12) % 12 < 4
                        ? GREEN
                        : TRACK
                );
            }

            // Robot chassis

            d.drawRoundRect(
                cx - 19,
                cy - 25,
                38, 50, 4,
                accent
            );

            // Four wheels

            for (int xx = -26;
                 xx <= 20;
                 xx += 46) {

                for (int yy = -22;
                     yy <= 10;
                     yy += 32) {

                    d.fillRoundRect(
                        cx + xx,
                        cy + yy,
                        6, 12, 2,
                        accent
                    );
                }
            }

            // Forward direction

            d.fillTriangle(
                cx, cy - 17,
                cx - 7, cy - 6,
                cx + 7, cy - 6,
                accent
            );
        }
    );
}

void fullValues() {

    region(
        12, 244, 456, 40, BG,

        [&](auto& d, int x, int y) {

            String v =
                telemetry.speed >= 0
                ? String(telemetry.speed, 2)
                  + " m/s"
                : "N/A";

            String b =
                telemetry.battery >= 0
                ? String(telemetry.battery) + "%"
                : "N/A";

            txt(
                d,
                "SPEED  " + v,
                x + 10, y + 8,
                WHITE, BG
            );

            txt(
                d,
                "BATTERY  " + b,
                x + 446, y + 8,
                telemetry.battery >= 0 &&
                telemetry.battery < lowBattery
                    ? RED : WHITE,
                BG,
                2,
                TR_DATUM
            );
        }
    );
}

// ==========================================
// DISPLAY CACHE
// ==========================================

struct Cache {

    bool valid = false;
    bool link = false;
    bool live = false;
    bool received = false;

    int s = -1;
    int mode = -2;
    int battery = -2;

    int rpm[4] = {};

    float speed = -2;
};

Cache cache;

// ==========================================
// SELECTIVE UPDATE
// ==========================================

void update() {

    bool link = telemetry.connected();

    bool force = !cache.valid;

    int s = status();

    bool conn =
        force ||
        link != cache.link ||
        telemetry.live != cache.live ||
        telemetry.received != cache.received;

    bool b =
        conn ||
        telemetry.battery != cache.battery;

    bool v =
        conn ||
        telemetry.speed != cache.speed;

    if (conn)
        linkHeader();

    if (conn || s != cache.s || b)
        alertHeader();

    if (page == HOME) {

        if (conn ||
            s != cache.s ||
            telemetry.mode != cache.mode)
            homeStatus();

        if (b)
            batteryTile();

        if (v)
            velocityTile();

        if (conn)
            usbTile();

    } else if (page == MOTORS) {

        for (int i = 0; i < 4; i++) {

            if (conn ||
                telemetry.rpm[i] != cache.rpm[i])
                motorTile(i);
        }

    } else if (page == SYSTEM) {

        if (conn)
            systemLink();

    } else if (page == FULL) {

        if (b || v)
            fullValues();
    }

    cache.valid = true;
    cache.link = link;
    cache.live = telemetry.live;
    cache.received = telemetry.received;

    cache.s = s;
    cache.mode = telemetry.mode;
    cache.battery = telemetry.battery;
    cache.speed = telemetry.speed;

    for (int i = 0; i < 4; i++) {

        cache.rpm[i] = telemetry.rpm[i];
    }
}

// ==========================================
// FULL PAGE DRAWING
// ==========================================

void drawPage() {

    tft.fillScreen(BG);

    header();

    switch (page) {

        case HOME:
            homeStatic();
            break;

        case MOTORS:
            motorsStatic();
            break;

        case SYSTEM:
            systemStatic();
            break;

        case SETTINGS:
            settings();
            break;

        case FULL:
            fullStatic();
            fullAnim();
            break;
    }

    if (page != FULL)
        nav();

    cache.valid = false;

    update();
}

void changePage(Page p) {

    if (p != page) {

        page = p;

        drawPage();
    }
}

// ==========================================
// TOUCH CONTROLLER
// ==========================================

void handleTouch() {

    static bool was = false;

    static uint32_t last = 0;

    uint16_t x, y;

    bool pressed = tft.getTouch(&x, &y);

    if (pressed &&
        !was &&
        millis() - last >= 200) {

        last = millis();

        if (page == FULL) {

            overrideFull = true;

            changePage(HOME);

        } else if (
            y >= 282 &&
            y < 316 &&
            x >= 12 &&
            x < 468 &&
            ((x - 12) % 115) < 111
        ) {

            int i = (x - 12) / 115;

            if (i < 4)
                changePage(Page(i));

        } else if (
            page == SETTINGS &&
            x >= 12 &&
            x < 468 &&
            y >= 86 &&
            y < 234
        ) {

            int i = (y - 86) / 37;

            if (i == 0) {

                autoFull = !autoFull;
                overrideFull = true;

            } else if (i == 1) {

                animate = !animate;

            } else if (i == 2) {

                purple = !purple;

                accent =
                    purple ? 0xA45F : 0x3DFF;

            } else if (i == 3) {

                lowBattery += 5;

                if (lowBattery > 40)
                    lowBattery = 10;
            }

            saveSettings();

            drawPage();

        } else if (
            page == HOME &&
            y >= 235 &&
            y < 274 &&
            x >= 12 &&
            x < 468
        ) {

            changePage(SYSTEM);
        }
    }

    was = pressed;
}

// ==========================================
// SETUP
// ==========================================

void setup() {

    Serial.begin(115200);

    tft.init();

    tft.setRotation(1);

    tft.setTouch(calData);

    // Load persistent settings

    prefsOK = prefs.begin(
        "amr-display", false
    );

    if (prefsOK) {

        autoFull =
            prefs.getBool("auto", true);

        animate =
            prefs.getBool("anim", true);

        purple =
            prefs.getBool("purple", false);

        lowBattery = constrain(
            prefs.getInt("low", 20),
            10, 40
        );
    }

    accent =
        purple ? 0xA45F : 0x3DFF;

    // Boot logo

    tft.fillScreen(BG);

    txt(
        tft, "TIV",
        240, 115,
        accent, BG,
        4, MC_DATUM
    );

    txt(
        tft, "AMR STATUS DISPLAY",
        240, 165,
        WHITE, BG,
        4, MC_DATUM
    );

    txt(
        tft, "V3.0",
        240, 205,
        MUTED, BG,
        2, MC_DATUM
    );

    for (int i = 0;
         i <= 100;
         i += 10) {

        bar(
            tft,
            100, 250,
            280, 8,
            i, accent
        );

        receiveTelemetry();

        delay(25);
    }

    drawPage();
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

    static uint32_t draw = 0;
    static uint32_t anim = 0;
    static uint32_t motionStart = 0;

    static bool motionTiming = false;

    receiveTelemetry();

    Status s = status();

    // Automatic full-screen controller

    if (s != RUN) {

        motionTiming = false;

        overrideFull = false;

        if (page == FULL)
            changePage(HOME);

    } else {

        if (!motionTiming) {

            motionTiming = true;

            motionStart = millis();
        }

        if (autoFull &&
            !overrideFull &&
            page == HOME &&
            millis() - motionStart >= 800) {

            changePage(FULL);
        }
    }

    handleTouch();

    // Refresh changed values only

    if (millis() - draw >= 100) {

        draw = millis();

        update();
    }

    // Running animation

    if (page == FULL &&
        animate &&
        millis() - anim >= 120) {

        anim = millis();

        fullAnim();
    }

    delay(5);
}
