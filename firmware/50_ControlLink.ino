static bool parseDriveCommand(
    const String &command,
    uint16_t &sequence,
    int &left,
    int &right
) {
    if (!command.startsWith("DRIVE,")) {
        return false;
    }

    int first = command.indexOf(',', 6);

    if (first < 0) return false;

    int second = command.indexOf(',', first + 1);

    if (second < 0) return false;

    String seqText = command.substring(6, first);
    String leftText = command.substring(first + 1, second);
    String rightText = command.substring(second + 1);

    long seqValue = 0;
    long leftValue = 0;
    long rightValue = 0;

    if (
        !parseLongStrict(seqText, seqValue) ||
        !parseLongStrict(leftText, leftValue) ||
        !parseLongStrict(rightText, rightValue)
    ) {
        return false;
    }

    if (seqValue < 0 || seqValue > 65535) {
        return false;
    }

    if (
        leftValue < -100 || leftValue > 100 ||
        rightValue < -100 || rightValue > 100
    ) {
        return false;
    }

    sequence = (uint16_t)seqValue;

    left = (int)leftValue;
    right = (int)rightValue;

    return true;
}

static void handleCommand(
    uint8_t client,
    const String &command
) {
    if (client != controllerClient) {
        sendWsTo(client, "EVENT,NOT_CONTROLLER");
        return;
    }

    if (command == "ARM") {
        if (batteryMv == 0 || batteryMv < MOTOR_CUTOFF_MV) {
            sendWsTo(client, "EVENT,ARM_DENIED_BATTERY_LOW_OR_UNAVAILABLE");
            return;
        }
        if (!mcpReady) {
            sendWsTo(client, "EVENT,ARM_DENIED_MCP_OFFLINE");
            return;
        }

        if (!pwmReady) {
            sendWsTo(client, "EVENT,ARM_DENIED_PWM_OFFLINE");
            return;
        }

        if (systemArmed) return;

        setPwmPin(PIN_DRIVE_L_PWM, 0);
        setPwmPin(PIN_DRIVE_R_PWM, 0);

        stopAllHammerOutputs();

        mcpOutA &= ~(
            MCP_DRIVE_STBY |
            MCP_DRIVE_L_IN1 |
            MCP_DRIVE_L_IN2 |
            MCP_DRIVE_R_IN1 |
            MCP_DRIVE_R_IN2
        );

        if (!mcpWritePortA()) {
            sendWsTo(client, "EVENT,ARM_DENIED_MCP_WRITE");
            return;
        }

        lastValidControlMs = millis();

        systemArmed = true;

        digitalWrite(PIN_MOTOR_CUTOFF_EN, HIGH);

        sendEvent("ARMED");
        playStatusTone(1400, 120);

        sendState();

        return;
    }

    if (command == "STOP") {
        disarmSystem("STOP_COMMAND");

        sendState();

        return;
    }

    uint16_t seq = 0;

    int left = 0;
    int right = 0;

    if (parseDriveCommand(command, seq, left, right)) {
        bool isNew =
            !haveDriveSequence ||
            (int16_t)(seq - lastDriveSequence) > 0;

        if (!isNew) return;

        haveDriveSequence = true;

        lastDriveSequence = seq;

        lastValidControlMs = millis();

        if (systemArmed) {
            setDriveOutputs(left, right);
        } else {
            setDriveOutputs(0, 0);
        }

        return;
    }

    if (command.startsWith("FIRE,")) {
        if (!mcpReady) {
            sendWsTo(client, "FIRE_DENY,MCP_OFFLINE");
            return;
        }

        uint8_t portA = 0;
        uint8_t portB = 0;

        if (!readMcpInputs(portA, portB)) {
            ++mcpIoFailures;
            sendWsTo(client, "FIRE_DENY,MCP_READ_FAILURE");
            return;
        }

        String side = command.substring(5);
        side.trim();

        if (side.length() == 1) {
            startFireCommand(
                side.charAt(0),
                portA,
                portB
            );
        }

        return;
    }

    if (command == "RETRACT") {
        uint8_t portA = 0;
        uint8_t portB = 0;

        if (!mcpReady || !readMcpInputs(portA, portB)) {
            sendWsTo(client, "RETRACT_DENY,MCP_READ_FAILURE");
            return;
        }

        startRetractCommand(portA, portB);
        return;
    }

    if (command == "PING") {
        sendWsTo(client, "PONG");
        return;
    }

    if (command == "DEBUG_HANG") {
        debugHang("websocket");
    }
}

static uint16_t controlCrc16(const uint8_t *data, size_t length) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < length; ++i) {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021)
                                 : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

static void handleBinaryControl(uint8_t client, const uint8_t *packet, size_t length) {
    if (client != controllerClient || length != 8) return;
    uint16_t expected = (uint16_t)packet[6] | ((uint16_t)packet[7] << 8);
    if (controlCrc16(packet, 6) != expected) return;
    uint16_t sequence = (uint16_t)packet[0] | ((uint16_t)packet[1] << 8);
    if (haveDriveSequence && (int16_t)(sequence - lastDriveSequence) <= 0) return;
    int left = (int8_t)packet[2], right = (int8_t)packet[3];
    uint8_t hammerBits = packet[4], flags = packet[5];
    if (left < -100 || left > 100 || right < -100 || right > 100 ||
        (hammerBits & ~0x07) || (flags & ~0x03)) return;
    if ((hammerBits & 0x04) && (hammerBits & 0x03)) return;

    haveDriveSequence = true;
    lastDriveSequence = sequence;
    lastValidControlMs = millis();
    lastControllerMsgMs = lastValidControlMs;
    if (flags & 0x02) {
        handleCommand(client, "STOP");
        sendWsTo(client, "ACK," + String(sequence));
        return;
    }
    if (flags & 0x01) handleCommand(client, "ARM");
    setDriveOutputs(left, right);
    if (hammerBits && !systemArmed) {
        sendWsTo(client, (hammerBits & 0x04) ? "RETRACT_DENY,NOT_ARMED" : "FIRE_DENY,NOT_ARMED");
    } else if (hammerBits && mcpReady) {
        uint8_t portA = 0, portB = 0;
        if (!readMcpInputs(portA, portB)) {
            ++mcpIoFailures;
            sendWsTo(client, "FIRE_DENY,MCP_READ_FAILURE");
        } else if (hammerBits & 0x04) {
            startRetractCommand(portA, portB);
        } else {
            startFireCommand(hammerBits == 3 ? 'B' :
                hammerBits == 1 ? 'L' : 'R', portA, portB);
        }
    }
    sendWsTo(client, "ACK," + String(sequence));
}

static void webSocketEvent(
    uint8_t client,
    WStype_t type,
    uint8_t *payload,
    size_t length
) {
    switch (type) {

        case WStype_CONNECTED: {

            serialLine(
                "WebSocket client connected: " +
                String(client)
            );

            if (controllerClient != NO_WS_CLIENT &&
                controllerClient != client &&
                millis() - lastControllerMsgMs > CONTROLLER_FRESH_MS) {
                serialLine(
                    "Controller " + String(controllerClient) +
                    " is silent; handing control to " + String(client)
                );
                pendingKickClient = controllerClient;
                controllerClient = NO_WS_CLIENT;
            }

            if (controllerClient == NO_WS_CLIENT) {
                controllerClient = client;
                lastControllerMsgMs = millis();

                haveDriveSequence = false;
                lastDriveSequence = 0;

                disarmSystem("NEW_CONTROL_SESSION", false);

                sendWsTo(client, "EVENT,CONNECTED");

                sendWsTo(client, makeStateMessage());

            } else {
                sendWsTo(client, "EVENT,CONTROLLER_BUSY");
            }

            break;
        }

        case WStype_DISCONNECTED: {

            serialLine(
                "WebSocket client disconnected: " +
                String(client)
            );

            if (client == pendingKickClient) {
                pendingKickClient = NO_WS_CLIENT;
            }

            if (client == controllerClient) {
                controllerClient = NO_WS_CLIENT;

                disarmSystem("WEBSOCKET_DISCONNECTED");
            }

            break;
        }

        case WStype_TEXT: {

            if (client != controllerClient) {
                sendWsTo(client, "EVENT,NOT_CONTROLLER");
                break;
            }

            String command;

            command.reserve(length + 1);

            for (size_t i = 0; i < length; ++i) {
                command += (char)payload[i];
            }

            lastControllerMsgMs = millis();

            handleCommand(client, command);

            break;
        }

        case WStype_BIN:
            handleBinaryControl(client, payload, length);
            break;

        default:
            break;
    }
}
