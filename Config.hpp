/**
 * @file Config.hpp
 * @brief Définition centralisée de tous les pins de la carte ESP32-C3 (clock 40MHz).
 *
 * @details Ce fichier regroupe le mapping matériel complet : UART, USB, TWAI/CAN,
 *          LEDs de statut, et l'IMU LSM6DSV16BXTR (SPI). Toute modification de
 *          câblage doit être répercutée ici et nulle part ailleurs (principe DRY).
 *
 * @note Les numéros de broches physiques du boîtier QFN32 (voir schéma) sont indiqués
 *       en commentaire à côté de chaque GPIO pour faciliter la vérification croisée
 *       avec le schéma électrique de la carte.
 */

#pragma once

#include "driver/gpio.h"

// =====================================================================
// --- UART0 (pins par défaut du chip) ---
// =====================================================================
#define UART_PIN_TX              GPIO_NUM_21   ///< Pin physique 28 (U0TXD), pin standard du chip
#define UART_PIN_RX              GPIO_NUM_20   ///< Pin physique 27 (U0RXD), pin standard du chip

// =====================================================================
// --- USB Serial/JTAG ---
// =====================================================================
#define USB_PIN_DM               GPIO_NUM_18   ///< D-, pin standard du chip
#define USB_PIN_DP               GPIO_NUM_19   ///< D+, pin standard du chip

// =====================================================================
// --- Broches système ---
// =====================================================================
// CHIP_EN (pin physique 7) est une broche matérielle dédiée au reset externe,
// pas un GPIO logiciel : aucun #define nécessaire.
#define BOOT_PIN                  GPIO_NUM_9    ///< Pin physique 15 — strapping pin standard (bootloader)

// =====================================================================
// --- TWAI / CAN ---
// =====================================================================
#define TWAI_CAN_PIN_RX           GPIO_NUM_0    ///< Pin physique 4
#define TWAI_CAN_PIN_TX           GPIO_NUM_1    ///< Pin physique 5

// =====================================================================
// --- LEDs de statut ---
// =====================================================================
#define LED_PIN_CONNECTED         GPIO_NUM_8    ///< Pin physique 14 — allumée quand le heartbeat est reçu
#define LED_PIN_ERROR             GPIO_NUM_5    ///< Pin physique 10 — erreur IMU ou dérive de température

// =====================================================================
// --- IMU LSM6DSV16BXTR (SPI) ---
// =====================================================================
#define IMU_PIN_SCLK              GPIO_NUM_6    ///< SPI CLK
#define IMU_PIN_MISO              GPIO_NUM_2    ///< SPI MISO — strapping pin, sans risque en usage normal
#define IMU_PIN_MOSI              GPIO_NUM_7    ///< SPI MOSI
#define IMU_PIN_CS                GPIO_NUM_10   ///< Chip Select
#define IMU_PIN_INT1              GPIO_NUM_4    ///< Seuil FIFO atteint (watermark)
#define IMU_PIN_INT2              GPIO_NUM_3    ///< Erreur interne du capteur
