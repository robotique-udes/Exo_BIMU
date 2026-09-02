/**
 * @file ErrorHandling.hpp
 * @brief Gestion centralisée des erreurs système.
 *
 * @details Toutes les sources d'erreur (interruption matérielle de l'IMU, dérive de
 *          température, timeout du heartbeat, etc.) passent par handleError(), pour
 *          éviter de dupliquer la logique d'allumage de LED et d'envoi CAN dans
 *          chaque module (principe DRY, voir le guide de style, section 7).
 */

#pragma once

#include "Types.hpp"

/**
 * @brief Gère une condition d'erreur : allume la LED d'erreur et envoie un message
 *        d'erreur sur le bus CAN identifiant sa source.
 *
 * @param[in] p_errorCode Code identifiant la source ou la nature de l'erreur.
 */
void handleError(ErrorCode p_errorCode);
