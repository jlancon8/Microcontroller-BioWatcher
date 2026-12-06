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

Ce fichier ne doit pas être ajouté au dépôt Git.

## 3. Configuration

Dans `AppConfig.h`, vérifier les paramètres suivants :

- Adresse IP et port du serveur TCP.
- Type de dispositif et liste des capteurs.
- Coordonnées géographiques.
- Intervalle de mesure.

### Branchement I²C

| Signal | ESP32 |
|---|---|
| SDA | GPIO 22 |
| SCL | GPIO 19 |
| BME280 | Adresse `0x76` |
| SCD40 | Adresse `0x62` |

Les deux capteurs partagent le même bus I²C.

## 4. Compilation et téléversement

1. Connecter l'ESP32 à l'ordinateur par USB.
2. Sélectionner la carte ESP32 et le port COM dans Arduino IDE.
3. Vérifier puis téléverser le programme.
4. En cas d'échec de connexion, maintenir le bouton `BOOT` pendant la phase de connexion.

## 5. Fonctionnement

Au démarrage, le firmware :

1. Initialise les capteurs.
2. Se connecte au Wi-Fi.
3. Se connecte au serveur TCP.
4. Récupère ou crée la clé d'identification du module.
5. Récupère la configuration du serveur.
6. Transmet périodiquement les mesures de température, humidité, pression et CO₂.

La clé du module et l'intervalle d'envoi sont conservés dans la mémoire non volatile de l'ESP32 grâce à `Preferences`.

## 6. Vérification

Ouvrir le moniteur série dans Arduino IDE et sélectionner **115200 bauds**.

Les messages permettent de vérifier l'initialisation des capteurs, la connexion Wi-Fi, la connexion au serveur et la transmission des mesures.

Les réponses du serveur commençant par `OK` indiquent que les commandes ont été acceptées.

## 7. Fonctionnement autonome

Après le téléversement, l'ESP32 peut fonctionner sans ordinateur. Il suffit de le connecter à une alimentation USB externe (adaptateur secteur ou batterie externe).

Le serveur TCP doit rester accessible sur le réseau Wi-Fi pour recevoir les mesures.