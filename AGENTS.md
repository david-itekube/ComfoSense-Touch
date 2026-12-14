# Instructions du projet Embarqué (PlatformIO · ESP32-C6 / ESP32-S3)

## Environnement & Cibles Matérielles
- **Outil de build :** PlatformIO (`platformio.ini`).
- **Cibles :** Arduino Nano C6 (`esp32c6`) et ESP32-S3 (`esp32s3`).
- **Structure :** `src/` pour le code applicatif, `include/pins.h` pour le brochage, `include/config.h` pour les flags de compilation.
- **Compatibilité croisée :** Isoler les différences matérielles via `#if CONFIG_IDF_TARGET_ESP32C6` et `#if CONFIG_IDF_TARGET_ESP32S3` (ex. radio IEEE 802.15.4 pour Zigbee/Thread présente uniquement sur C6 ; PSRAM et USB OTG natifs sur S3).

## Commandes PlatformIO (Windows)
- **Compiler toutes les cibles :** `pio run`
- **Compiler une cible précise :** `pio run -e esp32c6` (ou `-e esp32s3`)
- **Téléverser & Moniteur série :** `pio run -t upload && pio device monitor`

## Règles par Protocole & Périphérique
- **Brochage (`include/pins.h`) :** Aucun numéro de GPIO en dur dans `src/`. Centraliser toutes les broches (TX/RX, DE/RE, SPI, I2C).
- **Wi-Fi / Zigbee / Thread / Matter :**
  - Toujours vérifier la compatibilité radio de la cible avant d'inclure la pile réseau (pas de Zigbee/Thread natif sur ESP32-S3 sans coprocesseur).
  - Gérer les reconnexions de manière non bloquante (événements système ou machines à états), jamais avec des boucles `while` infinies sans timeout.
- **CAN Bus (TWAI) :** Utiliser le contrôleur matériel natif ESP32 (`driver/twai.h`). Toujours vérifier l'état du bus (`twai_get_status_info`) et prévoir une récupération sur `BUS_OFF`.
- **RS485 (UART) :** Contrôler la broche directionnelle `DE/RE` avec précision ; attendre la fin physique de transmission (`uart_wait_tx_done` ou `Serial.flush()`) avant de repasser en réception.
- **Écran (Optionnel) :** Encapsuler l'affichage derrière un flag `#ifdef USE_DISPLAY` (ou un pilote minimaliste). Le cœur métier, les bus et le réseau doivent fonctionner à 100 % même si l'écran est désactivé ou débranché.

## Mémoire & Temps Réel
- Éviter les allocations dynamiques dans `loop()` (`String`, `new`, `malloc`) ; utiliser des tampons statiques (`char[]`, `uint8_t[]`) et `snprintf`.
- Interdiction des `delay()` bloquants dans la boucle principale (hors séquences d'init courtes) ; utiliser `millis()` ou des tâches FreeRTOS légères uniquement si indispensable.
- Les interruptions (`IRAM_ATTR`) doivent se limiter à poser un drapeau `volatile` ou pousser dans une queue FreeRTOS.

## Discipline Ponytail (Code minimaliste)
- **Avant de coder :** Lis `platformio.ini`, `include/pins.h` et les fichiers existants pour éviter tout doublon ou conflit de broches/bibliothèques.
- **Échelle de décision (arrête-toi dès la première étape qui résout le besoin) :**
  1. Cette fonctionnalité ou abstraction est-elle explicitement demandée ? Ignore tout le reste.
  2. Une fonction existante dans `src/` le fait-elle déjà ? Réutilise-la.
  3. Le SDK natif (Arduino-ESP32 / ESP-IDF `driver/*`, `Preferences`, `WiFi`) le gère-t-il ? Utilise-le avant toute dépendance tierce.
  4. Une lib déjà déclarée dans `lib_deps` de `platformio.ini` suffit-elle ? N'ajoute jamais une bibliothèque pour un besoin simple (ex. trame Modbus/RS485 basique).
  5. Sinon, écris le code C/C++ le plus direct, plat et lisible possible.
- **Garde-fous non négociables :** Ne jamais supprimer la vérification des retours (`esp_err_t`), le watchdog, ni les timeouts sur les bus (CAN, RS485, I2C/SPI) et le réseau.
- **Fin de réponse :** Termine systématiquement par 1 ou 2 lignes précisant ce qui a été volontairement omis, non testé sur matériel réel, ou tout point d'attention électrique/brochage.
