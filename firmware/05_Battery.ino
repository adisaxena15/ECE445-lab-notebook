static constexpr uint32_t BATTERY_SAMPLE_MS = 100;
static constexpr uint32_t RESTING_SAMPLE_MAX_AGE_MS = 30000;
static constexpr int BATTERY_ADC_SAMPLES = 8;

static void updateBattery(uint32_t now) {
    if (now - batterySampleMs < BATTERY_SAMPLE_MS) return;
    batterySampleMs = now;

    uint32_t sum = 0;
    for (int i = 0; i < BATTERY_ADC_SAMPLES; ++i) {
        sum += analogReadMilliVolts(PIN_VBAT_SENSE);
    }
    uint32_t adcMv = sum / BATTERY_ADC_SAMPLES;
    batteryPinMv = adcMv;

    uint32_t measuredMv = (adcMv * VBAT_DIVIDER_NUM + VBAT_DIVIDER_DEN / 2) / VBAT_DIVIDER_DEN;
    measuredMv = (measuredMv * VBAT_CAL_PERMILLE + 500) / 1000;
    batteryMv = (measuredMv >= 5000 && measuredMv <= 9000) ? measuredMv : 0;
    updateMotorDutyLimit();

    bool motorsIdle = driveLeftActual == 0 && driveRightActual == 0 &&
        hammerL.phase == HAMMER_IDLE && hammerR.phase == HAMMER_IDLE;
    if (motorsIdle && batteryMv != 0) {
        restingBatteryMv = batteryMv;
        lastRestingBatteryMs = now;
    }

    if (!systemArmed) {
        lowBatterySinceMs = 0;
        return;
    }

    if (batteryMv == 0 || batteryMv < MOTOR_CUTOFF_MV) {
        if (lowBatterySinceMs == 0) lowBatterySinceMs = now;
        if (now - lowBatterySinceMs >= 200) {
            lowBatterySinceMs = 0;
            disarmSystem("LOW_BATTERY");
            return;
        }
    } else {
        lowBatterySinceMs = 0;
    }

    if (restingBatteryMv != 0 && restingBatteryMv < BATTERY_WARN_MV &&
        (!batteryWarningSent || now - batteryWarningMs >= 30000)) {
        batteryWarningSent = true;
        batteryWarningMs = now;
        sendEvent("BATTERY_LOW");
        playStatusTone(800, 250);
    }
}

static bool hammerBatteryAllowed(uint32_t now) {
    bool restingOk = restingBatteryMv >= HAMMER_CUTOFF_MV &&
        now - lastRestingBatteryMs <= RESTING_SAMPLE_MAX_AGE_MS;
    bool liveOk = batteryMv >= HAMMER_CUTOFF_MV;
    return restingOk || liveOk;
}

static void updateMotorDutyLimit() {
    uint32_t sourceMv = batteryMv ? batteryMv : 8400;
    motorDutyLimitPercent = constrain((int)(600000u / sourceMv), 1, 100);
}
