# Textures en mémoire GARLIC sans payer deux fois : on change le type des pages déjà réservées au lieu d'en prendre d'autres
# par-dessus. Un gros modpack y perdait 450 Mo. L'ancien chemin reste si la console refuse (ou ORBIS_GARLIC_SUR_PLACE=0).
undef $/; my $f = $ARGV[0]; open F, "<", $f or die; $_ = <F>; close F; exit 0 if /ps4_sur_place/;
s#(static bool\norbis_garlic_back\(struct orbis_bo \*bo, uint64_t start, uint64_t bytes\)\n)#<<'C'.$1#e or die "1\n";
/* ps4_sur_place : garlic_phys vaut ceci quand les pages de l'arène ont seulement changé de type. */
#define ORBIS_GARLIC_SUR_PLACE ((off_t)-1)
int32_t sceKernelMtypeprotect(const void *addr, size_t len, int32_t type, int prot);
static bool orbis_sur_place(void)
{
   static int on = -1;
   if (on < 0) { const char *const s = getenv("ORBIS_GARLIC_SUR_PLACE"); on = !(s != NULL && s[0] == '0'); }
   return on == 1;
}

C
s#(   off_t gphys = 0;\n   /\* A 2 MiB-aligned buffer)#<<'C'.$1#e or die "2\n";
   if (orbis_sur_place()) {
      static unsigned dits, rates;
      const int32_t e = sceKernelMtypeprotect((void *)(uintptr_t)start, bytes, ORBIS_KERNEL_WC_GARLIC, ORBIS_GRAPHICS_PROT);
      if (e == 0) {
         bo->garlic_phys = ORBIS_GARLIC_SUR_PLACE;
         bo->garlic_addr = start;
         bo->garlic_bytes = bytes;
         if (orbis_budget(&dits, 2))
            mesa_logi("orbis-drm: BO %u (%llu KiB) GARLIC sur place a 0x%" PRIx64, bo->handle, (unsigned long long)(bytes / 1024), start);
         return true;
      }
      if (orbis_budget(&rates, 4))
         mesa_logw("orbis-drm: GARLIC sur place refuse a 0x%" PRIx64 " (%llu KiB) -> 0x%08x", start, (unsigned long long)(bytes / 1024), (unsigned)e);
   }

C
s#(   void \*at = \(void \*\)\(uintptr_t\)garlic_addr;\n   const off_t phys = )#<<'C'.$1#e or die "3\n";
   if (garlic_phys == ORBIS_GARLIC_SUR_PLACE) {
      const int32_t e = sceKernelMtypeprotect((void *)(uintptr_t)garlic_addr, garlic_bytes, ORBIS_KERNEL_WB_ONION, ORBIS_GRAPHICS_PROT);
      if (e != 0)
         mesa_loge("orbis-drm: retour en ONION refuse a 0x%" PRIx64 " -> 0x%08x", garlic_addr, (unsigned)e);
      return;
   }

C
open F, ">", $f; print F $_; close F;
