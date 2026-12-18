# enseash – TP de synthèse « Ensea in the Shell »

ENSEA, 2ᵉ année, Majeure Informatique.
FONGANG Bryan et DALMON Mathieu

Micro shell écrit en C. Il lance des commandes et affiche dans son prompt le code de retour (ou le signal) et le temps d'exécution de la commande précédente.

## Compilation et lancement

Il y a un fichier par question, de `q1_enseash.c` à `q7_enseash.c`. Chaque fichier reprend le précédent et ajoute la fonctionnalité de sa question.

```
gcc -Wall -Wextra -o enseash q7_enseash.c
./enseash
```

Exemple :

```
bienvenuee dans  le shell de bryan et mat
enseash % ls > filelist.txt
enseash [exit:0|1ms] % wc -l < filelist.txt
27
enseash [exit:0|4ms] % exit
Bye bye...
```

## Règles respectées

- Affichage avec `write` uniquement, pas de `printf`. `snprintf` sert seulement à construire le texte du prompt dans un tableau.
- Fonctions de chaînes `strn…` (`strnlen`, `strncmp`).
- Pas de `system`.
- Constantes nommées avec `#define`, pas de nombres magiques.
- Code et commentaires en anglais.

## Ce qui a été fait, question par question

### Q1 – Message d'accueil et prompt
Affichage du message d'accueil puis du prompt `enseash % ` avec `write`.
Fonction : `write_string`.

### Q2 – Boucle REPL : lire, exécuter, recommencer
- `read` lit la commande tapée. Le `'\n'` de la touche Entrée est remplacé par `'\0'`.
- `fork` crée un processus fils.
- Le fils se remplace par la commande avec `execlp`. Si la commande n'existe pas, il affiche `no command like this bro`.
- Le père attend la fin du fils avec `wait`, puis réaffiche le prompt.

Fonctions : `read_command`, `execute_command`.

### Q3 – Sortie avec `exit` ou `<ctrl>+d`
- `exit` est reconnu par le shell lui-même avec `strncmp` (commande interne).
- `<ctrl>+d` fait renvoyer 0 à `read` (fin de l'entrée).
- Dans les deux cas, le shell affiche `Bye bye...` et se termine.

Fonction : `is_exit_command`.

### Q4 – Code de retour ou signal dans le prompt
Le statut rempli par `wait` est décodé avec des macros :
- `WIFEXITED` / `WEXITSTATUS` pour une fin normale : `[exit:0]` ;
- `WIFSIGNALED` / `WTERMSIG` pour un processus tué par un signal : `[sign:9]`.

Fonction : `display_prompt`.

### Q5 – Temps d'exécution
`clock_gettime(CLOCK_MONOTONIC, …)` est appelée avant le `fork` puis après le `wait`. La différence est convertie en millisecondes : `[exit:0|10ms]`.
Fonction : `elapsed_ms`.

### Q6 – Commandes avec arguments
La ligne est découpée en mots avec `strtok` et rangée dans un tableau `args` terminé par `NULL`. Elle est lancée avec `execvp`, qui prend un tableau au lieu d'une liste fixe d'arguments.
Fonction : `split_command`.

### Q7 – Redirections `<` et `>`
- `find_redirections` repère `<` et `>`, garde le nom des fichiers et les retire des arguments.
- Dans le fils, avant `execvp`, `redirect` ouvre le fichier avec `open` et le met à la place de l'entrée standard (0) ou de la sortie standard (1) avec `dup2`.
- `>` crée ou vide le fichier (`O_CREAT | O_TRUNC`, droits `0644`).
- Les messages d'erreur partent sur la sortie d'erreur (`write_error`), pour ne pas finir dans le fichier.

Fonctions : `find_redirections`, `redirect`, `write_error`.



## Documentation utilisée

Pages de manuel Linux (man7.org). On peut aussi les lire dans un terminal avec `man <section> <nom>`, par exemple `man 2 fork`.

**Appels système**
- `read` : https://man7.org/linux/man-pages/man2/read.2.html
- `write` : https://man7.org/linux/man-pages/man2/write.2.html
- `fork` : https://man7.org/linux/man-pages/man2/fork.2.html
- `wait` et les macros `WIFEXITED`, `WEXITSTATUS`, `WIFSIGNALED`, `WTERMSIG` : https://man7.org/linux/man-pages/man2/wait.2.html
- `clock_gettime` : https://man7.org/linux/man-pages/man2/clock_gettime.2.html
- `open` et les options `O_RDONLY`, `O_WRONLY`, `O_CREAT`, `O_TRUNC` : https://man7.org/linux/man-pages/man2/open.2.html
- `close` : https://man7.org/linux/man-pages/man2/close.2.html
- `dup2` : https://man7.org/linux/man-pages/man2/dup.2.html

**Fonctions de la bibliothèque C**
- `execlp`, `execvp` : https://man7.org/linux/man-pages/man3/exec.3.html
- `exit` : https://man7.org/linux/man-pages/man3/exit.3.html
- `snprintf` : https://man7.org/linux/man-pages/man3/printf.3.html
- `strnlen` : https://man7.org/linux/man-pages/man3/strnlen.3.html
- `strncmp` : https://man7.org/linux/man-pages/man3/strncmp.3.html
- `strtok` : https://man7.org/linux/man-pages/man3/strtok.3.html

**Notions générales**
- Liste et numéros des signaux : https://man7.org/linux/man-pages/man7/signal.7.html
