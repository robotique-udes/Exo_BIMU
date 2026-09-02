/**
 * @file Imu.hpp
 * @brief Interface du module de gestion de l'IMU LSM6DSV16BXTR : configuration,
 *        lecture groupée via le FIFO matériel, surveillance de la température, et
 *        conversion des mesures.
 *
 * @details L'IMU échantillonne en interne à environ 7.65 kHz et accumule les
 *          échantillons dans son propre FIFO matériel, plutôt que de générer une
 *          interruption par échantillon. Une lecture en rafale (readImuFifoBurst())
 *          est déclenchée par l'un des deux événements suivants, selon lequel survient
 *          en premier :
 *            - le FIFO atteint son seuil de remplissage IMU_FIFO_WATERMARK_SAMPLES
 *              (interruption IMU_PIN_INT1, voir onImuFifoWatermark()) ;
 *            - IMU_MAX_READ_INTERVAL_MS s'est écoulé sans que le seuil soit atteint
 *              (minuteur périodique, voir onImuPeriodicRead()), pour borner la latence
 *              à ~100 Hz même à faible débit.
 *          Chaque lecture groupée convertit puis moyenne tous les échantillons du
 *          paquet lu, et transmet directement le résultat sur CAN — il n'y a pas
 *          d'accumulateur de moyenne mobile séparé.
 */

#pragma once

#include "Types.hpp"

/// Température minimale considérée normale pour l'IMU [°C]
#define IMU_TEMP_MIN_CELSIUS           20.0f
/// Température maximale considérée normale pour l'IMU [°C]
#define IMU_TEMP_MAX_CELSIUS           30.0f
/// Seuil de remplissage du FIFO déclenchant une lecture (interruption IMU_PIN_INT1),
/// calibré pour ~100 Hz de sortie à ~7.65 kHz d'échantillonnage.
#define IMU_FIFO_WATERMARK_SAMPLES     75
/// Intervalle maximal entre deux lectures du FIFO, même si le seuil n'est pas atteint [ms]
/// (~100 Hz, cohérent avec IMU_FIFO_WATERMARK_SAMPLES pour que le seuil ait le temps
/// d'être atteint avant le déclenchement périodique dans le cas normal)
#define IMU_MAX_READ_INTERVAL_MS       10

// =====================================================================
// --- Configuration et interruptions ---
// =====================================================================

/**
 * @brief Configure l'IMU au démarrage : mode de fonctionnement, échelles de mesure, et
 *        interruptions matérielles (INT1 = seuil FIFO atteint, INT2 = erreur).
 *
 * @details Suppose que le bus SPI est déjà initialisé (voir setupImuSpi() dans
 *          Main.cpp). Configure les registres du LSM6DSV16BXTR : active le FIFO en
 *          mode continu, fixe son seuil de déclenchement à
 *          IMU_FIFO_WATERMARK_SAMPLES, et active la génération d'interruption sur
 *          IMU_PIN_INT1 lorsque ce seuil est atteint, et sur IMU_PIN_INT2 en cas de
 *          condition d'erreur interne du capteur.
 */
void setupImu();

/**
 * @brief Gestionnaire déclenché par IMU_PIN_INT1 lorsque le FIFO de l'IMU atteint son
 *        seuil de remplissage (IMU_FIFO_WATERMARK_SAMPLES).
 *
 * @details Délègue la lecture à readImuFifoBurst().
 */
void onImuFifoWatermark();

/**
 * @brief Point d'entrée périodique (minuteur, ~100 Hz max) garantissant qu'une lecture
 *        du FIFO a lieu même si le seuil de remplissage n'est pas atteint.
 *
 * @details Appelée toutes les IMU_MAX_READ_INTERVAL_MS millisecondes. Délègue la
 *          lecture à readImuFifoBurst(), qui ne fait rien si le FIFO est vide.
 */
void onImuPeriodicRead();

/**
 * @brief Gestionnaire déclenché par IMU_PIN_INT2 lorsque l'IMU signale une condition
 *        d'erreur interne.
 *
 * @details Délègue le traitement à handleError() (voir ErrorHandling.hpp) avec
 *          ErrorCode::IMU_HARDWARE_ERROR.
 */
void onImuError();

// =====================================================================
// --- Lecture groupée et conversion ---
// =====================================================================

/**
 * @brief Lit en une seule rafale SPI tous les échantillons actuellement présents dans
 *        le FIFO de l'IMU, les convertit, calcule leur moyenne, et transmet le résultat
 *        sur CAN.
 *
 * @details Point d'entrée commun à onImuFifoWatermark() et onImuPeriodicRead(), pour
 *          éviter de dupliquer la logique de lecture (principe DRY). Si le FIFO est
 *          vide au moment de l'appel (cas du déclenchement périodique alors que le
 *          seuil n'a pas été atteint), ne fait rien. Sinon : lecture groupée via SPI,
 *          conversion de chaque échantillon (voir convertRawImuData()), moyenne du
 *          paquet, puis appel à sendImuDataOverCan() (voir Communication.hpp).
 */
void readImuFifoBurst();

/**
 * @brief Lit la température actuelle de l'IMU et vérifie qu'elle reste dans la plage
 *        normale de fonctionnement.
 *
 * @details Si la température mesurée sort de la plage [IMU_TEMP_MIN_CELSIUS,
 *          IMU_TEMP_MAX_CELSIUS], fait clignoter la LED d'erreur pour signaler une
 *          dérive thermique (distinct d'une erreur matérielle franche gérée par
 *          onImuError()), et appelle handleError() avec
 *          ErrorCode::IMU_TEMPERATURE_OUT_OF_RANGE. Une dérive thermique peut fausser
 *          légèrement les données, mais ne les invalide pas : ce n'est pas une erreur
 *          bloquante, seulement un signal de dégradation de précision.
 *
 * @return La température mesurée, en degrés Celsius.
 */
float checkImuTemperature();

/**
 * @brief Convertit un échantillon brut de l'IMU (comptes ADC) en valeurs physiques
 *        utilisables (g pour l'accélération, °/s pour la vitesse angulaire).
 *
 * @param[in] p_rawSample Échantillon brut lu depuis le FIFO SPI de l'IMU.
 *
 * @return Les valeurs converties en unités physiques.
 */
ImuData convertRawImuData(RawImuSample p_rawSample);
