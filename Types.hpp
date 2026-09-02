/**
 * @file Types.hpp
 * @brief Structures et énumérations partagées entre les modules du projet.
 */

#pragma once

#include <cstdint>

/**
 * @brief Échantillon brut lu depuis les registres SPI du LSM6DSV16BXTR.
 *
 * @details Valeurs telles que renvoyées par le capteur, avant application des
 *          facteurs d'échelle (voir convertRawImuData() dans Imu.hpp).
 */
struct RawImuSample
{
    int16_t accelX; ///< Accélération brute axe X (compte ADC)
    int16_t accelY; ///< Accélération brute axe Y (compte ADC)
    int16_t accelZ; ///< Accélération brute axe Z (compte ADC)
    int16_t gyroX;  ///< Vitesse angulaire brute axe X (compte ADC)
    int16_t gyroY;  ///< Vitesse angulaire brute axe Y (compte ADC)
    int16_t gyroZ;  ///< Vitesse angulaire brute axe Z (compte ADC)
};

/**
 * @brief Valeurs IMU converties en unités physiques utilisables.
 *
 * @details Résultat de convertRawImuData(), moyenné sur un paquet FIFO et transmis sur
 *          le bus CAN (voir readImuFifoBurst() dans Imu.hpp).
 */
struct ImuData
{
    float accelX;       ///< Accélération axe X [g]
    float accelY;       ///< Accélération axe Y [g]
    float accelZ;       ///< Accélération axe Z [g]
    float gyroX;         ///< Vitesse angulaire axe X [°/s]
    float gyroY;         ///< Vitesse angulaire axe Y [°/s]
    float gyroZ;         ///< Vitesse angulaire axe Z [°/s]
    float temperature;   ///< Température du capteur [°C]
};

/**
 * @brief Code identifiant la source d'une erreur système.
 *
 * @details Utilisé par handleError() (voir ErrorHandling.hpp) pour distinguer
 *          l'origine d'une erreur dans le message CAN envoyé.
 */
enum class ErrorCode
{
    IMU_HARDWARE_ERROR,   ///< Erreur interne signalée par l'IMU (interruption INT2)
    IMU_TEMPERATURE_OUT_OF_RANGE, ///< Température de l'IMU hors de la plage normale
    HEARTBEAT_TIMEOUT,    ///< Aucun heartbeat reçu depuis plus de HEARTBEAT_TIMEOUT_MS
};
