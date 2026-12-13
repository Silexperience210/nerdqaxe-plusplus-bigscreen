# Compilation

## Prérequis

| Élément | Version |
|---|---|
| ESP-IDF | v5.3 |
| Python | 3.8 ou supérieur |
| Espace disque | 12 Go environ |

```bash
git clone --recursive https://github.com/shufps/ESP-Miner-NerdQAxePlus.git
cd ESP-Miner-NerdQAxePlus
git checkout v1.1.3
```

## Application des modifications

Les fichiers modifiés sont fournis dans [`source/`](../source/), avec un diff unifié dans
[`source/changements-depuis-v1.1.3.patch`](../source/changements-depuis-v1.1.3.patch).

Copie directe :

```bash
cp source/displays/*  ../ESP-Miner-NerdQAxePlus/main/displays/
cp source/tasks/*     ../ESP-Miner-NerdQAxePlus/main/tasks/
cp source/config/partitions.csv ../ESP-Miner-NerdQAxePlus/
```

Ou application du patch :

```bash
cd ESP-Miner-NerdQAxePlus
git apply ../nerdqaxe-bigscreen/source/changements-depuis-v1.1.3.patch
```

Le fichier `partitions.csv` doit être remplacé : sans la table de 32 Mo, l'application ne dispose
pas de l'espace nécessaire aux côtés de l'interface web de 3 Mo.

## Compilation

```bash
idf.py set-target esp32s3
idf.py -D BOARD=NERDQAXEPLUS2 -D BIGSCREEN=1 build
```

Le paramètre `BIGSCREEN=1` active le thème 480×320. Sans lui, la compilation cible l'écran
320×170 d'origine.

## Écriture

```bash
idf.py -p /dev/ttyACM0 -b 460800 flash
```

Ou par morceaux, afin de préserver la configuration :

```bash
esptool.py --chip esp32s3 -b 460800 -p /dev/ttyACM0 \
  0x0       build/bootloader/bootloader.bin \
  0x8000    build/partition_table/partition-table.bin \
  0x10000   build/esp-miner.bin \
  0x610000  build/www.bin \
  0x1510000 build/ota_data_initial.bin
```

## Points d'attention

| Cas | Conséquence |
|---|---|
| `lv_chart_set_div_line_count(obj, 1, ...)` | exception `IntegerDivideByZero` : LVGL évalue `h × i / (hdiv_cnt − 1)`. Utiliser 0 ou une valeur supérieure ou égale à 2. |
| Couleurs définies en RVB | restitution avec les canaux inversés : la dalle attend du BGR, pour les images comme pour les couleurs du code |
| `lv_img_set_zoom` sur des calques superposés | le zoom s'applique autour du centre en conservant la taille d'origine de l'objet, ce qui désaligne les calques. Redimensionner les images à la source. |
| Nombre et unité dans deux labels distincts | l'unité occupe une position fixe alors que la largeur du nombre varie. Utiliser un `lv_spangroup`. |
| `git checkout` de `ui.cpp` depuis l'amont | supprime les appels `scale_x()` et `scale_y()`, ce qui ramène les coordonnées à celles du 320×170 |
| `lv_anim_path_sine` | n'existe pas dans cette version de LVGL ; utiliser `lv_anim_path_ease_in_out` |
