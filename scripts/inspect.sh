#!/bin/bash

if [ -z "$1" ] || [ ! -f "$1" ]; then
    echo "Usage: $0 /chemin/vers/votre_programme"
    exit 1
fi

BIN="$1"

# Création d'un fichier temporaire pour les symboles importés par le programme
TMP_IMP=$(mktemp)
trap "rm -f $TMP_IMP" EXIT

# Extraction des fonctions externes appelées par le programme (nettoyage des versions @...)
nm -D -u "$BIN" 2>/dev/null | awk '{print $NF}' | sed 's/@.*//' | sort -u > "$TMP_IMP"

echo "=== Analyse des fonctions par bibliothèque pour : $BIN ==="
echo ""

# Parcours de chaque bibliothèque résolue par ldd
ldd "$BIN" 2>/dev/null | awk '/=> \// {print $1 " " $3}' | while read -r LIB_NAME LIB_PATH; do
    if [ -f "$LIB_PATH" ]; then
        # Croisement entre les fonctions importées et celles définies dans la bibliothèque
        MATCHES=$(comm -12 "$TMP_IMP" <(nm -D --defined-only "$LIB_PATH" 2>/dev/null | awk '{print $NF}' | sed 's/@.*//' | sort -u))
        
        if [ -n "$MATCHES" ]; then
            COUNT=$(echo "$MATCHES" | wc -l)
            echo "------------------------------------------------------------"
            echo "Bibliothèque : $LIB_NAME ($LIB_PATH) [$COUNT fonction(s)]"
            echo "------------------------------------------------------------"
            # Affichage avec c++filt pour rendre lisibles les fonctions C++
            echo "$MATCHES" | c++filt | sed 's/^/  - /'
            echo ""
        fi
    fi
done

