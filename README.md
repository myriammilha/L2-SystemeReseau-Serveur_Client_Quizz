# Projet : Quizz de culture générale (Client / Serveur) - Système Réseau (Avril 2021)

Ce projet consiste en la réalisation d’un **jeu de quizz de culture générale** en architecture **client–serveur**, développé en C, dans le cadre de l’UE *Systèmes et Réseaux* (L2).

Le serveur est **multi-threadé** et peut gérer plusieurs clients simultanément.  
Le jeu inclut un système de **sauvegarde** et de **graceful shutdown** côté serveur.

---

## Principe du jeu

- Le client se connecte au serveur et choisit de commencer ou quitter.
- Le joueur entre un **nom d’utilisateur**, permettant la sauvegarde de la partie.
- Des questions de culture générale sont posées.
- Chaque bonne réponse augmente le score.
- À la fin du jeu, le score final est affiché.
- Le joueur peut quitter à tout moment en tapant **`q`** : la partie est alors sauvegardée.
- Lors d’une reconnexion, la partie peut être reprise.

Les réponses doivent être saisies en **lettres minuscules**, puis validées avec **Entrée**.

---

## Compilation

À la racine du projet :

```bash
make
```

Les exécutables générés sont :

* `server/server`
* `client/client`

---

## Exécution

### Méthode 1
#### Côté serveur

```bash
make run-server
```

#### Côté client (autre terminal)

```bash
make run-client
```

---

### Méthode 2
#### Côté serveur

```bash
./server/server <port>
```

Exemple :

```bash
./server/server 1234
```

Le serveur est **multi-threadé** et peut accepter jusqu’à **20 clients simultanément**.

#### Côté client (autre terminal)

```bash
./client/client <ip> <port>
```

Exemple :

```bash
./client/client 127.0.0.1 1234
```

---

## Arrêt du serveur (Graceful Shutdown)

* Un **Ctrl+C** côté serveur déclenche un **graceful shutdown**.
* Le serveur cesse d’accepter de nouvelles connexions.
* Les clients en cours sont notifiés et terminent proprement.
* Les données sont sauvegardées avant l’arrêt.

---

## Auteurs

* **GANGAT Bilal** – 11700037
* **SLIMANI Missipssa** – 11925027
* **MILHA Myriam** – 11705416