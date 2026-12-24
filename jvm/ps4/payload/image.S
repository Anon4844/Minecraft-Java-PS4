/* l'image ELF du serveur, recopiée telle quelle derrière le code de départ */
.section .image,"a"
.balign 16
.globl image_debut, image_fin
.hidden image_debut, image_fin
image_debut:
.incbin IMAGE
image_fin:
