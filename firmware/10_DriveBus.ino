static bool controllerFresh() {
    return controllerClient != NO_WS_CLIENT &&
        millis() - lastControllerMsgMs <= CONTROLLER_FRESH_MS;
}

static void sendWsAll(const String &message) {
    if (webSocketStarted && controllerFresh() &&
        webSocket.canSend(controllerClient)) {
        webSocket.sendTXT(
            controllerClient,
            message.c_str(),
            message.length()
        );
    }
}

static void sendWsTo(uint8_t client, const String &message) {
    if (!webSocketStarted) return;
    if (client == controllerClient && !controllerFresh()) return;
    if (!webSocket.canSend(client)) return;
    webSocket.sendTXT(
        client,
        message.c_str(),
        message.length()
    );
}

static void sendEvent(const String &eventName) {
    sendWsAll("EVENT," + eventName);

    serialLine("EVENT: " + eventName);
}

static String makeStateMessage() {
    String msg = "STATE,";

    msg += systemArmed ? "1," : "0,";

    msg += String(driveLeftActual) + ",";
    msg += String(driveRightActual) + ",";

    msg += String(hammerUiState(hammerL)) + ",";
    msg += String(hammerUiState(hammerR));

    return msg;
}

static void sendState() {
    sendWsAll(makeStateMessage());
}

static void setHammerCoast(bool left) {
    if (left) {
        setPwmPin(PIN_HAMMER_L_IN1, 0);
        setPwmPin(PIN_HAMMER_L_IN2, 0);
    } else {
        setPwmPin(PIN_HAMMER_R_IN1, 0);
        setPwmPin(PIN_HAMMER_R_IN2, 0);
    }
}

static void setHammerBrake(bool left) {
    setPwmPin(
        left ? PIN_HAMMER_L_IN1 : PIN_HAMMER_R_IN1,
        PWM_MAX
    );

    setPwmPin(
        left ? PIN_HAMMER_L_IN2 : PIN_HAMMER_R_IN2,
        PWM_MAX
    );
}

static void setHammerDirection(bool left, bool strike) {
    bool invert = left ? INVERT_HAMMER_L : INVERT_HAMMER_R;
    bool in1Drives = strike != invert;

    int in1 = left ? PIN_HAMMER_L_IN1 : PIN_HAMMER_R_IN1;
    int in2 = left ? PIN_HAMMER_L_IN2 : PIN_HAMMER_R_IN2;
    uint16_t duty = percentToDuty(motorDutyLimitPercent);

    setPwmPin(in1Drives ? in2 : in1, 0);
    setPwmPin(in1Drives ? in1 : in2, duty);
}

static void setHammerForward(bool left) {
    setHammerDirection(left, true);
}

static void setHammerReverse(bool left) {
    setHammerDirection(left, false);
}

static uint8_t driveDirBits(int command, bool leftWheel) {
    bool invert = leftWheel ? INVERT_LEFT_DRIVE : INVERT_RIGHT_DRIVE;
    if (invert) command = -command;

    uint8_t in1 = leftWheel ? MCP_DRIVE_L_IN1 : MCP_DRIVE_R_IN1;
    uint8_t in2 = leftWheel ? MCP_DRIVE_L_IN2 : MCP_DRIVE_R_IN2;

    if (command > 0) return in1;
    if (command < 0) return in2;
    return 0;
}

static constexpr uint8_t MCP_DRIVE_MASK =
    MCP_DRIVE_STBY |
    MCP_DRIVE_L_IN1 | MCP_DRIVE_L_IN2 |
    MCP_DRIVE_R_IN1 | MCP_DRIVE_R_IN2;

static void setDriveOutputs(int leftCommand, int rightCommand) {
    if (!systemArmed || !mcpReady || !pwmReady) {
        driveLeftActual = 0;
        driveRightActual = 0;

        setPwmPin(PIN_DRIVE_L_PWM, 0);
        setPwmPin(PIN_DRIVE_R_PWM, 0);

        if (mcpReady && (mcpOutA & MCP_DRIVE_MASK)) {
            mcpOutA &= ~MCP_DRIVE_MASK;
            mcpWritePortA();
        }

        return;
    }

    int left = applyMotorLimit(leftCommand);
    int right = applyMotorLimit(rightCommand);

    uint8_t wanted = (mcpOutA & ~MCP_DRIVE_MASK) | MCP_DRIVE_STBY |
        driveDirBits(left, true) | driveDirBits(right, false);

    if (wanted != mcpOutA) {
        uint8_t oldA = mcpOutA;
        if ((oldA ^ wanted) & (MCP_DRIVE_L_IN1 | MCP_DRIVE_L_IN2)) {
            setPwmPin(PIN_DRIVE_L_PWM, 0);
        }
        if ((oldA ^ wanted) & (MCP_DRIVE_R_IN1 | MCP_DRIVE_R_IN2)) {
            setPwmPin(PIN_DRIVE_R_PWM, 0);
        }

        mcpOutA = wanted;
        if (!mcpWritePortA()) {
            mcpOutA = oldA;
            ++mcpIoFailures;
            setPwmPin(PIN_DRIVE_L_PWM, 0);
            setPwmPin(PIN_DRIVE_R_PWM, 0);
            driveLeftActual = 0;
            driveRightActual = 0;
            return;
        }
    }

    driveLeftActual = left;
    driveRightActual = right;

    setPwmPin(PIN_DRIVE_L_PWM, percentToDuty(abs(left)));
    setPwmPin(PIN_DRIVE_R_PWM, percentToDuty(abs(right)));
}

static void stopAllHammerOutputs() {
    setHammerCoast(true);
    setHammerCoast(false);
}

static void disarmSystem(
    const String &reason,
    bool broadcastEvent
) {
    bool wasArmed = systemArmed;

    systemArmed = false;

    driveLeftActual = 0;
    driveRightActual = 0;

    digitalWrite(PIN_MOTOR_CUTOFF_EN, LOW);

    setPwmPin(PIN_DRIVE_L_PWM, 0);
    setPwmPin(PIN_DRIVE_R_PWM, 0);

    stopAllHammerOutputs();

    if (mcpReady) {
        mcpOutA &= ~(
            MCP_DRIVE_STBY |
            MCP_DRIVE_L_IN1 |
            MCP_DRIVE_L_IN2 |
            MCP_DRIVE_R_IN1 |
            MCP_DRIVE_R_IN2
        );

        mcpWritePortA();
    }

    hammerL.phase = HAMMER_IDLE;
    hammerR.phase = HAMMER_IDLE;

    if (broadcastEvent && reason.length()) {
        sendEvent(reason);
    }

    if (wasArmed) {
        playStatusTone(reason == "LOW_BATTERY" ? 600 : 950, 180);
    }

    serialLine("DISARMED: " + reason);
}

static bool initMcp23017() {
    uint8_t ignored = 0;

    if (!mcpReadReg(MCP_IOCON, ignored)) {
        serialLine("ERROR: MCP23017 not detected at 0x20");
        return false;
    }

    mcpWriteReg(0x05, 0x00);

    if (!mcpWriteReg(MCP_IOCON, 0x00)) {
        return false;
    }

    mcpOutA = 0x00;
    mcpOutB = MCP_CAM_RESET_N;

    if (!mcpWritePortA() || !mcpWritePortB()) {
        return false;
    }

    if (!mcpWriteReg(MCP_GPPUA, MCP_A_INPUT_MASK)) {
        return false;
    }

    if (!mcpWriteReg(MCP_GPPUB, MCP_B_INPUT_MASK | MCP_TOF_MASK)) {
        return false;
    }

    mcpDirA = 0x60;
    mcpDirB = 0x50;

    if (!mcpWriteReg(MCP_IODIRA, mcpDirA)) {
        return false;
    }

    if (!mcpWriteReg(MCP_IODIRB, mcpDirB)) {
        return false;
    }

    mcpReady = true;

    serialLine("MCP23017 detected at 0x20");

    delay(10);

    mcpOutB &= ~MCP_CAM_PWDN;
    mcpOutB &= ~MCP_CAM_RESET_N;

    mcpWritePortB();

    delay(10);

    mcpOutB |= MCP_CAM_RESET_N;

    mcpWritePortB();

    delay(100);

    serialLine("OV7670 hardware reset completed");

    return true;
}

static bool readMcpInputs(uint8_t &portA, uint8_t &portB) {
    if (!mcpReady) return false;

    Wire.beginTransmission(MCP_ADDR);
    Wire.write(MCP_GPIOA);

    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    if (Wire.requestFrom((int)MCP_ADDR, 2) != 2) {
        return false;
    }

    portA = Wire.read();
    portB = Wire.read();

    return true;
}
