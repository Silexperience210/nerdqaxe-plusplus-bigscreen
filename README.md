![NerdQAxe++ Big Screen](docs/ecrans/banniere.png)

# NerdQAxe++ Big Screen

[![Licence](https://img.shields.io/badge/licence-GPL--3.0-f7931a)](LICENSE)
[![Base](https://img.shields.io/badge/base-ESP--Miner%20v1.1.3-f7931a)](https://github.com/shufps/ESP-Miner-NerdQAxePlus)
[![Flash](https://img.shields.io/badge/flash-navigateur-2ecc71)](https://silexperience210.github.io/nerdqaxe-plusplus-bigscreen/flash/)
[![Écran](https://img.shields.io/badge/écran-3%2C5%22%20480×320-96a0ac)](#compatibilité)

Firmware pour le NerdQAxe++ équipé de la dalle 3,5" en 480×320, incluant une interface de
suivi destinée au minage solo sur [chauffagistes-pool.fr](https://chauffagistes-pool.fr).

Il est dérivé d'[ESP-Miner-NerdQAxePlus v1.1.3](https://github.com/shufps/ESP-Miner-NerdQAxePlus),
conçu pour l'écran 320×170 du T-Display S3. Sur une dalle 480×320, le thème d'origine produit une
image décalée et tronquée. Ce dépôt fournit un thème recalculé pour cette résolution et deux
écrans de suivi supplémentaires. Le cœur de minage, la couche réseau et l'interface web sont
inchangés.

## Aperçu

Captures de rendu à la résolution native (480×320). Ces images sont des reconstitutions de la
mise en page et des données du firmware, et non des photographies.

| Tuile de pool | Écran Chauffage |
|---|---|
| ![Tuile de pool](docs/ecrans/1-tuile-pool.png) | ![Écran Chauffage](docs/ecrans/2-ecran-chauffage.png) |

Écran de minage. Le logo de la pool remplace celui du firmware :

![Écran de minage](docs/ecrans/3-ecran-minage.png)

## Contenu

### Affichage 480×320

Le thème d'origine positionne chaque élément par des coordonnées absolues calibrées pour
320×170. Le portage applique un facteur d'échelle aux coordonnées (`scale_x = v × 480/320`,
`scale_y = v × 320/170`), adapte les tailles de police et régénère l'image de fond à la
résolution cible.

### Encodage des couleurs

Le pilote d'affichage transmet le tampon LVGL à la dalle sans conversion. Cette dalle interprète
les octets dans l'ordre BGR : une couleur définie en `0xF7931A` s'affiche en bleu. Le firmware
applique donc un échange des canaux rouge et bleu à deux niveaux :

| Niveau | Traitement |
|---|---|
| Images | conversion BGR à la génération |
| Couleurs du code | passage par une fonction d'échange des canaux |

Les gris neutres ne permettent pas de détecter l'erreur, l'échange y étant imperceptible. Seules
les couleurs saturées la révèlent.

<!-- -->

### Logo de la pool

Le logo affiché sur l'écran de minage est composé de trois calques indépendants. Un ventilateur
comporte un bâti fixe et des pales rotatives : l'animation reproduit cette séparation.

| Zone (rayon depuis le moyeu) | Élément | Animation |
|---|---|---|
| `r < 24 px` | moyeu et symbole ₿ | aucune |
| `24 ≤ r < 46 px` | pales | rotation continue |
| `r ≥ 46 px` | bâti, fixations, flammes | scintillement d'opacité |

La vitesse de rotation est dérivée du régime réel du ventilateur, relevé par
`POWER_MANAGEMENT_MODULE.getFanRPM()` : 2 000 tr/min correspondent à 7 s par tour, 4 000 tr/min
à 2 s. Le symbole ₿ est une image distincte superposée au moyeu, maintenue fixe.

### Tuile de pool

Cet écran interroge directement l'API de la pool en HTTPS. La machine assure elle-même les
requêtes ; aucun service externe n'est requis.

| Donnée | Source | Remarque |
|---|---|---|
| Total de l'adresse | `hashrate1m` | cumul de toutes les machines de l'adresse |
| Profil | `hashrate1m/5m/1hr/1d/7d` | cinq fenêtres, graphique en barres |
| Évolution | anneau local de 120 mesures | persistance en NVS toutes les 10 mesures |
| Record | `bestshare` | |
| Machine locale | `workers[].hashrate1m` | comparé au hashrate mesuré localement |
| Délai avant un bloc | calcul | voir ci-dessous |
| Luck de la pool | calcul | voir ci-dessous |

Le délai moyen avant un bloc et la probabilité annuelle sont calculés à partir de la difficulté
réseau lue sur la machine (`STRATUM_MANAGER->getNetworkDifficulty()`), sans valeur codée en dur.
En minage solo, la rémunération n'est pas proportionnelle : cette probabilité est l'indicateur
pertinent, et non un revenu estimé.

L'API ne publie pas l'historique des blocs trouvés par la pool. La luck est donc déduite de son
temps de fonctionnement rapporté au délai théorique, et le nombre de blocs trouvés se déduit de la
comparaison entre son meilleur share et la difficulté réseau.

L'anneau d'historique réside en RAM et n'est écrit en NVS qu'une mesure sur dix, soit 144 écritures
par jour au lieu de 1 440.

### Écran Chauffage

La totalité de la puissance électrique consommée par un mineur est dissipée en chaleur.

| Donnée | Calcul |
|---|---|
| Puissance thermique | `getPower()`, en watts |
| Chaleur journalière | `W × 24 / 1000`, en kWh |
| Chaleur annuelle | journalière × 365 |
| Température | arc coloré selon le seuil (vert < 52 °C, orange < 62 °C, rouge au-delà) |
| Avancement vers un bloc | temps de fonctionnement de la pool / délai théorique |

### Navigation

| Élément | Comportement |
|---|---|
| Cycle des boutons | Minage → Réglages → BTC → Stats → Pool → Chauffage |
| Alternance automatique | minage ↔ pool toutes les 12 s |
| Sortie | toute pression sur un bouton ramène au minage |

### Partitionnement

L'interface web de la v1.1.3 ne tient pas dans la partition de 2 Mo d'origine. La table est portée
à 32 Mo.

| Partition | D'origine | Ce fork |
|---|---|---|
| `nvs` | `0x9000`, 24 Ko | identique |
| `phy_init` | `0xf000`, 4 Ko | identique |
| `factory` | `0x10000`, 4,5625 Mo | `0x10000`, 6 Mo |
| `www` | `0x4a0000`, 2 Mo | `0x610000`, 3 Mo |
| `otadata` | `0xfc0000` | `0x1510000` |

Ce changement impose un premier flash par USB : une mise à jour OTA ne peut pas redéfinir les
partitions. Les mises à jour ultérieures peuvent être effectuées en OTA.

## Installation

### Configuration préservée

La partition `nvs` occupe l'offset `0x9000` dans la table d'origine comme dans celle de ce fork.
La procédure d'installation écrit chaque partition séparément et n'accède pas à cette zone : les
paramètres WiFi, de pool, d'adresse de paiement, de fréquence et de tension sont conservés. Aucune
reconfiguration n'est nécessaire.

L'image d'usine fournie en release écrit depuis l'offset `0x0`, recouvre la zone de configuration
et efface donc ces paramètres. Elle est destinée aux installations à réinitialiser.

### Méthode 1 : navigateur

Page : **https://silexperience210.github.io/nerdqaxe-plusplus-bigscreen/flash/**

1. Connecter la carte en USB-C.
2. Ouvrir la page avec Chrome, Edge ou Opera (Firefox et Safari ne prennent pas en charge
   l'API Web Serial).
3. Sélectionner le port série, puis lancer l'écriture.

Aucune installation logicielle n'est requise.

### Méthode 2 : script

```bash
./tools/flasher.sh              # Linux, macOS
.\tools\flasher.ps1             # Windows PowerShell
```

Le script identifie le port disponible, vérifie la présence d'un ESP32-S3, affiche son adresse MAC
et procède à l'écriture.

### Méthode 3 : ligne de commande

```bash
pip install esptool

esptool.py --chip esp32s3 --baud 460800 \
  0x0       firmware/depart-0x0-bootloader.bin \
  0x8000    firmware/depart-0x8000-partitions.bin \
  0x10000   firmware/depart-0x10000-application.bin \
  0x610000  firmware/depart-0x610000-interface-web.bin \
  0x1510000 firmware/depart-0x1510000-ota.bin
```

Réinitialisation complète, configuration incluse :

```bash
esptool.py --chip esp32s3 --baud 460800 write_flash 0x0 \
  firmware/esp-miner-factory-NerdQAxe++-480x320.bin
```

### Port série non détecté

| Situation | Action |
|---|---|
| Le port n'apparaît pas | maintenir le bouton BOOT lors du branchement |
| Linux, accès refusé | `sudo usermod -aG dialout $USER`, puis reconnexion |
| Windows | installer le pilote CP210x ou CH34x |
| Port occupé | fermer tout terminal utilisant `/dev/ttyACM0` |

## Vérification

```bash
curl http://<ip-du-mineur>/api/system/info | grep -o '"display":"[^"]*"'
# attendu : "display":"480x320"
```

## Compatibilité

| Élément | Valeur |
|---|---|
| Carte | NerdQAxe++ (ESP32-S3, 4 × BM1370) |
| Écran | 3,5" 480×320, contrôleur ST7262, interface parallèle |
| Mémoire flash | 32 Mo |
| Base | ESP-Miner-NerdQAxePlus v1.1.3 |
| Interface web | conservée, OTA inclus |

Ce firmware n'est pas compatible avec l'écran d'origine 320×170 : les coordonnées et les polices
sont calculées pour la dalle 3,5".

## Configuration de l'API

La tuile interroge `https://chauffagistes-pool.fr:3000/api/stats/<adresse>`.

L'adresse utilisée est celle du paramètre *Stratum User*, sans le suffixe de worker. L'API rejette
la forme complète et renvoie `Adresse introuvable`.

Le total affiché correspond à l'adresse, soit l'ensemble des machines associées, et non à la pool
dans son ensemble.

## Compilation

Les fichiers modifiés sont fournis dans [`source/`](source/) ; la procédure et les points
d'attention figurent dans [`docs/COMPILER.md`](docs/COMPILER.md).

```bash
idf.py set-target esp32s3
idf.py -D BOARD=NERDQAXEPLUS2 -D BIGSCREEN=1 build
```

Le détail des modifications techniques est documenté dans
[`docs/DIFFERENCES.md`](docs/DIFFERENCES.md).

## Crédits

- [shufps](https://github.com/shufps/ESP-Miner-NerdQAxePlus) et les contributeurs d'ESP-Miner,
  pour le firmware d'origine.
- [Les Chauffagistes](https://chauffagistes-pool.fr), pour la pool et son API.

## Licence

GPL-3.0, conformément au firmware d'origine.
