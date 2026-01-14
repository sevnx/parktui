# ParkTui

Un jeu de gestion de parking, avec affichage en mode texte dans le terminal.

## Prérequis

Afin de pouvoir compiler et lancer le jeu, vous aurez besoin des outils suivants :

- **GCC** avec support du standard C11
- **Make**
- **ncursesw** (ncurses avec support des caractères larges)
- Une **police UTF-8** dans votre terminal pour un affichage correct des caractères spéciaux

### Installation des dépendances

Sur Debian/Ubuntu :

```bash
sudo apt install build-essential libncursesw5-dev
```

Sur Arch Linux :

```bash
sudo pacman -S base-devel ncurses
```

## Configuration

Le projet peut être configuré via les variables d'environnement suivantes [docs/flags.md](docs/flags.md).

Vous pouvez pouvez également modifier la configuration par défaut dans le fichier [resources/config/default.cfg](resources/config/default.cfg), notamment pour modifier le dossier des cartes, ou le nombre d'images par seconde du jeu.

## Lancement

Le jeu peut être lancé avec la commande suivante :

```bash
make run
```
