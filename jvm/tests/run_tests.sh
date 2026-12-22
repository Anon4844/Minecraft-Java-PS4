#!/usr/bin/env bash
# Suite de tests automatisés du parseur .class (src/classfile.c + src/main.c).
# Dépendances : bash, coreutils, gcc, et le JDK local tools/jdk21/ (javac, javap).
# Tout reste dans le dossier du projet (build/ et tests/classes_gen/).
set -u

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)" || exit 1
cd "$ROOT" || exit 1

CC="${CC:-gcc}"
JAVAC="$ROOT/tools/jdk21/bin/javac"
JAVAP="$ROOT/tools/jdk21/bin/javap"
BUILD_DIR="$ROOT/build"
TOOL="$BUILD_DIR/classtool"
JAVA_SRC_DIR="$ROOT/tests/java"
GEN_DIR="$ROOT/tests/classes_gen"
BAD_CLASS="$ROOT/tests/bad.class"

PASS=0
FAIL=0
FAILED_LIST=()

# report STATUT NOM : affiche le résultat d'un test et le compte.
report() {
    if [ "$1" = "PASS" ]; then
        PASS=$((PASS + 1))
    else
        FAIL=$((FAIL + 1))
        FAILED_LIST+=("$2")
    fi
    printf '[%s] %s\n' "$1" "$2"
}

# show_head FICHIER [N] : affiche les N premières lignes d'un fichier, indentées.
show_head() {
    local n="${2:-20}" line count=0
    [ -f "$1" ] || return 0
    while IFS= read -r line && [ "$count" -lt "$n" ]; do
        printf '    | %s\n' "$line"
        count=$((count + 1))
    done < "$1"
}

# extract_members CLASSE : liste les champs ("F nom") et méthodes ("M nom")
# d'une classe, d'après javap -p. Les constructeurs deviennent <init>.
extract_members() {
    local cls="$1" simple line head name
    simple="${cls##*.}"
    "$JAVAP" -p -cp "$GEN_DIR" "$cls" 2>/dev/null | while IFS= read -r line; do
        case "$line" in
            "  "*) ;;
            *) continue ;;
        esac
        line="${line#  }"
        case "$line" in
            *"("*)
                head="${line%%(*}"
                name="${head##* }"
                if [ "$name" = "$simple" ]; then
                    name="<init>"
                fi
                printf 'M %s\n' "$name"
                ;;
            *"static {}"*)
                ;;
            *)
                # Retire la valeur d'une constante (" = ...") puis le ';'.
                line="${line%% = *}"
                line="${line%;}"
                printf 'F %s\n' "${line##* }"
                ;;
        esac
    done
}

# --- 1. Compilation du parseur ------------------------------------------------
mkdir -p "$BUILD_DIR"
if "$CC" -std=c99 -Wall -Wextra -Werror -pedantic -o "$TOOL" \
        src/classfile.c src/main.c > "$BUILD_DIR/compile.log" 2>&1; then
    report PASS "compilation du parseur (gcc -std=c99 -Werror)"
else
    report FAIL "compilation du parseur (gcc -std=c99 -Werror)"
    show_head "$BUILD_DIR/compile.log"
    echo "Résumé : $PASS PASS, $FAIL FAIL"
    exit 1
fi

# --- 2. Compilation des programmes Java (--release 8) -------------------------
rm -rf "$GEN_DIR"
mkdir -p "$GEN_DIR"
shopt -s nullglob
JAVA_FILES=("$JAVA_SRC_DIR"/*.java)
shopt -u nullglob

if [ "${#JAVA_FILES[@]}" -eq 0 ]; then
    report FAIL "javac : aucun fichier .java dans tests/java/"
else
    if "$JAVAC" --release 8 -d "$GEN_DIR" "${JAVA_FILES[@]}" \
            > "$BUILD_DIR/javac.log" 2>&1; then
        report PASS "javac --release 8 (${#JAVA_FILES[@]} sources)"
    else
        report FAIL "javac --release 8 (${#JAVA_FILES[@]} sources)"
        show_head "$BUILD_DIR/javac.log"
    fi
fi

# --- 3. Parse de chaque .class généré -----------------------------------------
for src in "${JAVA_FILES[@]}"; do
    cls="$(basename "$src" .java)"
    file="$GEN_DIR/$cls.class"

    if [ ! -f "$file" ]; then
        report FAIL "$cls.class : fichier absent après javac"
        continue
    fi

    out="$("$TOOL" "$file" 2>&1)"
    code=$?
    if [ "$code" -eq 0 ]; then
        report PASS "$cls.class : classtool code de sortie 0"
    else
        report FAIL "$cls.class : classtool code de sortie $code"
        printf '%s\n' "$out" | head -n 20 | sed 's/^/    | /'
    fi

    # Champs et méthodes attendus, d'après javap.
    members="$(extract_members "$cls")"
    nb_members=0
    missing=""
    while IFS= read -r entry; do
        [ -n "$entry" ] || continue
        nb_members=$((nb_members + 1))
        kind="${entry%% *}"
        name="${entry#* }"
        if [ "$kind" = "F" ]; then
            pattern="  $name : "
        else
            pattern="  $name ("
        fi
        case "$out" in
            *"$pattern"*) ;;
            *) missing="$missing $kind:$name" ;;
        esac
    done <<< "$members"

    if [ "$nb_members" -eq 0 ]; then
        report FAIL "$cls.class : champs/méthodes présents (javap n'en liste aucun, test invalide)"
    elif [ -z "$missing" ]; then
        report PASS "$cls.class : $nb_members champs/méthodes présents dans la sortie"
    else
        report FAIL "$cls.class : absents de la sortie :$missing"
        printf '%s\n' "$out" | head -n 20 | sed 's/^/    | /'
    fi
done

# --- 4. Fichier invalide rejeté -----------------------------------------------
if [ ! -f "$BAD_CLASS" ]; then
    report FAIL "bad.class : fichier de test absent"
else
    out="$("$TOOL" "$BAD_CLASS" 2>&1)"
    code=$?
    if [ "$code" -ne 0 ] && [ "$code" -lt 128 ]; then
        report PASS "bad.class rejeté (code de sortie $code)"
    else
        report FAIL "bad.class non rejeté (code de sortie $code)"
        printf '%s\n' "$out" | head -n 20 | sed 's/^/    | /'
    fi
fi

# --- 5. Résumé ----------------------------------------------------------------
echo "----------------------------------------"
echo "Résumé : $PASS PASS, $FAIL FAIL (total $((PASS + FAIL)))"
if [ "$FAIL" -gt 0 ]; then
    echo "Tests en échec :"
    for t in "${FAILED_LIST[@]}"; do
        echo "  - $t"
    done
    exit 1
fi
exit 0
