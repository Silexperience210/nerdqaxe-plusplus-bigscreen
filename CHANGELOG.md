# Journal des modifications

## 1.0.3 — l'adresse IP sort du bandeau où elle était coupée

L'IP était écrite dans le bandeau blanc du haut, qui ne fait que 77 px de large (229 → 306)
pour une adresse qui en occupe 83. Elle débordait donc à gauche, sous le logo de la pool, qui
la recouvrait en partie.

Trois emplacements ont été essayés, les deux premiers pour de mauvaises raisons :

| Emplacement | Pourquoi ça ne va pas |
|---|---|
| sous le logo (x 114, y 160) | le chronomètre occupe x 85 → 195 à y 152-168 : il mange l'IP |
| à gauche du chronomètre | l'IP et le chronomètre se collent, on lit « 192.168.1.170d 0h 21m 43s » |
| sur le bandeau du bas, près de BD | la place est prise par le *best difficulty* |
| **sous le bandeau d'icônes** | **la seule bande noire libre : x 208-306, y 30-46** |

L'IP est donc centrée à (256,5 ; 37,7), en gris clair `0xDEDADE` puisqu'elle s'écrit désormais
sur du noir. Logo, chronomètre et best difficulty restent tous lisibles.

| Point | Valeur |
|---|---|
| Bande libre | x 208-306, y 30-46 (99 px pour une IP de 83 px) |
| Position | `scale_x(11)`, `scale_y(-65)` — centre (256,5 ; 37,7) |
| Vérification | flashé et vu à l'écran |

## 1.0.2 — l'IP repasse sous le logo, et l'anneau ne plante plus au démarrage

Deux corrections.

**L'anneau d'historique plantait au démarrage.** La 1.0.1 avait déplacé l'écriture NVS dans
une tâche à pile statique, mais pas sa **lecture** : `chargerHistorique()` fait `nvs_get_blob`,
et lire la flash désactive le cache exactement comme y écrire. Conséquence : `SYSTEM.RESET_PANIC`
environ 22 secondes après chaque démarrage, en boucle.

Le défaut n'était pas visible au premier démarrage — la clé `anneau` n'existe pas encore, donc
`nvs_get_blob` échouait sans lire la flash. Il n'apparaît qu'une fois un anneau enregistré
(10 mesures, soit 10 minutes de fonctionnement).

Lecture et écriture passent maintenant toutes deux par la tâche à pile statique ; la tâche de
la pool attend qu'elle ait fini de lire, avec un garde-fou de 2 secondes.

**L'adresse IP n'est plus recouverte.** Le logo de la pool, posé en (55, 12) sur 119×131 px,
cachait le début de l'IP affichée dans le bandeau du haut — ce bandeau ne fait que 77 px de
large (229 → 306) alors que l'adresse en occupe 83. L'IP passe sous le logo, dans la zone noire
libre, centrée sur son axe (x = 114) à 12 px du halo de flammes comme du bandeau du bas.

| Point | Valeur |
|---|---|
| Panique avant correction | 22 s après le démarrage, en boucle |
| Vérification | 14 minutes d'uptime, 111 mesures, aucune panique |
| Position de l'IP | x = 114 (axe du logo), y = 160, gris clair 0xDEDADE |

## 1.0.1 — correction d'un redémarrage toutes les 10 minutes

L'écriture de l'historique de la tuile de pool provoquait un plantage du microcontrôleur
environ 640 secondes après chaque démarrage : la machine redémarrait en boucle, ce qui se
manifestait par des déconnexions intermittentes.

Cause : la tâche qui interroge la pool tourne sur une pile en PSRAM, et l'enregistrement de
l'historique écrivait en NVS depuis cette tâche. L'écriture en flash désactive le cache
mémoire, or une pile en PSRAM n'est accessible qu'à travers ce cache — le processeur perdait
l'accès à sa propre pile. L'assertion du firmware le dit mot pour mot :

```
spi_flash_disable_interrupts_caches_and_other_cpu cache_utils.c:152
    (esp_task_stack_is_sane_cache_disabled())
```

Correction : l'écriture NVS est déléguée à une tâche dédiée, dont la pile est statique et
donc située en RAM interne. C'est la règle que le firmware d'origine documente déjà dans
`nvs_config.cpp` pour sa propre configuration.

| Point | Valeur |
|---|---|
| Période observée avant correction | 633 à 646 s, systématique |
| Pile de la tâche d'écriture | 4 096 octets, statique (RAM interne) |
| Vérification | 18 minutes de fonctionnement continu, 17 mesures enregistrées, aucune panique |

Remerciements à ceux qui ont signalé le symptôme.

## 1.0.0

Base : ESP-Miner-NerdQAxePlus v1.1.3, avec portage de l'affichage en 480×320.

### Affichage

- Thème recalculé pour la dalle 3,5" 480×320 : coordonnées, tailles et polices.
- Table de partitions portée à 32 Mo : application 6 Mo, interface web 3 Mo.
- Encodage BGR appliqué aux images et aux couleurs du code ; le pilote transmet le tampon sans
  conversion.

### Logo de la pool

- Substitution du logo d'origine sur l'écran de minage.
- Composition en trois calques : bâti et flammes fixes, pales rotatives, symbole ₿ fixe.
- Vitesse de rotation proportionnelle au régime du ventilateur.
- Scintillement d'opacité sur le calque fixe.

### Tuile de pool

- Total de l'adresse et cinq fenêtres temporelles.
- Graphique en barres du profil.
- Courbe d'évolution sur 2 heures, historique persistant en NVS.
- Record de difficulté ; hashrate de la machine vu par la pool et mesuré localement.
- Délai avant un bloc et probabilité annuelle, calculés depuis la difficulté réseau.
- Luck de la pool et nombre de blocs, déduits du meilleur share.
- Barre de fraîcheur, confirmation visuelle à chaque share accepté, alertes worker et température.
- Nombre et unité regroupés dans un `lv_spangroup`.

### Écran Chauffage

- Puissance thermique, chaleur journalière et annuelle.
- Arc de température à seuils colorés.
- Avancement de la pool vers un bloc.

### Navigation

- Alternance automatique entre l'écran de minage et la tuile de pool, toutes les 12 secondes.
- Cycle de boutons étendu : Minage → Réglages → BTC → Stats → Pool → Chauffage.
- Progression animée du total affiché.

### Installation

- Page d'écriture navigateur fondée sur Web Serial.
- Scripts pour Linux, macOS et Windows.
- Configuration préservée : la partition `nvs` n'est pas écrite.
