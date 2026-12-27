#!/usr/bin/env bash
# known-defaults.sh — two promises to people who already have SeverianOS
#
#   scripts/known-defaults.sh          write the list of every default we shipped
#   scripts/known-defaults.sh check    fail if the list or the settings lost something
#
# 1. A generated file that still is one of our old defaults gets updated.
#    sevconf can only know that from a list, and the list comes from history.
# 2. A setting never disappears: a name that was ever in the schema is still
#    there, or packages/severian-config/…/renamed says what became of it.
#
# Run it after every change to a shipped default. ./build.sh verify checks.
set -euo pipefail
cd "$(dirname "$0")/.."

CFG=packages/severian-config/files
SHARE=$CFG/usr/share/severian
LIST=$SHARE/known-defaults
export LC_ALL=C

paths() { awk -F'|' '!/^[[:space:]]*(#|$)/ { gsub(/[[:space:]]/, "", $2); if ($2 ~ /^~\//) print substr($2, 3) }' "$SHARE/targets"; }

now() {
    local p
    while read -r p; do
        [[ -f $CFG/etc/skel/$p ]] || continue
        printf '%s  %s\n' "$(sha256sum < "$CFG/etc/skel/$p" | cut -d' ' -f1)" "$p"
    done < <(paths)
}

ever() {
    local p c
    while read -r p; do
        while read -r c; do
            git cat-file -e "$c:$CFG/etc/skel/$p" 2>/dev/null || continue
            printf '%s  %s\n' "$(git show "$c:$CFG/etc/skel/$p" | sha256sum | cut -d' ' -f1)" "$p"
        done < <(git log --format=%H -- "$CFG/etc/skel/$p")
    done < <(paths)
}

keys() { awk -F'|' '!/^[[:space:]]*(#|$)/ { gsub(/[[:space:]]/, "", $1); print $1 }'; }

case ${1:-write} in
    write)
        # what is listed stays listed: a shallow clone knows less history
        { ever; now; grep -v '^#' "$LIST" 2>/dev/null || true; } | sort -u -k2 -k1,1 > "$LIST.new"
        { echo "# written by scripts/known-defaults.sh – every default SeverianOS ever shipped"
          cat "$LIST.new"; } > "$LIST"
        rm -f "${LIST:?}.new"
        echo "  $(grep -vc '^#' "$LIST") checksums of $(paths | wc -l) files"
        ;;
    check)
        bad=0
        while read -r line; do
            grep -qxF -- "$line" "$LIST" 2>/dev/null \
                || { echo "  not in the list of known defaults: ${line#*  }"; bad=1; }
        done < <(now)
        gone=$(comm -23 \
            <(git log --format=%H -- "$SHARE/schema" | while read -r c; do
                  git show "$c:$SHARE/schema" 2>/dev/null | keys || true; done | sort -u) \
            <({ keys < "$SHARE/schema"; keys < "$SHARE/renamed"; } | sort -u))
        if [[ -n $gone ]]; then
            echo "  settings that vanished without a word in 'renamed':"
            while read -r k; do echo "    $k"; done <<< "$gone"
            bad=1
        fi
        while IFS='|' read -r _ new; do
            new=${new//[[:space:]]/}
            [[ -z $new ]] || keys < "$SHARE/schema" | grep -xF -- "$new" >/dev/null \
                || { echo "  'renamed' points to $new, which is no setting"; bad=1; }
        done < <(grep -vE '^[[:space:]]*(#|$)' "$SHARE/renamed" || true)
        exit $bad
        ;;
    *) sed -n '2,13s/^# \{0,1\}//p' "$0"; exit 1 ;;
esac
