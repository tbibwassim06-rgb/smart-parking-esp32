# Smart Parking IoT (ESP32)

Système de parking intelligent (4 places) avec barrière automatique et affichage des places libres en temps réel.

## Matériel
- ESP32
- 2 capteurs ultrason HC-SR04 (entrée et sortie)
- 1 servomoteur SG90 (barrière)
- 2 LEDs (verte et rouge)
- Diviseurs de tension pour les broches ECHO

## Branchement

### Capteurs HC-SR04
| Broche HC-SR04 | Capteur entrée | Capteur sortie |
|---|---|---|
| VCC | VIN / 5V | VIN / 5V |
| GND | GND | GND |
| TRIG | GPIO 5 | GPIO 19 |
| ECHO (via diviseur de tension) | GPIO 18 | GPIO 23 |

### Servomoteur SG90
| Fil | Connexion |
|---|---|
| Rouge | 5V |
| Noir / marron | GND |
| Jaune / orange (signal) | GPIO 13 |

### LEDs
| LED | GPIO |
|---|---|
| Verte (places disponibles) | 25 |
| Rouge (parking complet) | 26 |

## Utilisation
1. Installer la bibliothèque ESP32Servo.
2. Mettre le nom et le mot de passe WiFi dans `smart_parking.ino`.
3. Téléverser le code et lire l'adresse IP dans le Serial Monitor.
4. Mettre cette IP dans `API_URL` dans `index.html`.
5. Ouvrir `index.html` sur un PC connecté au même réseau.
