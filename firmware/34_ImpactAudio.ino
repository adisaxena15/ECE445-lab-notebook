static constexpr int IMPACT_THRESHOLD_ADC = 500;
static constexpr int IMPACT_RESET_ADC = 450;
static constexpr uint32_t IMPACT_SAMPLE_MS = 1;
static constexpr uint32_t IMPACT_DEBOUNCE_MS = 500;
static constexpr uint32_t HIT_TONE_HZ = 1800;
static constexpr uint8_t PWM_CH_AUDIO = 1;
static constexpr uint32_t TONE_DUTY = 128;

struct Note
{
    uint16_t hz;
    uint16_t ms;
};

static const Note HIT_TUNE[] = {
    {2093, 90},
    {0, 40},
    {2637, 120}
};
static constexpr int8_t HIT_TUNE_LEN = sizeof(HIT_TUNE) / sizeof(HIT_TUNE[0]);

static int8_t tuneStep = -1;
static uint32_t tuneStepEnd = 0;

static bool audioReady = false;
static bool hitToneActive = false;
static bool impactAboveThreshold = false;
static uint32_t hitToneStopMs = 0;
static uint32_t lastImpactSampleMs = 0;
static uint32_t lastImpactMs = 0;
static uint32_t hitCount = 0;
static uint32_t dualHitCount = 0;
static uint32_t lastHammerCommandMs = 0;
static uint32_t lastDualSmashMs = 0;
static bool lastHammerWasDual = false;
static int lastImpactAdc = 0;
static int impactPeakAdc = 0;
static int impactBaselineAdc = 2048;
static int impactPeakExcursion = 0;
static int impactWindowExcursion = 0;
static int impactPrevWindowExcursion = 0;
static uint32_t impactWindowStartMs = 0;

static int impactRecentExcursion() {
    return max(impactWindowExcursion, impactPrevWindowExcursion);
}

static bool initImpactAudio() {
    analogReadResolution(12);
    impactBaselineAdc = analogRead(PIN_IMPACT_SENSE);
    audioReady = ledcAttachChannel(PIN_AUDIO_PWM, HIT_TONE_HZ, 10, PWM_CH_AUDIO);
    if (audioReady) {
        ledcWrite(PIN_AUDIO_PWM, 0);
        serialLine("Impact speaker PWM ready on GPIO42 / LEDC channel 1");
    } else {
        digitalWrite(PIN_AUDIO_PWM, LOW);
        serialLine("WARNING: impact speaker PWM unavailable");
    }
    return audioReady;
}

static void stopHitTone() {
    if (audioReady) ledcWrite(PIN_AUDIO_PWM, 0);
    mcpOutA &= ~MCP_AUDIO_EN;
    if (mcpReady) mcpWritePortA();
    hitToneActive = false;
    tuneStep = -1;
}

static void playStatusTone(uint32_t frequencyHz, uint32_t durationMs) {
    if (!audioReady || !mcpReady) return;
    tuneStep = -1;
    mcpOutA |= MCP_AUDIO_EN;
    if (!mcpWritePortA() || ledcWriteTone(PIN_AUDIO_PWM, frequencyHz) == 0) {
        stopHitTone();
        serialLine("WARNING: speaker could not start");
        return;
    }
    ledcWrite(PIN_AUDIO_PWM, TONE_DUTY);
    hitToneActive = true;
    hitToneStopMs = millis() + durationMs;
}

static void playTuneStep(uint32_t now)
{
    const Note &n = HIT_TUNE[tuneStep];
    if (n.hz == 0)
    {
        ledcWrite(PIN_AUDIO_PWM, 0);
    }
    else
    {
        ledcWriteTone(PIN_AUDIO_PWM, n.hz);
        ledcWrite(PIN_AUDIO_PWM, TONE_DUTY);
    }
    tuneStepEnd = now + n.ms;
}

static void startHitTone(uint32_t now)
{
    playStatusTone(HIT_TUNE[0].hz, HIT_TUNE[0].ms);
    if (!hitToneActive) return;
    tuneStep = 0;
    tuneStepEnd = now + HIT_TUNE[0].ms;
}

static void updateImpactAudio(uint32_t now) {
    if (tuneStep >= 0)
    {
        if ((int32_t)(now - tuneStepEnd) >= 0)
        {
            tuneStep = tuneStep + 1;
            if (tuneStep >= HIT_TUNE_LEN)
            {
                stopHitTone();
            }
            else
            {
                playTuneStep(now);
            }
        }
    }
    else if (hitToneActive && (int32_t)(now - hitToneStopMs) >= 0) {
        stopHitTone();
    }
    if (now - lastImpactSampleMs < IMPACT_SAMPLE_MS) return;
    lastImpactSampleMs = now;
    lastImpactAdc = analogRead(PIN_IMPACT_SENSE);
    if (lastImpactAdc > impactPeakAdc) impactPeakAdc = lastImpactAdc;

    int excursion = abs(lastImpactAdc - impactBaselineAdc);
    if (excursion > impactPeakExcursion) impactPeakExcursion = excursion;
    if (now - impactWindowStartMs >= 2000) {
        impactWindowStartMs = now;
        impactPrevWindowExcursion = impactWindowExcursion;
        impactWindowExcursion = 0;
    }
    if (excursion > impactWindowExcursion) impactWindowExcursion = excursion;
    if (excursion < IMPACT_RESET_ADC) {
        impactBaselineAdc = (impactBaselineAdc * 31 + lastImpactAdc) / 32;
        impactAboveThreshold = false;
    }

    if (excursion >= IMPACT_THRESHOLD_ADC && !impactAboveThreshold) {
        impactAboveThreshold = true;
        bool recentHammer = lastHammerCommandMs != 0 &&
            now - lastHammerCommandMs <= 1000;
        if (systemArmed && recentHammer &&
            (lastImpactMs == 0 || now - lastImpactMs >= IMPACT_DEBOUNCE_MS)) {
            lastImpactMs = now;
            ++hitCount;
            Serial.printf("[IMPACT] hit %lu, ADC=%d\n",
                          (unsigned long)hitCount, lastImpactAdc);
            sendEvent("HIT_DETECTED");
            if (lastHammerWasDual) {
                ++dualHitCount;
                sendEvent("DUAL_SMASH_HIT");
            }
            startHitTone(now);
        }
    }
}
