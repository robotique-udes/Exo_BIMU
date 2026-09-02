/**
 * @file Main.cpp
 * @brief Point d'entrée : initialisation des périphériques de la carte (UART, TWAI/CAN,
 *        LEDs de statut, IMU SPI).
 */

#include "Config.hpp"
// Voir Config.hpp pour le mapping pin physique <-> GPIO et les notes de câblage.
#include "driver/gpio.h"
#include "driver/twai.h"
#include "driver/spi_master.h"

// --- Fonctions et méthodes ---

/**
 * @brief Configure les GPIO simples (LEDs de statut) en mode sortie.
 */
void setupStatusLeds()
{
    gpio_set_direction(LED_PIN_CONNECTED, GPIO_MODE_OUTPUT);
    gpio_set_direction(LED_PIN_ERROR, GPIO_MODE_OUTPUT);

    gpio_set_level(LED_PIN_CONNECTED, 0);
    gpio_set_level(LED_PIN_ERROR, 0);
}

/**
 * @brief Initialise le contrôleur TWAI (bus CAN) avec les pins définis dans Config.hpp.
 */
void setupCan()
{
    twai_general_config_t generalConfig = TWAI_GENERAL_CONFIG_DEFAULT(
        TWAI_CAN_PIN_TX, TWAI_CAN_PIN_RX, TWAI_MODE_NORMAL);
    twai_timing_config_t timingConfig = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t filterConfig = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    twai_driver_install(&generalConfig, &timingConfig, &filterConfig);
    twai_start();
}

/**
 * @brief Initialise le bus SPI utilisé par l'IMU LSM6DSV16BXTR.
 */
void setupImuSpi()
{
    spi_bus_config_t busConfig = {};
    busConfig.mosi_io_num = IMU_PIN_MOSI;
    busConfig.miso_io_num = IMU_PIN_MISO;
    busConfig.sclk_io_num = IMU_PIN_SCLK;
    busConfig.quadwp_io_num = -1;
    busConfig.quadhd_io_num = -1;

    spi_bus_initialize(SPI2_HOST, &busConfig, SPI_DMA_CH_AUTO);

    gpio_set_direction(IMU_PIN_CS, GPIO_MODE_OUTPUT);
    gpio_set_level(IMU_PIN_CS, 1);

    gpio_set_direction(IMU_PIN_INT1, GPIO_MODE_INPUT);
    gpio_set_direction(IMU_PIN_INT2, GPIO_MODE_INPUT);
}

extern "C" void app_main()
{
    setupStatusLeds();
    setupCan();
    setupImuSpi();

    gpio_set_level(LED_PIN_CONNECTED, 1);
}
