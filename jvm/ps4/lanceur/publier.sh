#!/usr/bin/env bash
# Publie build/release/ (signer_maj.sh) comme « release » du dépôt : publier.sh [NOTES.md] [FICHIER EN PLUS...]
# Jeton GitHub limité à ce dépôt, droit « Contents : lecture et écriture », dans secret_ssh/github_publier.txt.
# La version reste en brouillon jusqu'à ce que tous les fichiers soient arrivés : une console ne voit jamais une version incomplète.
set -eu; cd "$(dirname "$0")/../.."; D=Anon4844/Minecraft-Java-PS4; R=build/release; J="${JETON:-secret_ssh/github_publier.txt}"
non() { echo "ECHEC : $*" >&2; exit 1; }
[ -s "$J" ] || non "$J absent"
V="$(sed -n 's/^version //p' $R/maj.txt)"; [ -n "$V" ] || non "$R/maj.txt absent"
gzip -dc $R/nouveau.elf.gz | grep -aqF "Atelier pret : " && non "variante d'essai : publier seulement build/public"
S="$(mktemp -d)"; trap 'rm -rf "$S"' EXIT; chmod 700 "$S"
printf 'Authorization: Bearer %s\n' "$(tr -d ' \r\n' < "$J")" > "$S/h"       # par fichier : le jeton n'apparaît pas dans la liste des programmes
api() { curl -sS --fail-with-body --retry 3 -H @"$S/h" -H 'Accept: application/vnd.github+json' "$@"; }
notes="${1:-}"; [ $# = 0 ] || shift
perl -MJSON::PP -e 'my ($v,$f)=@ARGV; my $t=""; if($f ne ""){open my $h,"<:utf8",$f or die; local $/; $t=<$h>} print JSON::PP->new->utf8->encode({tag_name=>"v$v",name=>$ENV{TITRE}//$v,body=>$t,draft=>JSON::PP::true})' "$V" "$notes" > "$S/j"
api "https://api.github.com/repos/$D/releases" --data-binary @"$S/j" > "$S/r" || non "création refusée : $(head -c 300 "$S/r")"
id="$(perl -MJSON::PP -0777 -ne 'print decode_json($_)->{id}' "$S/r")"
export S D id
envoyer() { n="$(basename "$1")"; curl -sS --fail-with-body --retry 3 -H @"$S/h" -H 'Content-Type: application/octet-stream' --data-binary @"$1" "https://uploads.github.com/repos/$D/releases/$id/assets?name=$n" > "$S/e_$n" || { echo "ECHEC $n" >&2; exit 255; }; echo "envoyé $n"; }
export -f envoyer
printf '%s\0' $R/* "$@" | xargs -0 -P 4 -I{} bash -c 'envoyer "$1"' _ {} || non "envoi incomplet : la version v$V reste en brouillon sur GitHub, à supprimer avant de recommencer"
api "https://api.github.com/repos/$D/releases/$id" > "$S/r"      # tailles relues chez GitHub avant de publier
for f in $R/* "$@"; do n="$(basename "$f")" t="$(stat -c %s "$f")" perl -MJSON::PP -0777 -ne 'exit !grep { $_->{name} eq $ENV{n} && $_->{size} == $ENV{t} } @{decode_json($_)->{assets}}' "$S/r" || non "$(basename "$f") absent ou incomplet"; done
api -X PATCH "https://api.github.com/repos/$D/releases/$id" -d '{"draft":false,"make_latest":"true"}' > "$S/r" || non "publication refusée"
echo "OK : v$V publiée"
