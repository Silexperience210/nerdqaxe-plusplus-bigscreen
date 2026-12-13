# Fichiers sources modifiés

Ce dossier contient les fichiers modifiés par rapport à
[ESP-Miner-NerdQAxePlus v1.1.3](https://github.com/shufps/ESP-Miner-NerdQAxePlus).

| Fichier | Rôle |
|---|---|
| `displays/ui.cpp`, `displays/ui.h` | écrans de la pool et du chauffage, animations, bloc nombre et unité |
| `displays/displayDriver.cpp`, `displays/displayDriver.h` | états d'affichage, alternance, calage de la rotation sur le régime du ventilateur |
| `displays/themes.c` | inclusions des images du thème 480×320 |
| `tasks/pool_stats_task.cpp`, `tasks/pool_stats_task.h` | requêtes HTTPS vers la pool, anneau d'historique persistant |
| `config/partitions.csv` | table de 32 Mo : application 6 Mo, interface web 3 Mo |
| `changements-depuis-v1.1.3.patch` | diff unifié de l'ensemble |

## Images non incluses

Les fichiers `.c` d'images générés — fond, logo, symbole ₿, calques du ventilateur — sont
volumineux et liés au thème. Ils se régénèrent à partir des fichiers PNG sources.

Ils doivent être encodés en BGR et non en RVB, sans quoi l'orange est restitué en bleu. Le
convertisseur du projet d'origine produit du RVB : les canaux rouge et bleu doivent être inversés
à la génération.

## Voir aussi

- [`docs/COMPILER.md`](../docs/COMPILER.md) : compilation et points d'attention
- [`docs/DIFFERENCES.md`](../docs/DIFFERENCES.md) : détail des modifications techniques
