## Objectifs

Le module BIMU doit répondre aux exigences suivantes :

- Communication **CAN** avec le reste de l'exosquelette.
- Fréquence minimale de transmission des données de **100 Hz**.
- Objectif de **200 Hz** afin de permettre une évolution future du système.
- Précision d'orientation minimale de **±1°**.
- Consommation électrique aussi faible que possible.
- Utilisation prioritaire des fonctionnalités embarquées du **LSM6DSV16BX**, notamment l'algorithme **SFLP**, afin de limiter la charge de calcul du microcontrôleur et amélioré la qualité des mesures.

## Mapping des pins de l'ESP32

| GPIO | Fonction | Note |
|---|---|---|
| GPIO0 | TWAI/CAN TX | |
| GPIO1 | TWAI/CAN RX | |
| GPIO2 | IMU MISO | strapping pin, sans risque en usage normal |
| GPIO3 | IMU INT2 | erreur interne du capteur |
| GPIO4 | IMU INT1 | seuil FIFO atteint (watermark) |
| GPIO5 | LED Error | La LED ne semble pas vouloir fonctionné dans notre cas|
| GPIO6 | IMU SCLK | |
| GPIO7 | IMU MOSI | |
| GPIO8 | LED Connected | strapping pin, sans risque pour une LED |
| GPIO9 | Boot | strapping pin standard |
| GPIO10 | IMU CS | |
| GPIO18 | USB D- | correspond au mapping par défaut du chip |
| GPIO19 | USB D+ | correspond au mapping par défaut du chip |
| GPIO20 | UART RX | |
| GPIO21 | UART TX | |
| CHIP_EN | Enable | broche matérielle dédiée, pas un GPIO logiciel |

---

## Stratégie de configuration et de lecture de l'IMU

L'IMU doit être configurée de façon à fournir des données d'orientation à une fréquence suffisante pour respecter l'objectif de transmission CAN de **100 Hz minimum**, avec la possibilité d'augmenter cette fréquence à **200 Hz**.

### Fréquences à distinguer

Les fréquences suivantes doivent être considérées séparément :

1. **ODR de l'accéléromètre**  
   Fréquence à laquelle l'accéléromètre génère de nouvelles mesures.

2. **ODR du gyroscope**  
   Fréquence à laquelle le gyroscope génère de nouvelles mesures.

3. **ODR du SFLP**  
   Fréquence à laquelle l'algorithme de fusion embarqué génère les données d'orientation.

4. **Fréquence de lecture du FIFO**  
   Fréquence à laquelle le ESP32-C3 récupère les données accumulées dans le FIFO.

5. **Fréquence de transmission CAN**  
   Fréquence à laquelle les données sont envoyées au reste de l'exosquelette.

Ces différentes fréquences ne doivent pas être confondues.

---

## Configuration initiale recommandée

La configuration finale des ODR devra être validée à partir des limitations et recommandations du **SFLP** dans la documentation ST.

La configuration initiale doit cependant viser :

- **Accéléromètre :** ODR supérieure ou égale à la fréquence nécessaire au SFLP.
- **Gyroscope :** ODR supérieure ou égale à la fréquence nécessaire au SFLP.
- **SFLP :** configuré pour fournir les données d'orientation à une fréquence compatible avec une sortie de **100 Hz minimum**.
- **Transmission CAN :** 100 Hz minimum.
- **Objectif futur :** 200 Hz.

> Les valeurs exactes des ODR doivent être choisies parmi les valeurs officiellement supportées par le LSM6DSV16BX et compatibles avec le fonctionnement du SFLP.

---

## Utilisation du FIFO

Le **FIFO matériel du LSM6DSV16BX** doit être utilisé afin de limiter le nombre de transactions SPI et réduire la charge du ESP32-C3.

Une lecture en rafale via **SPI** doit être déclenchée lorsqu'une des deux conditions suivantes est remplie :

1. Le FIFO atteint le seuil configuré.

**OU**

2. Un délai maximal de **10 ms** est atteint.

Cette stratégie garantit que le programme récupère régulièrement les données, même si le seuil du FIFO n'est pas atteint.

### Configuration initiale

- Communication avec l'IMU : **SPI**.
- Utilisation du **FIFO matériel**.
- Délai maximal entre deux lectures : **10 ms**.
- Fréquence minimale de lecture : **100 Hz**.
- Le seuil du FIFO doit être facilement configurable.
- Le système doit pouvoir être modifié ultérieurement pour permettre une fréquence de **200 Hz**.

---

## Important — Données utilisées

Les données prioritaires à récupérer sont celles générées par le **SFLP** :

- Quaternion / Orientation.
- Gravity Vector.
- Autres sorties SFLP si nécessaire.

Le programme ne doit pas recalculer inutilement la fusion des données sur le ESP32-C3.

La stratégie de lecture doit être adaptée aux données réellement placées dans le FIFO et aux mécanismes recommandés par ST pour le fonctionnement du SFLP.

---

## Points à valider pendant l'implémentation

Le programmeur doit confirmer dans la documentation du LSM6DSV16BX :

- Les ODR compatibles avec le SFLP.
- La fréquence maximale de sortie des données SFLP.
- Les données SFLP pouvant être placées dans le FIFO.
- La configuration correcte du seuil FIFO.
- Les registres nécessaires pour activer les interruptions FIFO.
- La méthode recommandée pour lire les données SFLP.
- La relation entre l'ODR des capteurs et l'ODR du SFLP.

### Documentation

- [LSM6DSV16BX — Page officielle ST](https://www.st.com/en/mems-and-sensors/lsm6dsv16bx.html)
- [LSM6DSV16BX — Datasheet](https://www.st.com/resource/en/datasheet/lsm6dsv16bx.pdf)
- [AN5845 — Documentation d'application du LSM6DSV16BX](https://www.st.com/resource/en/application_note/an5845-lsm6dsv16bx-6axis-imu-with-sensor-fusion-ai-qvar-hearable-features-for-tws-stmicroelectronics.pdf)


