![NerdQAxe++ Big Screen](docs/ecrans/banniere.png)

# NerdQAxe++ Big Screen — by Les Chauffagistes

[![Licence : GPL-3.0](https://img.shields.io/badge/licence-GPL--3.0-f7931a)](LICENSE)
[![Base : ESP-Miner v1.1.3](https://img.shields.io/badge/base-ESP--Miner%20v1.1.3-f7931a)](https://github.com/shufps/ESP-Miner-NerdQAxePlus)
[![Flash navigateur](https://img.shields.io/badge/flash-navigateur%2C%20sans%20installation-2ecc71)](https://silexperience210.github.io/nerdqaxe-plusplus-bigscreen/flash/)
[![Ecran](https://img.shields.io/badge/ecran-3%2C5%22%20480x320-96a0ac)](#1-lecran-passe-de-320170-a-480320)

Firmware pour le **NerdQAxe++ équipé de la dalle 3,5" en 480×320**, avec une interface
pensée pour le minage **solo** sur la pool [Les Chauffagistes](https://chauffagistes-pool.fr).

Le firmware d'origine (excellent, de [shufps](https://github.com/shufps/ESP-Miner-NerdQAxePlus))
est prévu pour l'écran 320×170 du T-Display S3. Beaucoup de NerdQAxe++ sont montés avec une
dalle 3,5" en 480×320 : l'image est alors décalée, tronquée, et la moitié des informations
tombe hors de l'écran. Ce dépôt corrige cela **et** ajoute une vraie interface de suivi.

## Aperçu

Les trois écrans, à leur résolution réelle (480×320). Ce sont des **rendus** fidèles, pas des
photographies : ils reproduisent la mise en page et les données exactes du firmware.

| Tuile de pool | Écran Chauffage |
|---|---|
| ![Tuile pool](docs/ecrans/1-tuile-pool.png) | ![Chauffage](docs/ecrans/2-ecran-chauffage.png) |

**Écran de minage** — le logo de la pool remplace celui du firmware. Le cadre et les flammes
sont fixes, seules les pales tournent, et le ₿ du moyeu reste immobile :

![Écran de minage](docs/ecrans/3-ecran-minage.png)

---

## Ce qui change par rapport au firmware officiel

### 1. L'écran passe de 320×170 à 480×320

Le portage ne se limite pas à changer une résolution : **toutes** les positions, tailles et
polices du thème ont été recalculées. Un facteur d'échelle (`scale_x`, `scale_y`) est appliqué
aux coordonnées du thème d'origine, les tailles de police sont adaptées, et le fond d'écran
est régénéré à la bonne dimension.

### 2. La dalle attend les couleurs en BGR

Point non documenté, et source de bugs tenaces : le pilote d'affichage envoie le tampon LVGL
à la dalle **sans conversion**. La dalle interprète les octets dans l'ordre inverse. Résultat :
l'orange `0xF7931A` s'affichait **bleu**, et le logo de la pool devenait violet.

Toutes les images sont donc encodées en BGR, **et** toutes les couleurs du code passent par une
fonction qui échange rouge et bleu. Si vous modifiez ce firmware, gardez cette règle : c'est le
piège numéro un de cette dalle.

### 3. Le logo de la pool, animé correctement

Le NerdQAxe++ affichait son propre logo sur l'écran de minage. Il est remplacé par le logo des
Chauffagistes — mais pas par une simple image tournante : le logo est **découpé en trois
calques**, parce qu'un ventilateur a un cadre fixe et des pales qui tournent.

- **les flammes et le cadre** (avec ses quatre pattes de fixation) restent **immobiles** ;
- **seules les pales** tournent, à une vitesse **proportionnelle au régime réel du ventilateur**
  (2 000 tr/min → 7 s par tour, 4 000 → 2 s) ;
- **le ₿ du moyeu** est posé par-dessus et reste fixe — un symbole qui pivote devient illisible ;
- les flammes scintillent légèrement, comme un vrai feu.

La découpe est faite par rayons autour du moyeu, mesuré sur votre image source :
`r < moyeu` fixe, `moyeu < r < pales` en rotation, `r > pales` fixe.

### 4. Une tuile de pool complète (nouvel écran)

Écran absent du firmware d'origine, alimenté par l'API de la pool sur HTTPS — **la machine
interroge elle-même la pool**, sans dépendre d'aucun autre appareil allumé.

- **total du parc** sur 1 minute, en gros, avec l'unité liée au nombre (le bloc ne se décale
  jamais, même si le total passe de 3 à 4 chiffres) ;
- **graphique en barres** des cinq fenêtres de la pool : 1 min, 5 min, 1 h, 1 j, 7 j ;
- **courbe d'évolution sur 2 heures**, alimentée par un anneau de 120 mesures sauvegardé en
  mémoire flash toutes les 10 minutes — la courbe **survit aux redémarrages** ;
- **record de difficulté** de l'adresse ;
- **cette machine** : hashrate vu par la pool *et* hashrate mesuré localement. L'écart révèle
  les rejets que le mineur ne compte pas ;
- **temps avant un bloc et probabilité annuelle**, calculés depuis la difficulté réseau réelle
  et le hashrate du parc. En solo, il n'y a pas de paiement au prorata : c'est la seule
  statistique qui compte ;
- **luck de la pool** : temps écoulé depuis son démarrage rapporté au temps qu'il lui faudrait
  en moyenne pour trouver un bloc. Le nombre de blocs trouvés se déduit de son meilleur share ;
- **barre de fraîcheur** qui se vide entre deux requêtes : on sait quand la donnée va se
  rafraîchir, au lieu de se demander si l'écran est figé ;
- **éclair vert** sur toute la tuile à chaque share accepté ;
- **voyant d'alerte** si un worker disparaît ou si la température monte.

### 5. Un écran Chauffage (nouveau)

L'idée qui donne son nom à la pool : **un mineur ne perd rien, toute son électricité finit en
chaleur**.

- puissance thermique en watts (égale à la puissance électrique) ;
- **kWh de chaleur par jour et par an** ;
- **arc de température** qui passe du vert à l'orange puis au rouge ;
- **barre d'avancement de la pool vers un bloc**, avec le temps moyen par bloc.

### 6. Navigation et confort

- **alternance automatique** entre l'écran de minage et la tuile de pool toutes les 12 secondes ;
- **cycle de boutons étendu** : Minage → Réglages → BTC → Stats globales → Pool → Chauffage ;
- le grand chiffre **s'incrémente** au lieu de sauter d'un coup ;
- le compteur d'uptime reste dégagé : le logo s'arrête au-dessus.

### 7. Partitionnement 32 Mo

L'application disposait de très peu de marge sur la table d'origine. Le fork passe à une table
**32 Mo** : application 6 Mo (au lieu de 4,5), interface web 3 Mo (au lieu de 2).

> **Conséquence importante** : ce changement de table impose un **premier flash par USB**. Une
> mise à jour OTA ne peut pas redessiner les partitions. Les mises à jour suivantes, elles,
> peuvent se faire en OTA.

---

## Flasher votre NerdQAxe++

### Ce qui est préservé

La zone de configuration (`nvs`, à l'offset `0x9000`) est **à la même adresse dans la table
d'origine et dans celle de ce fork**. Le flash proposé ici écrit chaque partition séparément et
**n'écrit pas cette zone** : votre **WiFi, votre pool, votre adresse de paiement, votre fréquence
et votre tension sont conservés**. Vous n'avez rien à reconfigurer.

Si vous préférez repartir de zéro, une image d'usine complète est fournie — elle efface tout,
configuration comprise.

### Méthode 1 — depuis le navigateur (aucun logiciel à installer)

1. Branchez le NerdQAxe++ en USB-C à votre ordinateur.
2. Ouvrez **`flash/index.html`** (ou la page GitHub Pages du dépôt) dans **Chrome, Edge ou
   Opera** — Firefox et Safari ne supportent pas encore le port série.
3. Cliquez sur **Connecter**, choisissez le port série de la carte.
4. Cliquez sur **Flasher**. La progression s'affiche.

Le navigateur télécharge les fichiers depuis le dépôt, puis les écrit aux bons offsets.

### Méthode 2 — script

```bash
# Linux / macOS
./tools/flasher.sh

# Windows (PowerShell, en administrateur)
.\\tools\\flasher.ps1
```

Le script détecte le port, vérifie qu'il s'agit bien d'un ESP32-S3, affiche le MAC, puis flashe.

### Méthode 3 — manuelle

```bash
pip install esptool
esptool.py --chip esp32s3 --baud 460800 \\
  0x0       firmware/depart-0x0-bootloader.bin \\
  0x8000    firmware/depart-0x8000-partitions.bin \\
  0x10000   firmware/depart-0x10000-application.bin \\
  0x610000  firmware/depart-0x610000-interface-web.bin \\
  0x1510000 firmware/depart-0x1510000-ota.bin
```

Ou, pour un effacement complet (perte de la configuration) :

```bash
esptool.py --chip esp32s3 --baud 460800 write_flash 0x0 firmware/esp-miner-factory-NerdQAxe++-480x320.bin
```

### Si le port n'apparaît pas

Maintenez le bouton **BOOT** du NerdQAxe++ enfoncé au moment de brancher l'USB. Le port
apparaît alors en mode téléchargement.

Sous Linux, ajoutez votre utilisateur au groupe `dialout` :

```bash
sudo usermod -aG dialout $USER   # puis déconnectez-vous et reconnectez-vous
```

---

## Vérifier que le flash a réussi

L'écran affiche le logo des Chauffagistes avec le ventilateur qui tourne. L'interface web du
mineur reste accessible à l'adresse affichée sur l'écran ou dans votre box.

```bash
curl http://<ip-du-mineur>/api/system/info | grep -o '"display":"[^"]*"'
# doit répondre "display":"480x320"
```

---

## Configuration de l'API de la pool

La tuile interroge `https://chauffagistes-pool.fr:3000/api/stats/<votre-adresse>`.
L'adresse utilisée est celle que vous avez configurée comme *Stratum User*, **sans le nom de
worker** après le point (l'API refuse la forme avec worker : elle répond « Adresse introuvable »).

Le total affiché est celui de **votre adresse** — c'est-à-dire l'ensemble de vos machines —
et non celui de la pool entière.

---

## Compatibilité

| Élément | Valeur |
|---|---|
| Carte | NerdQAxe++ (ESP32-S3, 4 × BM1370) |
| Écran | 3,5" 480×320 (contrôleur ST7262 / parallèle) |
| Flash | 32 Mo |
| Base | ESP-Miner-NerdQAxePlus **v1.1.3** |
| Interface web | conservée, y compris l'OTA |

Ce firmware **ne fonctionne pas** sur un NerdQAxe++ équipé de l'écran d'origine 320×170 : le
thème et les positions sont calculés pour la dalle 3,5".

---

## Compiler soi-même

Les fichiers modifiés sont dans [`source/`](source/) et les instructions dans
[`docs/COMPILER.md`](docs/COMPILER.md).

```bash
idf.py set-target esp32s3
idf.py -D BOARD=NERDQAXEPLUS2 -D BIGSCREEN=1 build
```

---

## Remerciements

- **[shufps](https://github.com/shufps/ESP-Miner-NerdQAxePlus)** et tous les contributeurs de
  ESP-Miner : ce dépôt n'est qu'un portage d'affichage et une surcouche de suivi.
- **Les Chauffagistes** pour la pool et pour l'API ouverte.

## Licence

GPL-3.0, comme le firmware d'origine.
