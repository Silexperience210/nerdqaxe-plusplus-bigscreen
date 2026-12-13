# Compiler le firmware

## Prérequis

- **ESP-IDF v5.3** (le firmware d'origine comme ce fork utilisent cette version)
- Python 3.8+
- Environ 12 Go d'espace libre pour l'image de build

```bash
git clone --recursive https://github.com/shufps/ESP-Miner-NerdQAxePlus.git
cd ESP-Miner-NerdQAxePlus
git checkout v1.1.3
```

## Appliquer les modifications de ce dépôt

Les fichiers complets modifiés sont dans [`source/`](../source/), et un diff unifié est fourni
dans [`source/changements-depuis-v1.1.3.patch`](../source/changements-depuis-v1.1.3.patch).

Le plus simple est de copier les fichiers :

```bash
cp source/displays/*  ../ESP-Miner-NerdQAxePlus/main/displays/
cp source/tasks/*     ../ESP-Miner-NerdQAxePlus/main/tasks/
cp source/config/partitions.csv ../ESP-Miner-NerdQAxePlus/
```

Ou d'appliquer le patch :

```bash
cd ESP-Miner-NerdQAxePlus
git apply ../nerdqaxe-bigscreen/source/changements-depuis-v1.1.3.patch
```

> Le fichier `partitions.csv` **doit** être remplacé : sans la table 32 Mo, l'application
> n'a pas la place de tenir avec l'interface web de 3 Mo.

## Build

```bash
idf.py set-target esp32s3
idf.py -D BOARD=NERDQAXEPLUS2 -D BIGSCREEN=1 build
```

`BIGSCREEN=1` active le thème 480×320. Sans ce drapeau, le firmware compile pour l'écran
320×170 d'origine.

## Flasher

```bash
idf.py -p /dev/ttyACM0 -b 460800 flash
```

Ou par morceaux, pour préserver la configuration :

```bash
esptool.py --chip esp32s3 -b 460800 -p /dev/ttyACM0 \
  0x0       build/bootloader/bootloader.bin \
  0x8000    build/partition_table/partition-table.bin \
  0x10000   build/esp-miner.bin \
  0x610000  build/www.bin \
  0x1510000 build/ota_data_initial.bin
```

## Pièges connus

| Piège | Conséquence |
|---|---|
| `lv_chart_set_div_line_count(obj, 1, ...)` | **panic `IntegerDivideByZero`** : LVGL calcule `h*i/(hdiv_cnt-1)`. Utiliser 0 ou ≥ 2. |
| Couleurs en RVB | L'orange s'affiche **bleu** : la dalle attend du BGR, images *et* couleurs de code. |
| `lv_img_set_zoom` sur plusieurs calques | Le zoom s'applique **autour du centre** en gardant la taille d'origine : les calques se désalignent. Redimensionner à la source. |
| Deux labels pour un nombre et son unité | L'unité est à une position fixe alors que la largeur du nombre varie : utiliser un `lv_spangroup`. |
| `git checkout` de `ui.cpp` depuis l'amont | Efface les appels `scale_x()`/`scale_y()` du fork : tout retombe aux coordonnées du 320×170. |
