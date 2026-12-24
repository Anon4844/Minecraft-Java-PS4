#!/usr/bin/env bash
# racines.sh SORTIE : autorités de confiance (Mozilla), en texte C
{ echo 'static const char racines_pem[] ='; sed -n '/BEGIN CERT/,/END CERT/s/.*/"&\\n"/p' "${RACINES:-/etc/ssl/certs/ca-certificates.crt}"; echo ';'; } > "$1"
