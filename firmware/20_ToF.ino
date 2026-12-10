static void releaseTofXshut(uint8_t index) {
    mcpDirB |= tofXshutBits[index];

    mcpWriteReg(MCP_IODIRB, mcpDirB);

    delay(10);
}

static void holdTofXshut(uint8_t index) {
    mcpDirB &= ~tofXshutBits[index];

    mcpWriteReg(MCP_IODIRB, mcpDirB);

    delay(2);
}

static void initTofSensors() {
    if (!mcpReady) {
        serialLine("ToF initialization skipped: MCP unavailable");
        return;
    }

    serialLine("Initializing four VL53L1X sensors...");

    for (uint8_t i = 0; i < 4; ++i) {
        releaseTofXshut(i);

        tof[i].setTimeout(100);

        if (!tof[i].init()) {
            serialLine(
                "ToF " + String(i) +
                " failed at address 0x29"
            );

            holdTofXshut(i);

            tofReady[i] = false;

            continue;
        }

        tof[i].setAddress(tofAddresses[i]);

        tof[i].setDistanceMode(VL53L1X::Short);

        tof[i].setMeasurementTimingBudget(33000);

        tof[i].startContinuous(33);

        tofReady[i] = true;
        tofLastUpdateMs[i] = millis();

        serialLine(
            "ToF " + String(i) +
            " initialized at 0x" +
            String(tofAddresses[i], HEX)
        );
    }
}

static bool tofStatusUsable(uint8_t status) {
    return status == VL53L1X::RangeValid ||
        status == VL53L1X::RangeValidMinRangeClipped ||
        status == VL53L1X::RangeValidNoWrapCheckFail;
}

static void pollTofSensors(uint32_t now) {
    if (now - lastTofPollMs < TOF_POLL_MS) return;
    lastTofPollMs = now;

    for (uint8_t i = 0; i < 4; ++i) {
        if (!tofReady[i]) continue;

        if (tof[i].dataReady()) {
            uint16_t mm = tof[i].read(false);

            if (tof[i].timeoutOccurred() ||
                !tofStatusUsable(tof[i].ranging_data.range_status)) {
                tofMm[i] = -1;
            } else {
                tofMm[i] = (int)mm;
            }

            tofLastUpdateMs[i] = now;
            ++tofUpdateCount[i];
        } else if (now - tofLastUpdateMs[i] > TOF_STALE_MS) {
            tofMm[i] = -1;
        }
    }
}
