# Ma progression

**En cours :** étape 1
**Prochaine action :** ouvrir Claude Code et écrire « On commence la première séance. »

Maquettes : https://claude.ai/artifact/No1LERjQ7jmPgHgo74sCjV

Une étape est finie quand la ligne **Réussi quand** est vraie sur l'appareil. Ensuite : cocher, faire un commit, passer à la suivante.

## Bloc 1 : prendre ses marques

### Étape 1 : modifier l'écran de démarrage

- [x] Ma branche Git est créée
- [x] Je sais expliquer `selectScreen`, `setFontColor` et `drawCentreString`
- [ ] Mon texte s'affiche au démarrage
- [ ] **Réussi quand :** mon prénom est sur l'écran que j'avais prévu

### Étape 2 : enquêter sur deux bugs existants

- [ ] Les boucles de `WeatherDataModel.cpp` : j'ai trouvé la cause
- [ ] Les jours en français : j'ai trouvé la cause
- [ ] **Réussi quand :** j'ai expliqué les deux causes avant de corriger

## Bloc 2 : l'accueil

### Étape 3 : un widget d'accueil statique

- [ ] J'ai lu `Widget.h` et je sais dire à quoi sert chaque méthode
- [ ] Mon widget compile
- [ ] Il apparaît sur l'appareil
- [ ] **Réussi quand :** 5 textes s'affichent, un par écran

### Étape 4 : la date et l'heure réelles

- [ ] La date s'affiche
- [ ] L'heure s'affiche
- [ ] L'écran n'est redessiné que si quelque chose change
- [ ] **Réussi quand :** l'heure change sans clignotement

### Étape 5 : les états et le verrouillage sans Wi-Fi

- [ ] L'état du Wi-Fi s'affiche
- [ ] L'état du service des temps d'attente s'affiche
- [ ] La mention « Powered by Queue-Times.com » est visible
- [ ] **Réussi quand :** aucun bouton ne fait quitter l'accueil sans Wi-Fi

### Étape 6 : les boutons et le maintien de 5 secondes

- [ ] OK change d'écran, gauche et droite agissent dans l'écran
- [ ] Un maintien de 5 s est détecté
- [ ] Relâcher avant la fin annule
- [ ] **Réussi quand :** la progression s'affiche pendant l'appui

## Bloc 3 : les temps d'attente

### Étape 7 : l'écran, avec de fausses données

- [ ] Une attraction s'affiche avec son attente
- [ ] La liste est triée par ordre alphabétique
- [ ] Une attraction fermée affiche « Fermé »
- [ ] **Réussi quand :** la liste reboucle correctement dans les deux sens

### Étape 8 : le mode boucle

- [ ] L'attraction change toutes les 10 s
- [ ] Les boutons répondent toujours
- [ ] **Réussi quand :** un appui remet bien le minuteur à zéro

### Étape 9 : les vraies données

- [ ] Je reçois la réponse de Queue-Times
- [ ] Je lis les deux listes d'attractions qu'elle contient
- [ ] Je surveille la mémoire libre
- [ ] **Réussi quand :** les valeurs sont vraies et la mémoire reste stable après 1 h

### Étape 10 : les pannes

- [ ] Le service ne répond pas : l'écran le dit
- [ ] Les données sont anciennes : l'heure du relevé le montre
- [ ] **Réussi quand :** couper le Wi-Fi en route ne plante pas l'appareil

## Bloc 4 : enrichir

### Étape 11 : le top 5

- [ ] Ma liste de coasters est choisie
- [ ] Les attractions fermées sont exclues
- [ ] Moins de 5 résultats : l'écran reste propre
- [ ] **Réussi quand :** le classement correspond au site de Queue-Times

### Étape 12 : la météo du parc

- [ ] La température s'affiche
- [ ] La ville s'affiche
- [ ] Mes illustrations sont intégrées
- [ ] **Réussi quand :** chaque type de temps montre la bonne illustration

### Étape 13 : le graphe de la journée

- [ ] Un relevé est enregistré toutes les 5 minutes
- [ ] La courbe tient dans l'écran
- [ ] Une période sans relevé est en pointillé
- [ ] **Réussi quand :** la courbe correspond aux relevés du moniteur série

## Bloc 5 : les paramètres

### Étape 14 : l'écran de paramètres

- [ ] Je peux changer le parc, le coaster et la boucle
- [ ] « Modifier » ramène au parc sans perdre mes choix
- [ ] **Réussi quand :** « Annuler » ne change vraiment rien

### Étape 15 : le défilement accéléré

- [ ] Maintenir un bouton fait défiler la liste
- [ ] La grande initiale s'affiche à pleine vitesse
- [ ] La liste reboucle aux extrémités
- [ ] **Réussi quand :** aller de A à Z prend 6 à 8 s, sans saccade ni dépassement

### Étape 16 : garder les réglages

- [ ] Mes réglages sont enregistrés
- [ ] Le tout premier démarrage a des valeurs par défaut
- [ ] **Réussi quand :** ils survivent à une coupure de courant

## Bloc 6 : le train

### Étape 17 : un seul circuit

- [ ] La voie s'affiche sur les cinq orbes
- [ ] Un wagon se déplace le long de la voie
- [ ] Le train entier passe d'un orbe à l'autre
- [ ] Il ne laisse aucune trace derrière lui
- [ ] **Réussi quand :** la traversée est fluide et les boutons réagissent pendant l'animation

### Étape 18 : les six circuits

- [ ] Les circuits s'enchaînent au hasard
- [ ] Gauche et droite changent de circuit
- [ ] **Réussi quand :** j'ajoute un septième circuit sans toucher au code d'animation

## Notions

| Notion | Vue à l'étape | Solide ou fragile |
| ------ | ------------- | ----------------- |
|        |               |                   |

## Journal

| Date | Étape | Ce que j'ai compris | Ce qui m'a bloquée |
| ---- | ----- | ------------------- | ------------------ |
|      |       |                     |                    |
