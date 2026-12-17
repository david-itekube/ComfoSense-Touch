# ComfoSense-Touch — Mode Paul Novus 300 (RS485 lecture seule)

Documentation spécifique pour la cible PlatformIO `[env:nanoc6_rs485]` : passerelle passive **M5Stack NanoC6 (ESP32-C6) + RS485 → MQTT / Home Assistant** pour les VMC **Zehnder Paul Novus 300 / F300**.

> [!IMPORTANT]
> Ce mode fonctionne strictement en **lecture seule** : aucune trame n'est émise sur le bus RS485 (zéro risque de collision avec l'écran TFT mural existant).

---

## Matériel recommandé

- **Contrôleur** : M5Stack NanoC6 (ESP32-C6, flash 4 Mo)
- **Interface RS485** : **M5Stack Unit RS485-ISO (`U094`)** — isolation galvanique, gestion automatique de direction, alimentation 5 V directe sur le port Grove.

### Brochage par défaut (`src/board_config.h`)

| Signal | GPIO | Notes |
| --- | --- | --- |
| `RS485_TX_GPIO` | `1` | Non utilisé (aucune émission) |
| `RS485_RX_GPIO` | `2` | Réception RS485 (`9600 bps, 8N1`) |
| `RS485_DERE_GPIO` | `-1` | `-1` = auto-direction (`U094`). Si `>= 0`, forcé à `LOW` (RX seul) |
| `RS485_BAUD` | `9600` | Vitesse bus Paul Novus 300 |
| `RGB_LED_PIN` | `20` | LED WS2812 d'état intégrée (alim sur GPIO `19`) |
| `BOOT_BUTTON_PIN` | `9` | Appui long (3 s) : ouvre le portail WiFiManager |

---

## Compilation et flash

1. Copier `src/secrets_template.h` vers `src/secrets.h` et renseigner vos identifiants Wi-Fi / MQTT.
2. Compiler et téléverser :

```bash
pio run -e nanoc6_rs485
pio run -e nanoc6_rs485 -t upload
pio device monitor
```

Caractéristiques de la cible `[env:nanoc6_rs485]` (`platformio.ini`) :
- Étend `nanoc6_nomatter` (sans Matter, partition `default.csv`, `--flash_size 4MB`).
- Active `-D USE_PAUL_NOVUS_RS485=1`.
- Consommation typique vérifiée à la compilation : **RAM 37,6 %**, **Flash 88,9 %** (`1 165 473 / 1 310 720` octets).

---

## Protocole décodé

Implémentation basée sur [lbaey/ha-paul-novus](https://github.com/lbaey/ha-paul-novus) (`src/comfoair/paul_novus_protocol.h`) :
- Trames à en-tête validé par **CRC-16 CCITT** (`novusCrcOk`), resynchronisation octet par octet en cas d'erreur.
- Tampon statique de **256 octets** (aucune allocation dynamique dans `loop()`).
- Commande `0x85` prise en charge :

| Sous-commande | Contenu décodé |
| --- | --- |
| `0x44` (`len == 25`) | Températures : soufflage (`supply`), air extérieur (`outdoor`), reprise (`extract`), rejet (`exhaust`) |
| `0x1A` (`len >= 9`) | État bypass (ouvert `100` / fermé `0`) |
| `0x28` (`len >= 9`) | Niveau / vitesse ventilation (`fan_speed`) |
| `0x26` (`len >= 13`) | Heures totales de service (`service_hours_total`) et heures ventilateur (`fan_runtime_hours`) |
| `0x09` / reg `0x3E` (`len >= 34`) | Jours restants avant remplacement du filtre |

Les trames `0x85` inconnues sont journalisées en hexadécimal sur le port série (`[RS485] sub=0x.. len=..: ...`) pour faciliter le diagnostic.

---

## Home Assistant (MQTT Discovery)

L'auto-discovery (`src/mqtt/ha_discovery.cpp`) publie un appareil dédié :
- **Nom** : `Paul Novus 300 MVHR`
- **Modèle** : `Paul Novus 300`
- **Fabricant** : `Zehnder`
- **Statut global** : `<MQTT_PREFIX>/status` (`online` / `offline`)
- **Statut bus RS485** : `<MQTT_PREFIX>/bus` (`online` avec heartbeat toutes les 30 s, `offline` après 60 s sans trame CRC valide)

### Entités publiées (14)

| Topic (`<MQTT_PREFIX>/...`) | Type HA | Unité / Valeurs | Catégorie |
| --- | --- | --- | --- |
| `supply_air_temp` | `sensor` | `°C` | principale |
| `outdoor_air_temp` | `sensor` | `°C` | principale |
| `extract_air_temp` | `sensor` | `°C` | principale |
| `exhaust_air_temp` | `sensor` | `°C` | principale |
| `heat_recovery_efficiency` | `sensor` | `%` | principale |
| `bypass_state` | `sensor` | `%` (`0` / `100`) | principale |
| `fan_speed` | `sensor` | niveau | principale |
| `remaining_days_filter_replacement` | `sensor` | `d` | `diagnostic` |
| `service_hours_total` | `sensor` | `h` | `diagnostic` |
| `fan_runtime_hours` | `sensor` | `h` | `diagnostic` |
| `bus` | `binary_sensor` | `online` / `offline` | `diagnostic` |
| `wifi_rssi` | `sensor` | `dBm` | `diagnostic` |
| `uptime` | `sensor` | `s` | `diagnostic` |
| `commands/restart` | `button` | `1` | `config` |

Les entités et commandes spécifiques à la ComfoAir Q (CAN) sont volontairement masquées dans ce mode.

---

## Interface web interne

Le serveur HTTP intégré (`http://<ip-du-nanoc6>/`) expose :
- `GET /status` : tableau de bord JSON temps réel alimenté par les données RS485 (`paulNovusRs485`).
- Configuration Wi-Fi / MQTT persistée en NVS (`Preferences`) via le portail WiFiManager (valeurs par défaut issues de `src/secrets.h`).

---

## Tests unitaires

Le décodage CRC-16, températures, durées et trames `0x85` est couvert en natif :

```bash
pio test -e native
```

---

## Limites connues & points d'attention

- **Lecture seule uniquement** : aucune commande de pilotage (vitesse, bypass, reset filtre) n'est envoyée sur le bus RS485.
- **Validation terrain** : le décodage et l'auto-discovery ont été vérifiés par tests unitaires et compilation, mais pas encore testés sur une VMC Zehnder Paul Novus 300 réelle.
- **Matter** : ce profil désactive Matter (`MATTER_ENABLED=0`) afin de garder la partition 4 Mo légère et stable.
- **Électrique** : vérifier le câblage `A`/`B`/`GND` entre l'écran TFT, la VMC et le module RS485 isolé. Ne jamais alimenter un transceiver 3,3 V non régulé directement sur la broche 5 V du port Grove.

---

## Remerciements

- [lbaey/ha-paul-novus](https://github.com/lbaey/ha-paul-novus) pour le rétro-ingénierie du protocole RS485 Paul Novus 300.
- [vincentmakes](https://github.com/vincentmakes) pour le projet original ComfoSense-Touch.
- Développé avec l'aide de **Gemini**.
