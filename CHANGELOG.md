# Journal des modifications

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
