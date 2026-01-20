# Capteur de Température Zigbee ESP32-C6

Capteur de température autonome sur batterie utilisant un ESP32-C6, un capteur DS18B20 et le protocole Zigbee. Optimisé pour une consommation énergétique minimale grâce au mode deep sleep.

## 📋 Caractéristiques

- **Mesure de température** via capteur DS18B20 (OneWire)
- **Communication Zigbee** (End Device) compatible avec Home Assistant, Zigbee2MQTT, etc.
- **Mode économie d'énergie** : deep sleep entre les mesures (réveil toutes les 60 secondes)
- **Alimentation batterie** : LiPo 4.2V → 3.3V
- **Factory reset** via bouton physique
- **Timeout réseau** : 64 minutes (optimisé pour les capteurs batterie)

## 🔧 Matériel Requis

### Composants

| Composant | Référence |
|-----------|-----------|
| Microcontrôleur | ESP32-C6 (avec Zigbee natif) |
| Capteur température | DS18B20 (OneWire) |
| Batterie | LiPo 1S (4.2V max) |
| Bouton | Bouton poussoir (Factory Reset) |
| Résistance pull-up | 4.7kΩ (pour ligne OneWire) |

### Branchements
```
ESP32-C6          DS18B20
─────────────────────────
GPIO 4    ────►   DATA (+ résistance 4.7kΩ vers GPIO 5)
GPIO 5    ────►   VCC (alimentation contrôlée)
GND       ────►   GND

GPIO 9    ────►   Bouton (autre pôle → GND)
3V3       ────►   Batterie LiPo 4.2V
```

## ⚡ Modifications Matérielles

### Suppression LED d'Alimentation
**La diode rouge (LED power) a été supprimée à la pince** pour réduire la consommation en mode veille et prolonger l'autonomie de la batterie.

### Alimentation
L'ESP32-C6 est alimenté directement sur le rail **3V3** par une batterie LiPo de 4.2V. Assurez-vous que votre carte supporte cette tension sur cette broche.

## 📦 Dépendances

### Bibliothèques Arduino

Installez via le gestionnaire de bibliothèques Arduino :

- **Zigbee** (incluse dans le package ESP32)
- **OneWireNg** (pour le DS18B20)

### Configuration Arduino IDE

1. Installer le support ESP32 : 
   - URL du gestionnaire de cartes : `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. Sélectionner la carte : **ESP32C6 Dev Module**
3. Activer le support Zigbee dans les options de compilation

## 🚀 Installation

1. Cloner ce dépôt :
```bash
git clone https://github.com/votre-repo/zigbee-temp-sensor.git
```

2. Ouvrir `Zigbee_Temp_Hum_Sensor_Sleepy.ino` dans Arduino IDE

3. Configurer les paramètres si nécessaire :
```cpp
#define PIN_DS18B20_DATA 4        // Pin DATA du DS18B20
#define PIN_DS18B20_POWER 5       // Pin VCC du DS18B20
#define BUTTON_PIN 9              // Pin du bouton reset
#define SLEEP_DURATION_SEC 60     // Durée entre mesures (secondes)
#define USE_LOGGING false         // Activer les logs série (désactiver en prod)
```

4. Téléverser sur l'ESP32-C6

## 🔌 Appairage Zigbee

1. Alimenter le capteur
2. Mettre votre coordinateur Zigbee en mode appairage
3. Le capteur apparaît comme **"ESP32-C6 - BatterySensor"**
4. La température est reportée automatiquement toutes les 60 secondes

### Factory Reset

Pour réinitialiser le capteur :
1. Maintenir le **bouton (GPIO 9)** enfoncé
2. Attendre **3 secondes**
3. Le capteur se réinitialise et efface les paramètres Zigbee

## 📊 Fonctionnement

### Cycle de Mesure

1. **Réveil** du deep sleep
2. **Alimentation** du DS18B20 (GPIO 5 → HIGH)
3. **Conversion température** en mode asynchrone
4. **Initialisation Zigbee** (pendant la conversion)
5. **Connexion** au réseau (timeout 5 secondes)
6. **Lecture** et **envoi** de la température
7. **Deep sleep** pour 60 secondes

### Gestion d'Énergie

- **DS18B20 alimenté uniquement pendant la mesure** (GPIO 5)
- **Deep sleep** entre les mesures
- **LED power supprimée** pour éviter la consommation permanente
- **Timeout Zigbee** : 64 minutes (ESP_ZB_ED_AGING_TIMEOUT_64MIN)

## 🐛 Debugging

Pour activer les logs série (USB) :

```cpp
#define USE_LOGGING true  // Passer à true
```

Messages de debug affichés (115200 bauds) :
- Réveil du deep sleep
- État alimentation DS18B20
- Initialisation Zigbee
- Connexion réseau
- Valeur température mesurée

## 📝 Configuration Avancée

### Modifier l'Intervalle de Mesure

```cpp
#define SLEEP_DURATION_SEC 300  // Mesure toutes les 5 minutes
```

### Ajuster le Timeout Zigbee

```cpp
zigbeeConfig.nwk_cfg.zed_cfg.ed_timeout = ESP_ZB_ED_AGING_TIMEOUT_256MIN;
```

Options disponibles : 8MIN, 16MIN, 32MIN, 64MIN, 128MIN, 256MIN

## 🔋 Autonomie Estimée

Avec une batterie LiPo **500mAh** :
- Consommation deep sleep : ~20µA
- Consommation mesure + envoi : ~50mA pendant ~2s
- **Autonomie théorique** : 3-6 mois (selon qualité du réseau Zigbee)

## 📄 Licence

Ce projet est sous licence MIT. Vous êtes libre de l'utiliser et de le modifier.

## 🤝 Contribution

Les contributions sont les bienvenues ! N'hésitez pas à ouvrir une issue ou une pull request.

## 👤 Auteur

Neutrino85 - https://github.com/neutrino85/
