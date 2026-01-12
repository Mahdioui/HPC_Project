# Simulation de Propagation de Feu de Forêt (HPC)

Une simulation parallèle de feu de forêt utilisant **MPI** (Message Passing Interface) et **OpenMP** (Open Multi-Processing), avec une visualisation interactive en **Python**.

## 🚀 Vue d'Ensemble du Projet

Ce projet modélise la propagation d'un feu sur une grille 2D représentant une forêt. L'objectif est de simuler comment le feu se propage en fonction de la densité de la végétation et de l'intensité du feu, en utilisant la puissance du calcul haute performance (HPC).

### Fonctionnalités Clés
- **Parallélisme Hybride** : Utilise MPI pour distribuer le calcul sur plusieurs nœuds/processus et OpenMP pour accélérer le calcul au sein de chaque nœud.
- **Visualisation Interactive** : Un tableau de bord (Streamlit) pour ajuster les paramètres (densité, intensité) et visualiser le feu en temps réel.
- **Configuration Flexible** : Paramètres de simulation ajustables via fichiers de configuration.

---

## 💻 Pourquoi le HPC est-il Crucial pour la Prédiction des Feux ?

La modélisation des feux de forêt est un problème complexe qui nécessite des ressources de calcul massives, rendant le **HPC (High Performance Computing)** indispensable :

1.  **Vitesse de Prédiction (Temps Réel)** : Pour qu'une simulation soit utile aux pompiers, elle doit aller plus vite que le feu réel. Le HPC permet de calculer des heures de propagation en quelques secondes.
2.  **Grande Échelle et Résolution** : Simuler une forêt entière (des kilomètres carrés) avec une précision au mètre près nécessite des milliards de cellules. Seuls les supercalculateurs peuvent gérer cette quantité de mémoire et de calcul.
3.  **Modèles Physiques Complexes** : Le feu interagit avec le vent, l'humidité, la pente du terrain et la chaleur. Chaque cellule doit résoudre des équations complexes à chaque pas de temps.
4.  **Simulation d'Ensemble** : Le HPC permet de lancer des milliers de simulations simultanées avec des paramètres légèrement différents (vitesse du vent incertaine, etc.) pour donner une *probabilité* de propagation, ce qui est vital pour la prise de décision.

---

## 🔧 Détails Techniques HPC

### Stratégie de Parallélisation
Le projet utilise une approche de **Décomposition de Domaine** :

1.  **MPI (Inter-processus)** :
    - La grille globale est découpée en **bandes horizontales**.
    - Chaque processus MPI (Rank) est responsable de la mise à jour d'une bande.
    - **Cellules Fantômes (Halo)** : Chaque processus possède une ligne supplémentaire en haut et en bas pour stocker les données de ses voisins. Les frontières sont échangées à chaque étape via `MPI_Isend` / `MPI_Irecv` (communications non-bloquantes).

2.  **OpenMP (Intra-processus)** :
    - À l'intérieur de chaque processus, les boucles de mise à jour des cellules sont parallélisées avec des threads OpenMP (`#pragma omp parallel for`).
    - Cela permet d'utiliser tous les cœurs CPU disponibles sur une machine.

---

## 🛠️ Instructions d'Installation et d'Exécution

Ce projet est conçu pour fonctionner sous **Linux** (ou **WSL** sous Windows).

### Prérequis
- Compilateur GCC avec support OpenMP (`libomp-dev`)
- Bibliothèque MPI (`openmpi-bin`, `libopenmpi-dev`)
- Python 3 avec `streamlit`, `numpy`, `matplotlib`

### 1. Compilation (Via WSL)
Si vous êtes sous Windows, utilisez WSL pour compiler :

```bash
# Dans le dossier du projet
export OMPI_CC=gcc  # Fix pour certains environnements conda/wsl
make clean
make
```
Cela générera l'exécutable `fire_sim`.

### 2. Exécution de la Simulation

#### Option A : Tableau de Bord Interactif (Recommandé)
Assurez-vous d'avoir installé les dépendances Python (`pip install streamlit`).
Depuis Windows (PowerShell) :

```powershell
streamlit run dashboard.py
```
*Note : Le dashboard pilotera automatiquement la simulation via WSL.*

#### Option B : Ligne de Commande Manuelle
Pour lancer une simulation sans interface graphique :

```bash
# Lancer sur 4 processus
mpirun -np 4 ./fire_sim config/default.conf
```

#### Option C : Générer une Vidéo
Après une simulation manuelle, créez une animation MP4 :

```bash
python scripts/animate.py
```

---

## 📂 Structure du Projet

- `src/` : Code source C (MPI/OpenMP).
    - `main.c` : Point d'entrée et gestion de la configuration.
    - `grid.c` : Gestion de la mémoire de la grille.
    - `fire.c` : Logique de propagation du feu (cœur du calcul).
    - `mpi_utils.c` : Fonctions de communication MPI et E/S parallèles.
- `config/` : Fichiers de configuration (.conf).
- `scripts/` : Scripts Python pour l'analyse et la visualisation.
- `dashboard.py` : Interface utilisateur Streamlit.
