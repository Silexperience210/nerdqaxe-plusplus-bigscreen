# Ce qui diffère du firmware original

Référence : [ESP-Miner-NerdQAxePlus v1.1.3](https://github.com/shufps/ESP-Miner-NerdQAxePlus),
qui vise l'écran 320×170 du T-Display S3.

---

## 1. Affichage : 320×170 → 480×320

Le portage ne consiste pas à changer une constante de résolution. Le thème d'origine place
chaque élément par des coordonnées absolues, calibrées pour 320×170. Sur une dalle 480×320,
tout se retrouve tassé dans le tiers supérieur gauche.

Ce qui a été fait :

- **facteurs d'échelle** `scale_x(v) = v × 480/320` et `scale_y(v) = v × 320/170`, appliqués aux
  ~83 coordonnées du thème d'origine ;
- **polices adaptées** : les valeurs qui étaient en petit passent en `OpenSansBold24` sur la
  grande dalle ;
- **fond régénéré** en 480×320 (l'image d'origine est un 320×170 étiré, inutilisable) ;
- **mise en page repensée** pour les écrans nouveaux, avec des positions calculées, pas héritées.

> Piège : reprendre `ui.cpp` depuis l'amont (`git checkout`) efface les `scale_x()`/`scale_y()`
> et ramène silencieusement toutes les coordonnées à celles du 320×170.

---

## 2. Couleurs : la dalle attend du BGR

**C'est le piège le plus coûteux de ce portage.** Le pilote d'affichage envoie le tampon LVGL
à la dalle sans conversion :

```cpp
void DisplayDriver::lvglFlushCallback(...) {
    esp_lcd_panel_draw_bitmap(panelHandle, x1, y1, x2 + 1, y2 + 1, colorMap);  // tel quel
}
```

La dalle interprète les octets dans l'ordre BGR. Conséquences concrètes :

| Ce qu'on écrit | Ce qui s'affiche |
|---|---|
| orange `0xF7931A` | **bleu** |
| rouge `0xE74C3C` | bleu-violet |
| blanc `0xF2F3F5` | blanc (quasi identique) |
| gris `0x96A0AC` | gris (quasi identique) |

Le blanc et les gris neutres ne trahissent rien, ce qui rend l'erreur difficile à voir : **seules
les couleurs saturées la révèlent**. Un logo orange qui devient bleu, un graphique orange qui
devient bleu.

Traitement appliqué :

1. **images** générées en BGR (inversion des canaux à la conversion) ;
2. **couleurs du code** passées par une fonction d'échange :

```cpp
static inline lv_color_t teinte(uint32_t rvb) {
    return lv_color_hex(((rvb & 0xFF) << 16) | (rvb & 0xFF00) | ((rvb >> 16) & 0xFF));
}
```

À vérifier dans les octets, pas à l'œil : l'orange doit apparaître en `0x1C, 0x9E` et jamais
en `0xF4, 0x83`.

---

## 3. Logo de la pool : trois calques, pas une image qui tourne

Le firmware d'origine affiche son propre logo, statique. Remplacer par une image animée est un
piège : si l'on fait tourner l'image entière, **les flammes et le cadre du ventilateur tournent
aussi**, ce qui n'a aucun sens physique et se voit immédiatement.

Le logo est donc découpé par **rayons autour du moyeu** :

| Zone | Contenu | Comportement |
|---|---|---|
| `r < 24 px` | moyeu et son ₿ | **fixe** (le ₿ est une image séparée, posée par-dessus) |
| `24 < r < 46 px` | pales | **tourne** |
| `r > 46 px` | cadre, pattes de fixation, flammes | **fixe**, avec un scintillement d'opacité |

Détails qui comptent :

- le **centre du moyeu se mesure sur le disque central**, pas sur la boîte englobante des pixels
  clairs : une bbox happe les flammes et décale tout d'une vingtaine de pixels ;
- la **rotation est calée sur le régime réel** du ventilateur (2 000 tr/min → 7 s/tour,
  4 000 → 2 s), pas sur un rythme arbitraire ;
- le ₿ **ne doit pas tourner** : un symbole en rotation devient illisible. Il pulse lentement.

Contrôle avant flash : composer les trois calques à 0°, 25° et 60° et vérifier que le cadre
reste droit aux trois angles.

---

## 4. Tuile de pool — écran entièrement nouveau

Le firmware d'origine n'affiche pas les statistiques de la pool : il faut ouvrir l'interface web.

Ce nouvel écran interroge **directement** l'API de la pool en HTTPS, depuis la machine
elle-même — aucune dépendance à un autre appareil allumé.

```
https://chauffagistes-pool.fr:3000/api/stats/<adresse>   → statistiques de l'adresse
https://chauffagistes-pool.fr:3000/api/pool              → état de la pool entière
```

> L'adresse doit être envoyée **sans le nom de worker** : avec, l'API répond
> « Adresse introuvable ». L'adresse seule fonctionne.

### Données affichées

| Élément | Source | Remarque |
|---|---|---|
| total du parc | `hashrate1m` | c'est **votre** total, toutes vos machines — pas la pool entière |
| graphique en barres | `1m, 5m, 1hr, 1d, 7d` | cinq agrégats réels, pas une série inventée |
| courbe d'évolution | anneau local | 120 mesures d'une minute, **persistées en NVS** |
| record | `bestshare` | |
| cette machine | `workers[].hashrate1m` | comparé au hashrate local : l'écart = rejets non comptés |
| temps avant un bloc | calcul | depuis `networkDifficulty` lue sur la machine |
| luck de la pool | calcul | `runtime / temps attendu` ; blocs déduits du meilleur share |

### Le calcul qui compte en solo

En solo, il n'y a pas de paiement au prorata : seule la probabilité de toucher un bloc a un sens.
Les « sats par jour » n'ont aucune signification ici.

```
blocs/jour attendus = hashrate_H/s × 86400 / (difficulté_réseau × 2³²)
temps moyen         = 1 / blocs/jour
probabilité sur 1 an = 1 − e^(−365/temps moyen)
```

Exemple réellement mesuré, à 289 TH/s et une difficulté réseau de 1,347 × 10¹⁴ :
**23 165 jours, soit 63,5 ans, pour 1,56 % de chance sur un an.**
Le format bascule automatiquement en jours si la valeur descend sous 900 jours.

### Luck de la pool sans historique de blocs

L'API ne publie pas la liste des blocs trouvés. Mais elle publie le **meilleur share** de la
pool. Si ce meilleur share est inférieur à la difficulté réseau, la pool n'a **jamais** trouvé
de bloc — c'est une preuve arithmétique, pas une supposition. Sa luck en cours vaut alors
`runtime / temps attendu`, et elle s'affiche en pourcentage.

### Détails d'interface

- **nombre et unité dans un seul bloc de texte** (`lv_spangroup`) : deux labels séparés se
  chevauchent dès que le total passe de trois à quatre chiffres ;
- **barre de fraîcheur** qui se vide entre deux requêtes : on sait quand la donnée va arriver ;
- **éclair vert** sur toute la tuile quand la difficulté cumulée progresse (share accepté) ;
- **voyant d'alerte** si un worker disparaît ou si la température dépasse 62 °C.

### Historique sans user la flash

Un anneau de 120 mesures vit en RAM, et n'est écrit en NVS qu'**une fois sur dix** :
144 écritures par jour au lieu de 1 440. La courbe survit aux redémarrages sans fatiguer la
mémoire.

---

## 5. Écran Chauffage — écran entièrement nouveau

Toute l'énergie électrique consommée par un mineur finit en chaleur. C'est l'identité de la pool.

- **puissance thermique** en watts, égale à la puissance électrique mesurée ;
- **kWh de chaleur par jour et par an** : `W × 24 / 1000`, puis × 365 ;
- **arc de température** : vert sous 52 °C, orange jusqu'à 62, rouge au-delà — la couleur prévient
  avant le chiffre ;
- **barre d'avancement de la pool vers un bloc**, avec le temps moyen par bloc.

---

## 6. Navigation

| Avant | Après |
|---|---|
| minage → réglages → BTC → stats globales → minage | minage → réglages → BTC → stats → **pool** → **chauffage** → minage |
| pas d'alternance | alternance automatique minage ↔ pool toutes les 12 s |
| total affiché d'un coup | le grand chiffre **s'incrémente** |

L'alternance ne piège jamais l'utilisateur : un appui sur un bouton ramène immédiatement au
minage.

---

## 7. Partitionnement

| Partition | Original | Ce fork |
|---|---|---|
| `nvs` | `0x9000`, 24 Ko | **identique** |
| `phy_init` | `0xf000`, 4 Ko | **identique** |
| `factory` (app) | `0x10000`, 4,5625 Mo | `0x10000`, **6 Mo** |
| `www` | `0x4a0000`, 2 Mo | `0x610000`, **3 Mo** |
| `ota_0` / `ota_1` | 4,5625 Mo | 6 Mo |
| `otadata` | `0xfc0000` | `0x1510000` |

L'interface web de la v1.1.3 ne tenait plus dans 2 Mo : elle débordait (`SpiffsFullError`).
D'où le passage à 3 Mo et, par conséquent, à une table de 32 Mo.

> **Marge à surveiller** : l'image de la partition web est générée exactement à la taille de la
> partition (3 Mo), c'est normal pour SPIFFS. Mais l'application occupe 73 % de ses 6 Mo : c'est
> là qu'il reste de la place. Si une future version de l'interface web dépasse 3 Mo, il faudra
> agrandir la partition et donc effacer puis reflasher entièrement.

**La zone `nvs` est à la même adresse dans les deux tables.** C'est ce qui permet au flash par
morceaux de conserver la configuration : wifi, pool, adresse de paiement, fréquence et tension
restent en place.

> En revanche, un flash **complet** (image d'usine à `0x0`) remplit les trous avec `0xFF` et
> écrase donc la `nvs`. La configuration est alors à refaire.

Ce changement de table impose un **premier flash par USB** : une mise à jour OTA ne peut pas
redessiner les partitions. Les mises à jour suivantes, si.

---

## 8. Ce qui n'a pas été touché

- le **cœur de minage** : fréquence, tension, gestion thermique, régulation du ventilateur,
  communication avec les ASIC ;
- la **couche réseau** : Stratum, SV2, fallback ;
- l'**interface web** : conservée à l'identique, y compris l'OTA ;
- la **configuration** : mêmes clés, même format.

Ce fork ne change que l'affichage et ajoute deux écrans de suivi.
