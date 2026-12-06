# BioWatcher – Firmware ESP32

## 1. Prérequis

- Arduino IDE
- Carte ESP32
- Capteurs BME280 et SCD40
- Bibliothèques :
  - `Adafruit BME280 Library`
  - `Adafruit Unified Sensor`
  - `Sensirion I2C SCD4x`

## 2. Installation

Récupérer le dépôt GitHub et ouvrir `Microcontroller-BioWatcher.ino` avec Arduino IDE.

Créer un fichier `secrets.h` à partir de `secrets.example.h` et renseigner les identifiants Wi-Fi :

```cpp
#pragma once

// wifi credentials
#define WIFI_SSID "NOM_DU_WIFI"
#define WIFI_PASSWORD "MOT_DE_PASSE"
```

Ce fichier ne doit pas être ajouté au dépôt Git (il doit figurer dans le `.gitignore`).

## 3. Configuration

Toute la configuration est centralisée dans `AppConfig.h`. Aucune valeur n'est écrite en dur dans les autres fichiers.

- Adresse IP et port du serveur TCP (`SERVER_IP`, `SERVER_PORT`).
- Type de dispositif et liste des capteurs (`DEVICE_TYPE`, `SENSOR_LIST`).
- Coordonnées géographiques utilisées lors du premier enregistrement.
- Intervalle de mesure par défaut (`MEASURE_INTERVAL_MS`), ensuite remplacé par celui du serveur.
- Délais réseau et capteurs (timeouts Wi-Fi/serveur, intervalle de rafraîchissement de la configuration, délais de nouvelle tentative des capteurs).

### Branchement I²C

| Signal | ESP32 |
|---|---|
| SDA | GPIO 22 (`I2C_SDA_PIN`) |
| SCL | GPIO 19 (`I2C_SCL_PIN`) |
| BME280 | Adresse `0x76` (`BME280_I2C_ADDRESS`) |
| SCD40 | Adresse `0x62` (`SCD40_I2C_ADDRESS`) |

Les deux capteurs partagent le même bus I²C.

## 4. Structure du code

| Fichier | Rôle |
|---|---|
| `Microcontroller-BioWatcher.ino` | Point d'entrée : initialisation, relance des capteurs, lecture et envoi des mesures |
| `AppConfig.h` | Configuration centralisée (serveur, pins, adresses I²C, délais) |
| `BioWatcherClient.h/.cpp` | Client Wi-Fi/TCP : connexion, enregistrement, configuration, envoi des mesures |
| `BME280Sensor.h/.cpp` | Lecture température, humidité, pression |
| `SCD40Sensor.h/.cpp` | Lecture CO₂ (mesure périodique) |
| `secrets.h` | Identifiants Wi-Fi (non versionné) |

## 5. Compilation et téléversement

1. Connecter l'ESP32 à l'ordinateur par USB.
2. Sélectionner la carte ESP32 et le port COM dans Arduino IDE.
3. Vérifier puis téléverser le programme.
4. En cas d'échec de connexion, maintenir le bouton `BOOT` pendant la phase de connexion.

## 6. Fonctionnement

Au démarrage, le firmware :

1. Initialise les capteurs (un capteur en échec est automatiquement retenté ensuite).
2. Se connecte au Wi-Fi.
3. Se connecte au serveur TCP.
4. Récupère ou crée la clé d'identification du module (`AUTOREGISTER`).
5. Récupère la configuration du serveur (`GETCONFIG`).
6. Transmet périodiquement les mesures de température, humidité, pression et CO₂ (`STOREMEASURE`).

Le CO₂ est retenté chaque seconde si le SCD40 n'a pas encore de nouvelle mesure au moment de l'envoi.

Si le serveur répond que la clé est invalide, le module supprime sa clé, se ré-enregistre automatiquement puis redemande sa configuration. La connexion est toujours vérifiée avant chaque envoi, et le Wi-Fi comme le serveur sont reconnectés automatiquement en cas de perte.

La clé du module et l'intervalle d'envoi sont conservés dans la mémoire non volatile de l'ESP32 grâce à `Preferences`.

## 7. Vérification

Ouvrir le moniteur série dans Arduino IDE et sélectionner **115200 bauds**.

Les messages permettent de vérifier l'initialisation des capteurs, la connexion Wi-Fi, la connexion au serveur et la transmission des mesures.

Les réponses du serveur commençant par `OK` indiquent que les commandes ont été acceptées.

## 8. Fonctionnement autonome

Après le téléversement, l'ESP32 peut fonctionner sans ordinateur. Il suffit de le connecter à une alimentation USB externe (adaptateur secteur ou batterie externe).

Le serveur TCP doit rester accessible sur le réseau Wi-Fi pour recevoir les mesures.