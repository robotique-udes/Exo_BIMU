#include <Arduino.h>
#include <SPI.h>
#include "driver/twai.h" // Driver CAN (TWAI) natif ESP32

// ==========================================
// CONFIGURATION MATÉRIELLE & BROCHES
// ==========================================
constexpr uint8_t PIN_SPI_CS   = 10;
constexpr uint8_t PIN_SPI_SCK  = 6;
constexpr uint8_t PIN_SPI_MISO = 2;  
constexpr uint8_t PIN_SPI_MOSI = 7;
constexpr uint8_t PIN_IMU_INT1 = 4;  // Interruption FIFO Watermark

// Configuration inversée dans le code pour correspondre à votre câblage physique
constexpr uint8_t PIN_CAN_TX = 1; // Rejoint le Tx/D de la puce
constexpr uint8_t PIN_CAN_RX = 0; // Rejoint le Rx/R de la puce

constexpr uint8_t PIN_LED_ERROR     = 5;
constexpr uint8_t PIN_LED_CONNECTED = 8;

// ==========================================
// REGISTRES LSM6DSV16BX
// ==========================================
constexpr uint8_t REG_FUNC_CFG_ACCESS = 0x01;
constexpr uint8_t REG_FIFO_CTRL1      = 0x07;
constexpr uint8_t REG_FIFO_CTRL2      = 0x08;
constexpr uint8_t REG_FIFO_CTRL3      = 0x09;
constexpr uint8_t REG_FIFO_CTRL4      = 0x0A;
constexpr uint8_t REG_INT1_CTRL       = 0x0D;
constexpr uint8_t REG_WHO_AM_I        = 0x0F;
constexpr uint8_t REG_CTRL1           = 0x10; // Accel ODR & Scale
constexpr uint8_t REG_CTRL2           = 0x11; // Gyro ODR & Scale
constexpr uint8_t REG_FIFO_STATUS1    = 0x1B;
constexpr uint8_t REG_FIFO_STATUS2    = 0x1C;
constexpr uint8_t REG_FIFO_DATA_OUT_TAG = 0x78;

// Embedded Functions Registers (SFLP)
constexpr uint8_t REG_EMB_FUNC_EN_A       = 0x04;
constexpr uint8_t REG_EMB_FUNC_FIFO_EN_A  = 0x44;
constexpr uint8_t REG_SFLP_ODR            = 0x5E;

constexpr uint8_t WHO_AM_I_LSM6DSV16BX = 0x71;

// ==========================================
// STRUCTURES DE DONNÉES
// ==========================================
struct AccelData { float x, y, z; };
struct GyroData  { float x, y, z; };
struct QuatData  { float w, x, y, z; };

volatile bool fifoWatermarkFlag = false;

void IRAM_ATTR imuIsr() {
    fifoWatermarkFlag = true;
}

// ==========================================
// ACCÈS SPI
// ==========================================
uint8_t readRegister(uint8_t reg) {
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    digitalWrite(PIN_SPI_CS, LOW);
    SPI.transfer(reg | 0x80);
    uint8_t val = SPI.transfer(0x00);
    digitalWrite(PIN_SPI_CS, HIGH);
    SPI.endTransaction();
    return val;
}

void writeRegister(uint8_t reg, uint8_t val) {
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    digitalWrite(PIN_SPI_CS, LOW);
    SPI.transfer(reg & 0x7F);
    SPI.transfer(val);
    digitalWrite(PIN_SPI_CS, HIGH);
    SPI.endTransaction();
}

void writeEmbeddedRegister(uint8_t reg, uint8_t val) {
    writeRegister(REG_FUNC_CFG_ACCESS, 0x80);
    delayMicroseconds(10);
    writeRegister(reg, val);
    writeRegister(REG_FUNC_CFG_ACCESS, 0x00);
    delayMicroseconds(10);
}

// ==========================================
// DRIVER CAN (TWAI) AVEC SN65HVD232DR
// ==========================================
bool initCAN() {
    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)PIN_CAN_TX, (gpio_num_t)PIN_CAN_RX, TWAI_MODE_NORMAL);
    twai_timing_config_t t_config  = TWAI_TIMING_CONFIG_500KBITS(); // Vitesse CAN : 500 kbps
    twai_filter_config_t f_config  = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) {
        Serial.println("Erreur: Driver CAN (TWAI) non installe");
        return false;
    }
    if (twai_start() != ESP_OK) {
        Serial.println("Erreur: Bus CAN impossible a demarrer");
        return false;
    }
    Serial.println("Bus CAN démarré via SN65HVD232DR à 500 kbps !");
    return true;
}

void sendCanFrame(uint32_t id, int16_t v1, int16_t v2, int16_t v3) {
    twai_message_t msg;
    msg.identifier = id;
    msg.extd = 0; // Identifiant Standard (11 bits)
    msg.data_length_code = 6;
    
    msg.data[0] = v1 & 0xFF;
    msg.data[1] = (v1 >> 8) & 0xFF;
    msg.data[2] = v2 & 0xFF;
    msg.data[3] = (v2 >> 8) & 0xFF;
    msg.data[4] = v3 & 0xFF;
    msg.data[5] = (v3 >> 8) & 0xFF;

    twai_transmit(&msg, pdMS_TO_TICKS(10));
}

// ==========================================
// INITIALISATION DE L'IMU (ACCEL + GYRO + SFLP)
// ==========================================
bool initLSM6DSV16BX() {
    uint8_t whoAmI = readRegister(REG_WHO_AM_I);
    Serial.printf("LSM6DSV16BX WHO_AM_I : 0x%02X\n", whoAmI);

    if (whoAmI != WHO_AM_I_LSM6DSV16BX && whoAmI != 0x70) {
        return false;
    }

    // 1. Bypass FIFO pendant la configuration
    writeRegister(REG_FIFO_CTRL4, 0x00);

    // 2. Config Accéléromètre : 120 Hz, +/- 4g (0x05)
    writeRegister(REG_CTRL1, 0x05); 

    // 3. Config Gyroscope : 120 Hz, +/- 2000 dps (0x05)
    writeRegister(REG_CTRL2, 0x05); 

    // 4. Configuration du moteur SFLP (Fusion de capteurs)
    writeEmbeddedRegister(REG_SFLP_ODR, 0x03);           // 120 Hz ODR
    writeEmbeddedRegister(REG_EMB_FUNC_EN_A, 0x02);      // Game Rotation Vector
    writeEmbeddedRegister(REG_EMB_FUNC_FIFO_EN_A, 0x08); // Route SFLP dans le FIFO

    // 5. Activation du Batching FIFO (0x25 = Accel @ 120Hz, Gyro @ 120Hz)
    writeRegister(REG_FIFO_CTRL3, 0x25); 

    // 6. Seuil d'interruption FIFO (Watermark = 18 mots)
    writeRegister(REG_FIFO_CTRL1, 18); 
    writeRegister(REG_FIFO_CTRL2, 0x00); 

    // 7. Route l'interruption Watermark sur INT1
    writeRegister(REG_INT1_CTRL, 0x08);

    // 8. Passer le FIFO en mode Continu (Stream)
    writeRegister(REG_FIFO_CTRL4, 0x06);

    return true;
}

// ==========================================
// TRAITEMENT DES DONNÉES DU FIFO
// ==========================================
void processFifoBuffer() {
    uint16_t status = readRegister(REG_FIFO_STATUS1) | ((readRegister(REG_FIFO_STATUS2) & 0x03) << 8);
    if (status == 0) return;

    AccelData accel = {0};
    GyroData  gyro  = {0};
    QuatData  q     = {0};

    bool newAccel = false, newGyro = false, newSflp = false;

    // Fast FP16 vers FP32 pour la lecture SFLP
    auto fp16tofp32 = [](uint16_t h) -> float {
        uint32_t w = (h & 0x7FFF) << 13;
        uint32_t sign = (h & 0x8000) << 16;
        uint32_t exp = (h & 0x7C00) >> 10;
        if (exp == 0x1F) exp = 0xFF;
        else if (exp != 0) exp += (127 - 15);
        uint32_t res = sign | (exp << 23) | w;
        float f;
        memcpy(&f, &res, sizeof(f));
        return f;
    };

    for (uint16_t i = 0; i < status; i++) {
        uint8_t frame[7];
        SPI.beginTransaction(SPISettings(5000000, MSBFIRST, SPI_MODE0));
        digitalWrite(PIN_SPI_CS, LOW);
        SPI.transfer(REG_FIFO_DATA_OUT_TAG | 0x80);
        for (uint8_t j = 0; j < 7; j++) frame[j] = SPI.transfer(0x00);
        digitalWrite(PIN_SPI_CS, HIGH);
        SPI.endTransaction();

        uint8_t tag = frame[0] >> 3;

        // TAG 0x01: GYROSCOPE BRUT
        if (tag == 0x01) {
            int16_t rx = (int16_t)(frame[1] | (frame[2] << 8));
            int16_t ry = (int16_t)(frame[3] | (frame[4] << 8));
            int16_t rz = (int16_t)(frame[5] | (frame[6] << 8));

            gyro.x = rx * 0.070f; // Sensibilité à +/- 2000 dps (70 mdps/LSB)
            gyro.y = ry * 0.070f;
            gyro.z = rz * 0.070f;
            newGyro = true;
        }
        // TAG 0x02: ACCÉLÉROMÈTRE BRUT
        else if (tag == 0x02) {
            int16_t rx = (int16_t)(frame[1] | (frame[2] << 8));
            int16_t ry = (int16_t)(frame[3] | (frame[4] << 8));
            int16_t rz = (int16_t)(frame[5] | (frame[6] << 8));

            accel.x = rx * 0.000122f; // Sensibilité à +/- 4g (0.122 mg/LSB)
            accel.y = ry * 0.000122f;
            accel.z = rz * 0.000122f;
            newAccel = true;
        }
        // TAG 0x13: QUATERNION SFLP
        else if (tag == 0x13) {
            uint16_t rx = frame[1] | (frame[2] << 8);
            uint16_t ry = frame[3] | (frame[4] << 8);
            uint16_t rz = frame[5] | (frame[6] << 8);

            q.x = fp16tofp32(rx);
            q.y = fp16tofp32(ry);
            q.z = fp16tofp32(rz);
            float sumSq = q.x * q.x + q.y * q.y + q.z * q.z;
            q.w = (sumSq < 1.0f) ? sqrtf(1.0f - sumSq) : 0.0f;
            newSflp = true;
        }
    }

    // --- ENVOI DE SÉRIE & ÉMISSION SUR LE BUS CAN ---
    if (newAccel) {
        Serial.printf("ACCEL [g]   -> X: %6.3f | Y: %6.3f | Z: %6.3f\n", accel.x, accel.y, accel.z);
        // CAN ID 0x100 : Envoi de l'Accéléromètre (mg)
        sendCanFrame(0x100, (int16_t)(accel.x * 1000), (int16_t)(accel.y * 1000), (int16_t)(accel.z * 1000));
    }
    if (newGyro) {
        Serial.printf("GYRO  [dps] -> X: %6.1f | Y: %6.1f | Z: %6.1f\n", gyro.x, gyro.y, gyro.z);
        // CAN ID 0x101 : Envoi du Gyroscope (dps)
        sendCanFrame(0x101, (int16_t)gyro.x, (int16_t)gyro.y, (int16_t)gyro.z);
    }
    if (newSflp) {
        Serial.printf("SFLP  [QUAT]-> W: %5.3f | X: %5.3f | Y: %5.3f | Z: %5.3f\n", q.w, q.x, q.y, q.z);
    }
}

// ==========================================
// SETUP & LOOP
// ==========================================
void setup() {
    pinMode(PIN_LED_ERROR, OUTPUT);
    pinMode(PIN_LED_CONNECTED, OUTPUT);
    digitalWrite(PIN_LED_ERROR, LOW);
    digitalWrite(PIN_LED_CONNECTED, LOW);

    pinMode(PIN_SPI_CS, OUTPUT);
    digitalWrite(PIN_SPI_CS, HIGH);

    pinMode(PIN_IMU_INT1, INPUT_PULLDOWN);
    attachInterrupt(digitalPinToInterrupt(PIN_IMU_INT1), imuIsr, RISING);

    Serial.begin(115200);
    uint32_t t0 = millis();
    while (!Serial && (millis() - t0 < 3000));

    Serial.println("\n==========================================");
    Serial.println("--- DEMARRAGE BIMU (ACCEL + GYRO + CAN) ---");
    Serial.println("==========================================");

    initCAN();

    SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI, PIN_SPI_CS);

    if (initLSM6DSV16BX()) {
        Serial.println("STATUS: LSM6DSV16BX, SFLP & CAN configurés avec succès !");
        digitalWrite(PIN_LED_CONNECTED, HIGH);
    } else {
        Serial.println("STATUS: Erreur d'initialisation IMU");
        digitalWrite(PIN_LED_ERROR, HIGH);
        while (1) {
            digitalWrite(PIN_LED_ERROR, !digitalRead(PIN_LED_ERROR));
            delay(100);
        }
    }
}

void loop() {
    if (fifoWatermarkFlag) {
        fifoWatermarkFlag = false;
        processFifoBuffer();
    }
}