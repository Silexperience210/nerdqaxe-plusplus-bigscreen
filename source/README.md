# Code source des modifications

Ce dossier contient **uniquement les fichiers modifiés** par rapport à
[ESP-Miner-NerdQAxePlus v1.1.3](https://github.com/shufps/ESP-Miner-NerdQAxePlus).

| Fichier | Rôle |
|---|---|
| `displays/ui.cpp`, `displays/ui.h` | écrans de la pool et du chauffage, animations, bloc nombre+unité |
| `displays/displayDriver.cpp`, `.h` | états d'écran, alternance, calage de la rotation sur le RPM |
| `displays/themes.c` | includes des images du thème 480×320 |
| `tasks/pool_stats_task.cpp`, `.h` | interrogation HTTPS de la pool, anneau d'historique en NVS |
| `config/partitions.csv` | table 32 Mo (application 6 Mo, web 3 Mo) |
| `changements-depuis-v1.1.3.patch` | diff unifié de tout ce qui précède |

## Les images ne sont pas ici

Les fichiers `.c` d'images générés (fond, logo de la pool, ₿, calques du ventilateur) sont
volumineux et surtout **spécifiques au thème** : ils se régénèrent à partir des PNG sources.

Ils doivent être encodés en **BGR**, pas en RVB, sinon l'orange s'affiche bleu. Le convertisseur
du projet d'origine écrit du RVB : il faut inverser les canaux rouge et bleu à la génération.

## Voir aussi

- [`docs/COMPILER.md`](../docs/COMPILER.md) — compilation et pièges connus
- [`docs/DIFFERENCES.md`](../docs/DIFFERENCES.md) — le détail de ce qui change
