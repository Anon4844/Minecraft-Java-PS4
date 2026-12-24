; Vertex shader. s[0:1] pointe sur 5 descripteurs de 16 octets : position,
; couleur, texture 0, texture 1, constantes (matrice 4x4 par colonnes).
; v0 = numéro du sommet. Sorties : couleur, textures, distance pour le brouillard.
  s_load_dwordx4 s[4:7], s[0:1], 0x0
  s_load_dwordx4 s[8:11], s[0:1], 0x4
  s_load_dwordx4 s[12:15], s[0:1], 0x8
  s_load_dwordx4 s[16:19], s[0:1], 0xc
  s_load_dwordx4 s[20:23], s[0:1], 0x10
  s_waitcnt 0
  s_buffer_load_dwordx16 s[24:39], s[20:23], 0
  buffer_load_format_xyz v[4:6], v0, s[4:7], 0 idxen
  buffer_load_format_xyzw v[8:11], v0, s[8:11], 0 idxen
  buffer_load_format_xy v[12:13], v0, s[12:15], 0 idxen
  buffer_load_format_xy v[14:15], v0, s[16:19], 0 idxen
  s_waitcnt 0
  v_mul_f32 v16, s24, v4
  v_mul_f32 v17, s25, v4
  v_mul_f32 v18, s26, v4
  v_mul_f32 v19, s27, v4
  v_mac_f32 v16, s28, v5
  v_mac_f32 v17, s29, v5
  v_mac_f32 v18, s30, v5
  v_mac_f32 v19, s31, v5
  v_mac_f32 v16, s32, v6
  v_mac_f32 v17, s33, v6
  v_mac_f32 v18, s34, v6
  v_mac_f32 v19, s35, v6
  v_add_f32 v16, s36, v16
  v_add_f32 v17, s37, v17
  v_add_f32 v18, s38, v18
  v_add_f32 v19, s39, v19
  exp pos0 v16, v17, v18, v19 done
  exp param0 v8, v9, v10, v11
  exp param1 v12, v13, v14, v15
  exp param2 v19, v19, v19, v19
  s_endpgm
