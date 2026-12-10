#include <Arduino.h>
#include "driver/twai.h" // Driver CAN (TWAI) natif ESP32

// ==========================================
// CONFIGURATION MATÉRIELLE
// ==========================================
// Broches configurées pour correspondre à votre câblage croisé
constexpr uint8_t PIN_CAN_TX = 1; // Rejoint le Tx/D de la puce SN65HVD232
constexpr uint8_t PIN_CAN_RX = 0; // Rejoint le Rx/R de la puce SN65HVD232

// ==========================================
// INITIALISATION DU DRIVER CAN (TWAI)
// ==========================================
bool initCAN() {
    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)PIN_CAN_TX, (gpio_num_t)PIN_CAN_RX, TWAI_MODE_NORMAL);
    twai_timing_config_t t_config  = TWAI_TIMING_CONFIG_500KBITS(); // Vitesse : 500 kbps
    twai_filter_config_t f_config  = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) {
        Serial.println("Erreur: Driver CAN (TWAI) non installe");
        return false;
    }
    if (twai_start() != ESP_OK) {
        Serial.println("Erreur: Bus CAN impossible a demarrer");
        return false;
    }
    Serial.println("Bus CAN démarré à 500 kbps ! En attente de trames...");
    return true;
}

// ==========================================
// DÉCODAGE ET AFFICHAGE DES TRAMES CAN
// ==========================================
void parseAndPrintCanMessage(const twai_message_t &message) {
    // ----------------------------------------------------
    // DÉCODAGE CAN ID 0x100 : ACCÉLÉROMÈTRE (X, Y, Z)
    // ----------------------------------------------------
    if (message.identifier == 0x100 && message.data_length_code == 6) {
        int16_t rawX = (int16_t)(message.data[0] | (message.data[1] << 8));
        int16_t rawY = (int16_t)(message.data[2] | (message.data[3] << 8));
        int16_t rawZ = (int16_t)(message.data[4] | (message.data[5] << 8));

        // Conversion mg -> g
        float ax = rawX / 1000.0f;
        float ay = rawY / 1000.0f;
        float az = rawZ / 1000.0f;

        Serial.printf("[0x100] ACCEL [g]   -> X: %6.3f | Y: %6.3f | Z: %6.3f\n", ax, ay, az);
    }
    // ----------------------------------------------------
    // DÉCODAGE CAN ID 0x101 : GYROSCOPE (X, Y, Z)
    // ----------------------------------------------------
    else if (message.identifier == 0x101 && message.data_length_code == 6) {
        int16_t rawX = (int16_t)(message.data[0] | (message.data[1] << 8));
        int16_t rawY = (int16_t)(message.data[2] | (message.data[3] << 8));
        int16_t rawZ = (int16_t)(message.data[4] | (message.data[5] << 8));

        // Valeurs directes en dps
        float gx = (float)rawX;
        float gy = (float)rawY;
        float gz = (float)rawZ;

        Serial.printf("[0x101] GYRO  [dps] -> X: %6.1f | Y: %6.1f | Z: %6.1f\n", gx, gy, gz);
    }
    // ----------------------------------------------------
    // TRACE BRUTE POUR LES AUTRES IDs
    // ----------------------------------------------------
    else {
        Serial.printf("[0x%03X] AUTRE TRAME | DLC: %d | Data: ", message.identifier, message.data_length_code);
        for (int i = 0; i < message.data_length_code; i++) {
            Serial.printf("%02X ", message.data[i]);
        }
        Serial.println();
    }
}

// ==========================================
// SETUP & LOOP
// ==========================================
void setup() {
    Serial.begin(115200);
    delay(2000); // Laisse 2 secondes au Serial pour se stabiliser

    Serial.println("\n==========================================");
    Serial.println("--- DÉCODEUR DE TRAMES CAN (IMU RX) ---");
    Serial.println("==========================================");

    if (!initCAN()) {
        Serial.println("ÉCHEC de l'initialisation du CAN.");
    }
}

void loop() {
    twai_message_t message;
    
    // Tente de lire une trame CAN (timeout 10 ms)
    if (twai_receive(&message, pdMS_TO_TICKS(10)) == ESP_OK) {
        parseAndPrintCanMessage(message);
    }
}