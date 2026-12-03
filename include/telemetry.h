#pragma once

#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// =========================================
// TIV AMR TELEMETRY PROTOCOL V3.0
// =========================================

struct Telemetry {

    int battery = -1;

    int rpm[4] = {
        32767, 32767, 32767, 32767
    };

    int mode = -1;
    int fault = -1;

    float speed = -1;
    float omega = 0;

    bool angularKnown = false;
    bool live = false;
    bool received = false;

    uint32_t stamp = 0;

    bool connected() const {

        return received &&
               uint32_t(millis() - stamp) < 1500;
    }

    bool motionKnown() const {

        if (speed >= 0 && angularKnown)
            return true;

        bool all = true;

        for (int r : rpm) {

            if (r == 32767)
                all = false;
        }

        return all || (!live && speed >= 0);
    }

    bool moving() const {

        if (speed > 0.02f ||
            (angularKnown && fabsf(omega) > 0.05f))
            return true;

        if (live && speed >= 0 && angularKnown)
            return false;

        for (int r : rpm) {

            if (r != 32767 && abs(r) > 3)
                return true;
        }

        return false;
    }
};

static Telemetry telemetry;

// =========================================
// PACKET VALIDATION
// =========================================

static bool parsePacket(const char* line) {

    Telemetry next;

    char tag[12] = {};
    int end = 0;

    int count = sscanf(
        line,
        "%11[^,],%d,%f,%d,%d,%d,%d,%d,%d%n",
        tag,
        &next.battery,
        &next.speed,
        &next.rpm[0],
        &next.rpm[1],
        &next.rpm[2],
        &next.rpm[3],
        &next.mode,
        &next.fault,
        &end
    );

    if (count != 9 || !end)
        return false;

    if (strcmp(tag, "AMR") &&
        strcmp(tag, "AMR_LIVE"))
        return false;

    next.live = !strcmp(tag, "AMR_LIVE");

    if (line[end]) {

        int used = 0;

        if (sscanf(
                line + end,
                ",%f%n",
                &next.omega,
                &used
            ) != 1 ||
            !used ||
            line[end + used] ||
            !isfinite(next.omega) ||
            fabsf(next.omega) > 100)
            return false;

        next.angularKnown = true;
    }

    if (next.battery < -1 ||
        next.battery > 100 ||
        !isfinite(next.speed) ||
        (next.speed < 0 && next.speed != -1) ||
        next.speed > 100 ||
        next.mode < -1 ||
        next.mode > 1 ||
        next.fault < -1 ||
        next.fault > 1)
        return false;

    for (int r : next.rpm) {

        if (r != 32767 &&
            (r < -30000 || r > 30000))
            return false;
    }

    next.received = true;
    next.stamp = millis();

    telemetry = next;

    return true;
}

// =========================================
// NON-BLOCKING SERIAL RECEIVER
// =========================================

static void receiveTelemetry() {

    static char buf[128];
    static size_t pos = 0;
    static bool bad = false;

    while (Serial.available()) {

        int c = Serial.read();

        if (c == '\r')
            continue;

        if (c == '\n') {

            if (!bad) {

                buf[pos] = 0;
                parsePacket(buf);
            }

            pos = 0;
            bad = false;
        }

        else if (!bad) {

            if (c < 32 ||
                c > 126 ||
                pos >= sizeof(buf) - 1) {

                bad = true;

            } else {

                buf[pos++] = char(c);
            }
        }
    }
}
