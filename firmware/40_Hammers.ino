static constexpr uint32_t HAMMER_STRIKE_TIMEOUT_MS = 300;
static constexpr uint32_t HAMMER_RETURN_TIMEOUT_MS = 400;
static constexpr uint32_t HAMMER_BRAKE_MS = 25;
static constexpr uint32_t HAMMER_COOLDOWN_MS = 250;

static bool hammerMoving(const HammerController &h) {
    return
        h.phase == HAMMER_OUTBOUND ||
        h.phase == HAMMER_BRAKE_AT_STRIKE ||
        h.phase == HAMMER_RETURNING ||
        h.phase == HAMMER_BRAKE_AT_HOME;
}

static void decodeHammerSwitches(
    uint8_t portA,
    uint8_t portB,
    bool &lHome,
    bool &lStrike,
    bool &rHome,
    bool &rStrike
) {
    lHome = (portB & MCP_HAMMER_L_HOME) != 0;
    lStrike = (portB & MCP_HAMMER_L_STRIKE) != 0;

    rHome = (portA & MCP_HAMMER_R_HOME) != 0;
    rStrike = (portA & MCP_HAMMER_R_STRIKE) != 0;

    hammerSwitchL = (lHome ? 1 : 0) | (lStrike ? 2 : 0);
    hammerSwitchR = (rHome ? 1 : 0) | (rStrike ? 2 : 0);
    hammerSwitchValid = true;
}

static bool hammerCanStart(
    const HammerController &h,
    bool homeActive,
    bool strikeActive
) {
    return
        h.phase == HAMMER_IDLE &&
        homeActive &&
        !strikeActive;
}

static void hammerFault(
    bool left,
    const String &reason
) {
    setHammerBrake(left);

    HammerController &h = left ? hammerL : hammerR;

    h.phase = HAMMER_FAULT;
    h.phaseStartedMs = millis();

    sendEvent(
        String(left ? "HAMMER_L_FAULT_" : "HAMMER_R_FAULT_") +
        reason
    );
}

static bool startHammer(
    bool left,
    bool homeActive,
    bool strikeActive
) {
    HammerController &h = left ? hammerL : hammerR;

    if (!hammerCanStart(h, homeActive, strikeActive)) {
        return false;
    }

    h.phase = HAMMER_OUTBOUND;
    h.phaseStartedMs = millis();

    setHammerForward(left);

    return true;
}

static const char *hammerDenyReason(
    const HammerController &h,
    bool homeActive,
    bool strikeActive
) {
    if (h.phase == HAMMER_FAULT) return "FAULT_RETRACT_OR_REARM";
    if (h.phase != HAMMER_IDLE) return "BUSY";
    if (homeActive && strikeActive) return "SWITCH_FAULT_BOTH_ACTIVE";
    if (strikeActive) return "AT_STRIKE_OR_STRIKE_SWITCH_OPEN";
    if (!homeActive) return "NOT_HOME";
    return "UNKNOWN";
}

static void startFireCommand(
    char side,
    uint8_t portA,
    uint8_t portB
) {
    if (!systemArmed) {
        sendWsAll("FIRE_DENY,NOT_ARMED");
        return;
    }

    if (!hammerBatteryAllowed(millis())) {
        sendWsAll("FIRE_DENY,BATTERY_LOW_OR_UNAVAILABLE");
        return;
    }

    bool lHome, lStrike, rHome, rStrike;
    decodeHammerSwitches(portA, portB, lHome, lStrike, rHome, rStrike);

    if (side == 'B') {
        bool lOk = hammerCanStart(hammerL, lHome, lStrike);
        bool rOk = hammerCanStart(hammerR, rHome, rStrike);

        if (!lOk || !rOk) {
            String why = "FIRE_DENY,BOTH";
            if (!lOk) why += ",L_" + String(hammerDenyReason(hammerL, lHome, lStrike));
            if (!rOk) why += ",R_" + String(hammerDenyReason(hammerR, rHome, rStrike));
            sendWsAll(why);
            return;
        }

        startHammer(true, lHome, lStrike);
        startHammer(false, rHome, rStrike);
        lastDualSmashMs = millis();
        lastHammerCommandMs = lastDualSmashMs;
        lastHammerWasDual = true;

        sendWsAll("FIRE_ACK,B");

    } else if (side == 'L') {
        if (!startHammer(true, lHome, lStrike)) {
            sendWsAll("FIRE_DENY,L_" + String(hammerDenyReason(hammerL, lHome, lStrike)));
            return;
        }
        lastHammerCommandMs = millis();
        lastHammerWasDual = false;

        sendWsAll("FIRE_ACK,L");

    } else if (side == 'R') {
        if (!startHammer(false, rHome, rStrike)) {
            sendWsAll("FIRE_DENY,R_" + String(hammerDenyReason(hammerR, rHome, rStrike)));
            return;
        }
        lastHammerCommandMs = millis();
        lastHammerWasDual = false;

        sendWsAll("FIRE_ACK,R");

    } else {
        sendWsAll("FIRE_DENY,INVALID_SIDE");
    }
}

static void retractOneHammer(bool left, bool homeActive, bool strikeActive) {
    HammerController &h = left ? hammerL : hammerR;
    const char *name = left ? "L" : "R";

    if (h.phase != HAMMER_IDLE && h.phase != HAMMER_FAULT) return;

    if (homeActive && strikeActive) {
        sendWsAll(String("RETRACT_DENY,") + name + "_SWITCH_FAULT_BOTH_ACTIVE");
        return;
    }

    if (homeActive) {
        setHammerCoast(left);
        h.phase = HAMMER_IDLE;
        return;
    }

    h.phase = HAMMER_RETURNING;
    h.phaseStartedMs = millis();
    setHammerReverse(left);
    sendWsAll(String("RETRACT_ACK,") + name);
}

static void startRetractCommand(uint8_t portA, uint8_t portB) {
    if (!systemArmed) {
        sendWsAll("RETRACT_DENY,NOT_ARMED");
        return;
    }

    bool lHome, lStrike, rHome, rStrike;
    decodeHammerSwitches(portA, portB, lHome, lStrike, rHome, rStrike);

    retractOneHammer(true, lHome, lStrike);
    retractOneHammer(false, rHome, rStrike);
}

static void updateOneHammer(
    bool left,
    bool homeActive,
    bool strikeActive,
    uint32_t now
) {
    HammerController &h = left ? hammerL : hammerR;

    if (
        h.phase == HAMMER_IDLE ||
        h.phase == HAMMER_FAULT
    ) {
        return;
    }

    if (homeActive && strikeActive) {
        hammerFault(left, "BOTH_LIMITS_ACTIVE");
        return;
    }

    switch (h.phase) {
        case HAMMER_OUTBOUND:

            if (strikeActive) {
                setHammerBrake(left);

                h.phase = HAMMER_BRAKE_AT_STRIKE;
                h.phaseStartedMs = now;

            } else if (now - h.phaseStartedMs > HAMMER_STRIKE_TIMEOUT_MS) {
                hammerFault(left, "STRIKE_TIMEOUT");
            }

            break;

        case HAMMER_BRAKE_AT_STRIKE:

            if (now - h.phaseStartedMs >= HAMMER_BRAKE_MS) {
                setHammerReverse(left);

                h.phase = HAMMER_RETURNING;
                h.phaseStartedMs = now;
            }

            break;

        case HAMMER_RETURNING:

            if (homeActive) {
                setHammerBrake(left);

                h.phase = HAMMER_BRAKE_AT_HOME;
                h.phaseStartedMs = now;

            } else if (now - h.phaseStartedMs > HAMMER_RETURN_TIMEOUT_MS) {
                hammerFault(left, "HOME_TIMEOUT");
            }

            break;

        case HAMMER_BRAKE_AT_HOME:

            if (now - h.phaseStartedMs >= HAMMER_BRAKE_MS) {
                setHammerCoast(left);

                h.phase = HAMMER_COOLDOWN;
                h.cooldownUntilMs = now + HAMMER_COOLDOWN_MS;
            }

            break;

        case HAMMER_COOLDOWN:

            if ((int32_t)(now - h.cooldownUntilMs) >= 0) {
                h.phase = HAMMER_IDLE;
            }

            break;

        default:
            break;
    }
}

static void handleMcpReadFailure(uint32_t now) {
    (void)now;
    ++mcpIoFailures;
    ++mcpConsecutiveFailures;
    hammerSwitchValid = false;

    if (hammerMoving(hammerL)) hammerFault(true, "SWITCH_READ_FAILED");
    if (hammerMoving(hammerR)) hammerFault(false, "SWITCH_READ_FAILED");

    if (mcpConsecutiveFailures >= MCP_FAIL_DISARM_COUNT) {
        mcpConsecutiveFailures = 0;
        disarmSystem("MCP_READ_FAILURE");
    }
}

static void updateHammers(uint32_t now) {
    if (!mcpReady) return;

    bool moving = systemArmed && (hammerMoving(hammerL) || hammerMoving(hammerR));
    uint32_t interval = moving ? MCP_POLL_MOVING_MS : MCP_POLL_MS;

    if (now - lastMcpPollMs < interval) {
        return;
    }

    lastMcpPollMs = now;

    uint8_t portA = 0;
    uint8_t portB = 0;

    if (!readMcpInputs(portA, portB)) {
        if (systemArmed) {
            handleMcpReadFailure(now);
        } else {
            hammerSwitchValid = false;
        }
        return;
    }

    mcpConsecutiveFailures = 0;

    bool lHome, lStrike, rHome, rStrike;
    decodeHammerSwitches(portA, portB, lHome, lStrike, rHome, rStrike);

    if (!systemArmed) return;

    updateOneHammer(true, lHome, lStrike, now);
    updateOneHammer(false, rHome, rStrike, now);
}
