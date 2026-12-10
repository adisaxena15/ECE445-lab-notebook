static void printI2cScan() {
    serialLine("I2C scan:");

    for (uint8_t address = 1; address < 127; ++address) {
        Wire.beginTransmission(address);

        if (Wire.endTransmission() == 0) {
            serialLine(
                "  found 0x" +
                String(address, HEX)
            );
        }
    }
}
