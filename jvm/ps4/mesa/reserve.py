#!/usr/bin/env python3
"""Réserve de Mesa sur PS4 : place notre règle dans ses sources, une seule fois. reserve.py SOURCES RESERVE.c.txt"""
import re, sys
S, R = sys.argv[1], sys.argv[2]
def changer(f, paires, marque):
    p = f"{S}/{f}"; s = open(p).read()
    if marque in s: return
    for a, b in paires:
        if s.count(a) != 1: sys.exit(f"motif absent ou double dans {f} : {a[:70]!r} ({s.count(a)})")
        s = s.replace(a, b)
    open(p, "w").write(s)
W = "src/gallium/winsys/amdgpu/drm/"
changer(W + "amdgpu_bo.c", [("static bool amdgpu_bo_do_map(struct radeon_winsys *rws,",
"""/* ps4_rendre : blocs gardés de côté, rendus quand la réserve est pleine */
struct amdgpu_winsys *ps4_aws;
void ps4_rendre(void);
void ps4_rendre(void) { if (ps4_aws) amdgpu_clean_up_buffer_managers(ps4_aws); }

static bool amdgpu_bo_do_map(struct radeon_winsys *rws,""")], "ps4_rendre")
changer(W + "amdgpu_winsys.c", [("(uint64_t)aws->info.vram_size_kb + aws->info.gart_size_kb) * 1024 / 8,", "(uint64_t)aws->info.vram_size_kb + aws->info.gart_size_kb) * 1024 / 40,"),
    ("      pb_cache_init(&aws->bo_cache, RADEON_NUM_HEAPS,", "      { extern struct amdgpu_winsys *ps4_aws; ps4_aws = aws; }\n      pb_cache_init(&aws->bo_cache, RADEON_NUM_HEAPS,")], "ps4_aws")
# util_queue_finish réunit tous les fils d'une file, et le premier sorti détruisait le rendez-vous pendant que d'autres y dormaient encore : sur PS4
# ils ne se réveillaient plus et le jeu restait figé (Distant Horizons, une entrée sur deux). Il est détruit une fois tous les fils sortis.
changer("src/util/u_queue.c", [("""   if (util_barrier_wait(barrier))
      util_barrier_destroy(barrier);
""", """   util_barrier_wait(barrier);      /* ps4_rendez_vous : détruit par util_queue_finish */
"""), ("""      util_queue_fence_destroy(&fences[i]);
   }

   free(fences);
""", """      util_queue_fence_destroy(&fences[i]);
   }
   util_barrier_destroy(&barrier);

   free(fences);
""")], "ps4_rendez_vous")
G = "src/gallium/drivers/radeonsi/"
changer(G + "si_texture.c", [("   resource->b.b.screen = screen;\n\n   /* don't include stencil-only", """   resource->b.b.screen = screen;
   { extern void ps4_compter_brut(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, uint64_t, int); ps4_compter_brut(base->width0, base->height0, base->depth0 * base->array_size, base->last_level + 1, base->format, base->target, surface->total_size, 1); }

   /* don't include stencil-only""")], "ps4_compter")
changer(G + "si_buffer.c", [("""      struct si_texture *tex = (struct si_texture *)buf;
""", """      struct si_texture *tex = (struct si_texture *)buf;
      { extern void ps4_compter_brut(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, uint64_t, int); ps4_compter_brut(buf->width0, buf->height0, buf->depth0 * buf->array_size, buf->last_level + 1, buf->format, buf->target, tex->surface.total_size, -1); }
""")], "ps4_compter")
D = "src/amd/common/ac_orbis_drm.c"
changer(D, [("""   for (;;) {
      while (*link && (*link)->base + (*link)->size <= candidate)
         link = &(*link)->next;
""", """   /* ps4_en_haut : les gros blocs partent du haut de la réserve, les petits du bas ; mêlés, ils l'émiettaient */
   if (size >= (2ull << 20) && !(flags & AMDGPU_VA_RANGE_32_BIT) && !va_base_required && !no_reuse) {
      uint64_t bas = search_base, choix = 0;
      const uint64_t t = size + (size % (2ull << 20) ? orbis_page_size() : 0);
      for (const struct amdgpu_va *v = orbis_va_list;; v = v->next) {
         const uint64_t fin = v ? v->base : limit;
         if (fin > bas && fin - bas >= t) {
            const uint64_t c = (fin - t) & ~(align - 1);
            if (c >= bas)
               choix = c;
         }
         if (!v)
            break;
         bas = MAX2(bas, v->base + v->size);
      }
      if (choix)
         candidate = choix;
   }

   for (;;) {
      while (*link && (*link)->base + (*link)->size <= candidate)
         link = &(*link)->next;
"""),
("""   if (candidate + size > limit) {
      simple_mtx_unlock(&orbis_va_lock);
      free(va);
      mesa_loge("orbis-drm: out of %s VA""", """   if (candidate + size > limit && !ps4_attendu) {      /* des blocs libérés attendent peut-être la carte graphique */
      extern void ps4_attendre(void);
      ps4_attendu = true;
      simple_mtx_unlock(&orbis_va_lock);
      ps4_attendre();
      simple_mtx_lock(&orbis_va_lock);
      goto search_again;
   }

   if (candidate + size > limit) {
      simple_mtx_unlock(&orbis_va_lock);
      free(va);
      mesa_loge("orbis-drm: out of %s VA"""),
("      const uint64_t    gap = off != NULL ? 0 : orbis_page_size();",
"      /* ps4_marge : un bloc de 2 Mo suivi d'une marge repousse le suivant de 2 Mo (alignement) ; une place sur deux était perdue */\n      const uint64_t    gap = off != NULL || size % (2ull << 20) == 0 ? 0 : orbis_page_size();"),
("search_again:;\n", "   bool ps4_attendu = false;\nsearch_again:;\n")], "ps4_en_haut")
p = f"{S}/{D}"; s = open(p).read(); s = re.split(r"\n/\* Atelier : ", s)[0] + open(R).read()
if s != open(p).read(): open(p, "w").write(s)
