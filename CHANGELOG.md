# Journal des changements

## 1.0.0 — premier jet public

Base : ESP-Miner-NerdQAxePlus **v1.1.3** (shufps) + portage 480×320.

### Écran

- Portage complet du thème 320×170 vers la dalle **3,5" 480×320** : positions, tailles et
  polices recalculées.
- Table de partitions **32 Mo** : application 6 Mo, interface web 3 Mo.
- **Encodage BGR** de toutes les images *et* de toutes les couleurs du code (le pilote de flush
  n'applique aucune conversion).

### Logo de la pool

- Remplace le logo du firmware sur l'écran de minage.
- Découpé en **trois calques** : flammes et cadre fixes, pales en rotation, ₿ fixe au moyeu.
- Rotation **proportionnelle au régime réel du ventilateur**.
- Scintillement léger des flammes, pulsation du ₿.

### Tuile de pool (nouvel écran)

- Total du parc, cinq fenêtres (1 min, 5 min, 1 h, 1 j, 7 j).
- Graphique en barres du profil.
- Courbe d'évolution sur 2 h, historique **persistant en NVS**.
- Record de difficulté, hashrate de la machine vu par la pool **et** en local.
- Temps avant un bloc et probabilité annuelle, calculés depuis la difficulté réseau réelle.
- Luck de la pool et blocs trouvés, déduits de son meilleur share.
- Barre de fraîcheur, éclair vert sur share accepté, alertes worker perdu / température.
- Nombre et unité dans un même bloc de texte : plus de décalage quand le total change de taille.

### Écran Chauffage (nouveau)

- Puissance thermique, kWh de chaleur par jour et par an.
- Arc de température vert / orange / rouge.
- Barre d'avancement de la pool vers un bloc.

### Navigation

- Alternance automatique minage ↔ pool toutes les 12 s.
- Cycle de boutons étendu : Minage → Réglages → BTC → Stats → Pool → Chauffage.
- Compteur du total qui s'incrémente au lieu de sauter.

### Flash

- Page navigateur (WebSerial) : aucun logiciel à installer.
- Scripts Linux/macOS et Windows.
- **Configuration préservée** : la zone `nvs` n'est pas écrite, le wifi et la pool restent en place.
