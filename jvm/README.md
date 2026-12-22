# jvm : runtime Java minimal en C

État : **prototype PC**. Il contient un parseur de `.class` et un interpréteur minimal, testés sur PC avec le JDK 21 local. Rien n'a été compilé pour la PS4, et rien n'est prêt à être installé sur une console.

## Build et tests (PC)

```bash
cd jvm
gcc -std=c99 -Wall -Wextra -Werror -pedantic -o build/classtool src/classfile.c src/main.c
gcc -std=c99 -Wall -Wextra -Werror -pedantic -o build/interp src/classfile.c src/jimage.c src/interp.c tests/interp_main.c
bash tests/run_tests.sh
bash tests/jdk_expected_check.sh              # programmes utilisant des classes du JDK
./build/interp tests/classes/Hello.class      # affiche "Bonjour 5"
```

`tests/run_tests.sh` compile le parseur et des programmes Java de test avec le JDK local, puis vérifie les champs et méthodes lus face à `javap`.

## JDK local (confiné dans ce dossier)

Le JDK 21 (Temurin, checksum SHA-256 vérifié contre Adoptium) est dans `tools/jdk21/`. Il n'est pas installé sur le système.

```bash
./tools/jdk21/bin/javac --release 8 -d tests/classes tests/java/Hello.java
./tools/jdk21/bin/java -cp tests/classes Hello      # référence
```

## Structure

- `src/classfile.h` / `src/classfile.c` : parseur de l'en-tête, de la constant pool, des champs, des méthodes et de l'attribut `Code`. Aucune allocation dynamique, bornes vérifiées.
- `src/interp.h` / `src/interp.c` : interpréteur minimal. Il exécute `main` et le bytecode des classes chargées à la demande par un chargeur fourni par l'appelant. `System.out`, `StringBuilder`, `println` et quelques méthodes (surtout natives) sont émulés en C : liste en tête de fichier et dans la table `stubs`.
- `src/jimage.h` / `src/jimage.c` : lecture des classes du JDK dans `lib/modules`. `tests/interp_main.c` branche ce lecteur sur l'interpréteur (autre image possible avec la variable `JVM_MODULES`).
- `src/main.c` : outil qui affiche le contenu d'un `.class`.
- `tests/` : fichiers de test et suite automatique.

## Limites connues

- L'interpréteur gère l'héritage, les interfaces et les classes du module `java.base`, mais seule une partie des opcodes et des méthodes natives. Pas de `switch`, pas de tableaux `long`, `short`, `float` ou `double`, et presque aucun calcul sur `long`, `float` et `double`. `ArrStr` (`append(char)`) et `LongDouble` ne s'exécutent donc pas encore.
- Sans chargeur (cas du launcher PS4), seules la classe principale et des versions réduites d'`Object` et `String` existent : pas d'exceptions.
- Avec un JDK 9 ou plus sans `--release 8`, la concaténation de chaînes passe par `invokedynamic`, non géré.
- Pas de ramasse-miettes : nombre fixe d'objets par exécution (limites dans `src/interp.h`).
- L'état est statique, donc l'interpréteur n'est pas réentrant.

## Test ELF PS4 dans ShadPS4 (émulateur uniquement)

`tests/ps4/build_and_run_shadps4.sh` compile `tests/ps4/hello_ps4.c` avec la toolchain OpenOrbis et clang (tous deux dans `tools/`), crée un `eboot.bin` non signé avec `create-fself`, puis le lance dans ShadPS4. La sortie `hello from ELF PS4 test` est bien produite. ShadPS4 se termine ensuite avec un code 133 (trap) côté émulateur, ce qui n'est pas dû au programme de test.

Ce script ne produit pas de PKG et ne prépare rien pour une console.

## Launcher PS4 de test (ShadPS4 uniquement)

`launcher_ps4/build_launcher.sh` compile un ELF PS4 qui contient l'interpréteur et `Hello.class` (embarqué dans `launcher_ps4/hello_class_data.h`). Le launcher parse la classe, exécute son `main` et affiche :

```
launcher: classe embarquee de 685 octets
Bonjour 5
launcher: fin normale
```

Ce launcher ne lance pas Minecraft. Il prouve seulement que la chaîne (parseur, interpréteur, build PS4, émulateur) fonctionne de bout en bout. Le code de sortie 133 de ShadPS4 est le même que pour le test précédent.

## Ce qui n'est pas fait

- Aucun build pour PS4, aucun PKG, aucun lancement sur console. Ces étapes demandent un système modifié, que je ne prépare pas.
- Minecraft Java n'est pas exécutable : il faudrait une JVM complète, un rendu OpenGL 3.3 et OpenAL, voir `../matrice_symboles_ps4_jvm.md`.
