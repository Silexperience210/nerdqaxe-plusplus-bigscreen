# Modifications techniques

Référence : [ESP-Miner-NerdQAxePlus v1.1.3](https://github.com/shufps/ESP-Miner-NerdQAxePlus),
conçu pour l'écran 320×170 du T-Display S3.

## 1. Résolution d'affichage

Le thème d'origine place chaque élément par des coordonnées absolues calibrées pour 320×170.
Sur une dalle 480×320, l'ensemble se trouve concentré dans le tiers supérieur gauche.

| Modification | Détail |
|---|---|
| Facteurs d'échelle | `scale_x(v) = v × 480/320`, `scale_y(v) = v × 320/170`, appliqués aux ~83 coordonnées du thème |
| Polices | tailles adaptées à la dalle, les valeurs passant en `OpenSansBold24` |
| Fond | régénéré en 480×320 ; l'image d'origine, étirée depuis 320×170, n'est pas exploitable |
| Mise en page | recalculée pour les écrans ajoutés, sans réutilisation des coordonnées d'origine |

Point d'attention : reprendre `ui.cpp` depuis l'amont (`git checkout`) supprime les appels
`scale_x()` et `scale_y()`, ce qui ramène toutes les coordonnées à celles du 320×170.

## 2. Ordre des canaux couleur

Le pilote transmet le tampon LVGL à la dalle sans conversion :

```cpp
void DisplayDriver::lvglFlushCallback(...) {
    esp_lcd_panel_draw_bitmap(panelHandle, x1, y1, x2 + 1, y2 + 1, colorMap);
}
```

La dalle interprète les octets dans l'ordre BGR. Une couleur saturée est donc restituée avec les
canaux rouge et bleu inversés.

| Valeur écrite | Rendu observé |
|---|---|
| orange `0xF7931A` | bleu |
| rouge `0xE74C3C` | bleu-violet |
| blanc `0xF2F3F5` | blanc, écart imperceptible |
| gris `0x96A0AC` | gris, écart imperceptible |

Les gris neutres ne permettent pas de détecter l'anomalie. Seules les couleurs saturées la
révèlent.

Traitement appliqué sur deux niveaux :

1. images générées en BGR, par inversion des canaux à la conversion ;
2. couleurs du code passées par une fonction d'échange :

```cpp
static inline lv_color_t teinte(uint32_t rvb) {
    return lv_color_hex(((rvb & 0xFF) << 16) | (rvb & 0xFF00) | ((rvb >> 16) & 0xFF));
}
```

Contrôle : dans les octets générés, l'orange doit apparaître en `0x1C, 0x9E` et non en `0xF4, 0x83`.

## 3. Logo de la pool

Le logo est composé de trois calques indépendants. Un ventilateur comporte un bâti fixe et des
pales rotatives ; l'animation reproduit cette séparation. Une rotation appliquée à l'image entière
entraînerait le bâti et les flammes.

La découpe est définie par la distance au centre du moyeu :

| Zone | Élément | Animation |
|---|---|---|
| `r < 24 px` | moyeu | aucune |
| `24 ≤ r < 46 px` | pales | rotation continue |
| `r ≥ 46 px` | bâti, fixations, flammes | scintillement d'opacité |

| Paramètre | Valeur |
|---|---|
| Centre du moyeu | `(76, 92)` dans l'image source 153×168 |
| Pivot de rotation | `(59, 72)` à l'échelle finale 119×131 |
| Position des calques | `(55, 12)` |
| Vitesse de rotation | dérivée de `getFanRPM()` : 2 000 tr/min → 7 s/tour, 4 000 tr/min → 2 s |
| Symbole ₿ | image fixe 35×35, superposée en `(97, 67)` |

La rotation est **volontairement ralentie** : un ventilateur à 2 000 tr/min fait 33 tours par
seconde (0,03 s par tour), un rythme que l'œil ne peut pas suivre sur une dalle — l'animation
suit le régime, elle n'en reproduit pas la vitesse. La valeur affichée sur un site ou dans une
documentation doit dire « ralentie », pas « à la vitesse réelle ».

Le centre du moyeu se mesure sur le disque central et non sur la boîte englobante des pixels
clairs : celle-ci inclut les flammes et décale la découpe d'environ 19 px.

Contrôle avant écriture : composer les trois calques à 0°, 25° et 60°, et vérifier que le bâti
reste aligné aux trois angles.

## 4. Tuile de pool

Le firmware d'origine n'affiche pas les statistiques de la pool. La tuile interroge l'API en
HTTPS depuis la machine elle-même.

| Requête | Contenu |
|---|---|
| `https://chauffagistes-pool.fr:3000/api/stats/<adresse>` | statistiques de l'adresse |
| `https://chauffagistes-pool.fr:3000/api/pool` | état de la pool |

L'adresse est transmise sans suffixe de worker ; la forme complète renvoie
`Adresse introuvable`.

### Données affichées

| Élément | Source | Remarque |
|---|---|---|
| Total de l'adresse | `hashrate1m` | cumul des machines de l'adresse, non de la pool |
| Profil | `hashrate1m/5m/1hr/1d/7d` | cinq agrégats, graphique en barres |
| Évolution | anneau local | 120 mesures d'une minute, persistées en NVS |
| Record | `bestshare` | |
| Machine locale | `workers[].hashrate1m` | comparé au hashrate local ; l'écart indique les rejets non comptabilisés |
| Délai avant un bloc | calcul | à partir de `networkDifficulty` |
| Luck de la pool | calcul | `runtime / délai théorique` |

### Calcul en minage solo

En minage solo, la rémunération n'est pas proportionnelle : la probabilité de trouver un bloc
constitue le seul indicateur pertinent.

```
blocs/jour attendus  = hashrate_H/s × 86400 / (difficulté_réseau × 2³²)
délai moyen          = 1 / blocs/jour
probabilité sur 1 an = 1 − e^(−365 / délai moyen)
```

Exemple relevé à 289 TH/s pour une difficulté réseau de 1,347 × 10¹⁴ : 23 165 jours, soit 63,5 ans,
pour une probabilité de 1,56 % sur un an. Le format d'affichage bascule en jours sous 900 jours.

### Luck sans historique de blocs

L'API ne publie pas la liste des blocs trouvés. Elle publie le meilleur share de la pool : si
celui-ci est inférieur à la difficulté réseau, aucun bloc n'a été trouvé. La luck en cours
correspond alors au temps de fonctionnement rapporté au délai théorique.

### Éléments d'interface

| Élément | Fonction |
|---|---|
| `lv_spangroup` | nombre et unité dans un même bloc de texte ; deux labels distincts se chevauchent dès que le total change de largeur |
| Barre de fraîcheur | se vide entre deux requêtes et indique l'échéance du prochain rafraîchissement |
| Voile vert | confirmation visuelle à chaque share accepté |
| Voyant d'alerte | affiché si un worker disparaît ou si la température dépasse 62 °C |

### Persistance de l'historique

L'anneau de 120 mesures réside en RAM et n'est écrit en NVS qu'une mesure sur dix, soit
144 écritures par jour au lieu de 1 440. La courbe est conservée au redémarrage.

**L'écriture NVS se fait dans une tâche dédiée, à pile en RAM interne.** La tâche qui interroge
la pool tourne sur une pile en PSRAM (`xTaskCreatePSRAM`). Or `nvs_commit()` écrit en flash,
ce qui désactive le cache — et une pile en PSRAM n'est accessible qu'à travers ce cache. Écrire
en NVS depuis cette tâche fait donc perdre au processeur l'accès à sa propre pile :

```
assert failed: spi_flash_disable_interrupts_caches_and_other_cpu cache_utils.c:152
    (esp_task_stack_is_sane_cache_disabled())
```

Symptôme : `SYSTEM.RESET_PANIC` puis redémarrage, systématiquement 640 s après le démarrage
(10 mesures × 60 s). C'est la règle que `nvs_config.cpp` énonce déjà pour la configuration du
firmware : l'écriture NVS doit partir d'une tâche créée avec `xTaskCreate()`, jamais avec
`xTaskCreatePSRAM()`.

| Élément | Valeur |
|---|---|
| Tâche d'écriture | « pool nvs », créée par `xTaskCreateStatic` |
| Pile | 4 096 octets, tableau statique (BSS) donc en RAM interne |
| Synchronisation | `EventGroup`, la tâche de la pool ne fait que lever un drapeau |

Deux pièges à connaître : sur Xtensa, `StackType_t` fait **1 octet**, donc la taille d'un
tableau `StackType_t[]` est directement en octets (une pile de 768 y fait 768 octets, pas
3 072 — et `nvs_open` la déborde : `Stack canary watchpoint triggered`) ; et `xTaskCreate`
peut placer sa pile en PSRAM selon la configuration de l'allocateur, d'où le recours à une
pile statique.

## 5. Écran Chauffage

| Donnée | Calcul |
|---|---|
| Puissance thermique | `getPower()`, en watts ; la totalité de la puissance électrique est dissipée en chaleur |
| Chaleur journalière | `W × 24 / 1000`, en kWh |
| Chaleur annuelle | valeur journalière × 365 |
| Température | arc coloré : vert sous 52 °C, orange jusqu'à 62 °C, rouge au-delà |
| Avancement vers un bloc | temps de fonctionnement de la pool / délai théorique |

## 6. Navigation

| Élément | Comportement |
|---|---|
| Cycle des boutons | Minage → Réglages → BTC → Stats → Pool → Chauffage |
| Alternance automatique | minage ↔ pool toutes les 12 s |
| Sortie | toute pression sur un bouton ramène au minage |
| Affichage du total | progression animée au lieu d'un changement instantané |

## 7. Partitionnement

| Partition | D'origine | Ce fork |
|---|---|---|
| `nvs` | `0x9000`, 24 Ko | identique |
| `phy_init` | `0xf000`, 4 Ko | identique |
| `factory` | `0x10000`, 4,5625 Mo | `0x10000`, 6 Mo |
| `www` | `0x4a0000`, 2 Mo | `0x610000`, 3 Mo |
| `ota_0` / `ota_1` | 4,5625 Mo | 6 Mo |
| `otadata` | `0xfc0000` | `0x1510000` |

L'interface web de la v1.1.3 excède la partition de 2 Mo d'origine (`SpiffsFullError`), d'où le
passage à 3 Mo et, par conséquent, à une table de 32 Mo.

La partition `nvs` occupe le même offset dans les deux tables, ce qui permet à une écriture par
morceaux de conserver la configuration.

Une écriture complète depuis `0x0` recouvre cette zone et efface les paramètres.

Points de vigilance sur l'occupation :

| Partition | Occupation | Marge |
|---|---|---|
| Application | 4 595 616 / 6 291 456 octets (73 %) | 1,7 Mo |
| Interface web | 3 145 728 / 3 145 728 octets (100 %) | nulle |

L'image de la partition web est générée à la taille exacte de la partition, ce qui est le
comportement normal de SPIFFS. Une version ultérieure de l'interface dépassant 3 Mo imposerait
d'agrandir la partition et donc une réécriture complète.

Le changement de table impose un premier flash par USB : une mise à jour OTA ne peut pas
redéfinir les partitions. Les mises à jour ultérieures peuvent être effectuées en OTA.

## 8. Composants inchangés

| Composant | État |
|---|---|
| Cœur de minage | inchangé : fréquence, tension, régulation thermique, pilotage du ventilateur, communication ASIC |
| Couche réseau | inchangée : Stratum, SV2, bascule de secours |
| Interface web | inchangée, OTA compris |
| Format de configuration | inchangé : mêmes clés, même structure |

Ce fork ne modifie que l'affichage et ajoute deux écrans de suivi.
