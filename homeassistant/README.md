# Home Assistant — ComfoSense-Touch

*([English version below](#english))*

---

## Français

Ce dossier contient les fichiers prêts à l'emploi pour intégrer la VMC **Zehnder ComfoAir Q** dans Home Assistant (en complément de l'auto-discovery MQTT du firmware).

### Prérequis : compiler et flasher le firmware (PlatformIO)
1. **`src/secrets.h` est optionnel** : s'il est absent, la compilation utilise automatiquement les valeurs par défaut de `src/secrets_template.h` (`WIFI_SSID = "*****"`). Vous pouvez soit copier `src/secrets_template.h` vers `src/secrets.h` pour pré-remplir vos identifiants, **soit compiler directement sans `secrets.h`** :
   - Au 1er démarrage, le boîtier ouvre le point d'accès **`ComfoSense-Setup`** (mot de passe `comfoair123`) pour saisir le Wi-Fi et le MQTT (sauvegardés en NVS).
   - Une fois connecté, le **serveur web / OTA intégré** (`http://<ip-du-boitier>/`, identifiants par défaut `admin` / `comfoair`) permet de modifier à tout moment la configuration **MQTT** (IP sans `http://`, port, utilisateur, mot de passe), les broches CAN, le mode Listen-Only, et de consulter les journaux série en direct.
2. Compilez et téléversez la cible adaptée :
   ```bash
   # M5Stack NanoC6 (ESP32-C6, pont CAN <-> MQTT + Matter)
   pio run -e nanoc6 -t upload

   # M5Stack NanoC6 sans Matter
   pio run -e nanoc6_nomatter -t upload

   # Waveshare ESP32-S3 Touch LCD / RS485-CAN
   pio run -e esp32s3 -t upload

   # Moniteur série (remplacer nanoc6 par votre cible si besoin)
   pio device monitor -e nanoc6 -b 115200
   ```
   *(Sur Windows, si PlatformIO est déplacé sur un autre lecteur via jonction, définissez `PLATFORMIO_CORE_DIR` vers ce dossier avant de lancer `pio`.)*

### Contenu
- `comfoair-dashboard-strategy.js` : tableau de bord **multilingue automatique** (`fr`, `en`, `nl`, `de`, `es`, `it` — détecte la langue de votre interface Home Assistant).
- `comfoair_dashboard.yaml` : tableau de bord statique en français (vue 2 colonnes).
- `pause_temporaire.yaml` : logique de **pause temporaire de N heures** (identique à l'écran S3) avec reprise automatique du mode précédent (`auto` ou vitesse manuelle `1/2/3`).
- `vacances_absences.yaml` : gestion **Vacances & Week-ends** (*Absent le prochain week-end* vendredi 18h → dimanche heure réglable, et plage *Début / Fin* entre deux dates/heures).

### 1. Installer la pause temporaire (`pause_temporaire.yaml`)
Deux possibilités au choix :
- **Via Package Home Assistant (recommandé)** :
  1. Copiez `pause_temporaire.yaml` dans `/config/packages/comfoair_pause.yaml`.
  2. Vérifiez que `configuration.yaml` contient :
     ```yaml
     homeassistant:
       packages: !include_dir_named packages
     ```
  3. Redémarrez Home Assistant (ou rechargez YAML).
- **Via l'interface graphique** : créez manuellement les 3 entrées (`input_number.vmc_duree_pause`, `input_text.vmc_etat_avant_pause`, `timer.vmc_pause_timer`), le script `vmc_pause_temporaire` et l'automatisation `vmc_reprise_fin_de_pause` en reprenant le contenu de `pause_temporaire.yaml`.

### 2. Installer le tableau de bord

#### Option A — Version multilangue automatique (recommandée)
1. Copiez `comfoair-dashboard-strategy.js` dans `/config/www/comfoair-dashboard-strategy.js`.
2. Dans Home Assistant : **Paramètres → Tableaux de bord → ⋮ (en haut à droite) → Ressources → Ajouter une ressource** :
   - **URL** : `/local/comfoair-dashboard-strategy.js`
   - **Type** : `Module JavaScript`
3. Créez un nouveau tableau de bord (**Paramètres → Tableaux de bord → Ajouter**), ouvrez-le → icône crayon (**Modifier**) → **⋮ → Éditeur YAML**, puis collez :
   ```yaml
   strategy:
     type: custom:comfoair-dashboard
   views: []
   ```
4. Enregistrez et rechargez la page (`Ctrl+F5`).

#### Option B — Version YAML statique (français uniquement)
1. Créez un nouveau tableau de bord → **Modifier → ⋮ → Éditeur YAML**.
2. Collez le contenu de `comfoair_dashboard.yaml` et enregistrez.

### Utilisation de la pause temporaire
1. Réglez **Durée pause** (`1` à `12 h`).
2. Cliquez sur **Pause / Reprendre** : la VMC passe à vitesse `0` et le compte à rebours **Reprise dans** s'affiche.
3. À la fin du minuteur (ou si vous recliquez sur **Pause / Reprendre** avant la fin), le mode précédent (`auto` ou vitesse manuelle) est automatiquement restauré.

---

<a id="english"></a>
## English

This folder contains ready-to-use files for integrating your **Zehnder ComfoAir Q** MVHR into Home Assistant (alongside the firmware's MQTT Discovery).

### Prerequisites: Build & Flash the Firmware (PlatformIO)
1. **`src/secrets.h` is optional**: if absent, the build automatically falls back to `src/secrets_template.h` (`WIFI_SSID = "*****"`). You can either copy `src/secrets_template.h` to `src/secrets.h` to pre-fill credentials, **or build directly without `secrets.h`**:
   - On first boot, the device opens the **`ComfoSense-Setup`** Wi-Fi portal (password `comfoair123`) to enter your Wi-Fi and MQTT settings (stored in NVS).
   - Once connected, the **built-in Web / OTA server** (`http://<device-ip>/`, default login `admin` / `comfoair`) lets you update **MQTT** settings (broker IP without `http://`, port, user, password), CAN GPIO pins, Listen-Only mode, and view live serial logs at any time.
2. Build and upload the matching target:
   ```bash
   # M5Stack NanoC6 (ESP32-C6, CAN <-> MQTT + Matter bridge)
   pio run -e nanoc6 -t upload

   # M5Stack NanoC6 without Matter
   pio run -e nanoc6_nomatter -t upload

   # Waveshare ESP32-S3 Touch LCD / RS485-CAN
   pio run -e esp32s3 -t upload

   # Serial monitor (replace nanoc6 with your target if needed)
   pio device monitor -e nanoc6 -b 115200
   ```

### Files
- `comfoair-dashboard-strategy.js`: **auto-detecting multilingual** dashboard (`fr`, `en`, `nl`, `de`, `es`, `it` — automatically matches your Home Assistant UI language).
- `comfoair_dashboard.yaml`: static French 2-column dashboard YAML.
- `pause_temporaire.yaml`: **N-hour temporary pause** logic (same as the S3 touch screen) that automatically restores the previous mode (`auto` or manual speed `1/2/3`) when finished.
- `vacances_absences.yaml`: **Holidays & Weekends** scheduling (*Away next weekend* Friday 18:00 → Sunday configurable return time, plus custom start/end date-time range).

### 1. Install the temporary pause (`pause_temporaire.yaml`)
Choose either method:
- **As a Home Assistant Package (recommended)**:
  1. Copy `pause_temporaire.yaml` to `/config/packages/comfoair_pause.yaml`.
  2. Ensure `configuration.yaml` includes:
     ```yaml
     homeassistant:
       packages: !include_dir_named packages
     ```
  3. Restart Home Assistant (or reload YAML configuration).
- **Via the UI**: manually create the 3 helpers (`input_number.vmc_duree_pause`, `input_text.vmc_etat_avant_pause`, `timer.vmc_pause_timer`), the `vmc_pause_temporaire` script, and the `vmc_reprise_fin_de_pause` automation using the definitions in `pause_temporaire.yaml`.

### 2. Install the dashboard

#### Option A — Auto-detecting multilingual version (recommended)
1. Copy `comfoair-dashboard-strategy.js` to `/config/www/comfoair-dashboard-strategy.js`.
2. In Home Assistant: **Settings → Dashboards → ⋮ (top right) → Resources → Add Resource**:
   - **URL**: `/local/comfoair-dashboard-strategy.js`
   - **Resource type**: `JavaScript Module`
3. Create a new dashboard (**Settings → Dashboards → Add Dashboard**), open it → pencil icon (**Edit**) → **⋮ → Raw configuration editor**, and paste:
   ```yaml
   strategy:
     type: custom:comfoair-dashboard
   views: []
   ```
4. Save and hard-refresh the browser (`Ctrl+F5`).

#### Option B — Static YAML version (French)
1. Create a new dashboard → **Edit → ⋮ → Raw configuration editor**.
2. Paste the contents of `comfoair_dashboard.yaml` and save.

### Using Temporary Pause
1. Set **Pause duration** (`1` to `12 h`).
2. Tap **Pause / Resume**: the MVHR switches to speed `0` and a live **Resumes in** countdown appears.
3. When the timer expires (or if you tap **Pause / Resume** again early), the previous mode (`auto` or manual speed) is automatically restored.
