/**
 * @file Communication.hpp
 * @brief Interface des fonctions liées au bus CAN et à la surveillance du heartbeat.
 */

#pragma once

#include "Types.hpp"

/// Délai maximal toléré sans réception de heartbeat avant de déclencher une erreur [ms]
#define HEARTBEAT_TIMEOUT_MS   1000

/**
 * @brief Vérifie l'état du heartbeat reçu sur le bus CAN.
 *
 * @details Allume LED_PIN_CONNECTED lorsqu'un heartbeat vient d'être reçu. Si aucun
 *          heartbeat n'a été reçu depuis plus de HEARTBEAT_TIMEOUT_MS millisecondes,
 *          appelle handleError() avec ErrorCode::HEARTBEAT_TIMEOUT (voir
 *          ErrorHandling.hpp).
 */
void checkHeartbeat();

/**
 * @brief Envoie les valeurs IMU calculées (moyennées) sur le bus CAN.
 *
 * @details Appelée par readImuFifoBurst() (voir Imu.hpp) immédiatement après le calcul
 *          de la moyenne du paquet lu, à une cadence d'environ 100 Hz minimum (davantage
 *          si requis par la carte mère de l'exosquelette).
 *
 * @param[in] p_data Valeurs IMU moyennées à transmettre.
 */
void sendImuDataOverCan(ImuData p_data);
