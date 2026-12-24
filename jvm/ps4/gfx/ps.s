; Pixel shader : couleur x texture 0, mélange, x texture 1 (lumière), brouillard.
; s[0:1] pointe sur texture 0, texture 1 (T#), filtres 0 et 1 (S#), constantes (V#).
; Constantes : s36 seuil alpha (pixel abandonné si alpha <= seuil) ; s[37:40]
; brouillard = borne(a + b*d) * 2^(c*d) * 2^(e*d*d) ; s[41:43] sa couleur ;
; s[44:47] couleur mélangée et sa proportion. s2 = primitive.
  s_mov_b32 m0, s2
  s_mov_b64 s[4:5], exec
  s_wqm_b64 exec, exec
  s_load_dwordx8 s[8:15], s[0:1], 0x0
  s_load_dwordx8 s[16:23], s[0:1], 0x8
  s_load_dwordx4 s[24:27], s[0:1], 0x10
  s_load_dwordx4 s[28:31], s[0:1], 0x14
  s_load_dwordx4 s[32:35], s[0:1], 0x18
  s_waitcnt 0
  s_buffer_load_dwordx16 s[36:51], s[32:35], 0
  v_interp_p1_f32 v2, v0, attr0.x
  v_interp_p2_f32 v2, v1, attr0.x
  v_interp_p1_f32 v3, v0, attr0.y
  v_interp_p2_f32 v3, v1, attr0.y
  v_interp_p1_f32 v4, v0, attr0.z
  v_interp_p2_f32 v4, v1, attr0.z
  v_interp_p1_f32 v5, v0, attr0.w
  v_interp_p2_f32 v5, v1, attr0.w
  v_interp_p1_f32 v6, v0, attr1.x
  v_interp_p2_f32 v6, v1, attr1.x
  v_interp_p1_f32 v7, v0, attr1.y
  v_interp_p2_f32 v7, v1, attr1.y
  v_interp_p1_f32 v8, v0, attr1.z
  v_interp_p2_f32 v8, v1, attr1.z
  v_interp_p1_f32 v9, v0, attr1.w
  v_interp_p2_f32 v9, v1, attr1.w
  v_interp_p1_f32 v10, v0, attr2.x
  v_interp_p2_f32 v10, v1, attr2.x
  image_sample v[12:15], v[6:7], s[8:15], s[24:27] dmask:0xf
  image_sample v[16:18], v[8:9], s[16:23], s[28:31] dmask:0x7
  s_waitcnt 0
  s_mov_b64 exec, s[4:5]
  v_mul_f32 v5, v5, v15
  v_mul_f32 v2, v2, v12
  v_mul_f32 v3, v3, v13
  v_mul_f32 v4, v4, v14
; mélange : c += (m - c) * proportion
  v_sub_f32 v12, s44, v2
  v_sub_f32 v13, s45, v3
  v_sub_f32 v14, s46, v4
  v_mac_f32 v2, s47, v12
  v_mac_f32 v3, s47, v13
  v_mac_f32 v4, s47, v14
  v_mul_f32 v2, v2, v16
  v_mul_f32 v3, v3, v17
  v_mul_f32 v4, v4, v18
; brouillard
  v_mul_f32 v11, s38, v10
  v_add_f32 v11, s37, v11
  v_max_f32 v11, 0, v11
  v_min_f32 v11, 1.0, v11
  v_mul_f32 v12, s40, v10
  v_add_f32 v12, s39, v12
  v_mul_f32 v12, v12, v10
  v_exp_f32 v12, v12
  v_mul_f32 v11, v11, v12
  v_subrev_f32 v2, s41, v2
  v_subrev_f32 v3, s42, v3
  v_subrev_f32 v4, s43, v4
  v_mul_f32 v2, v2, v11
  v_mul_f32 v3, v3, v11
  v_mul_f32 v4, v4, v11
  v_add_f32 v2, s41, v2
  v_add_f32 v3, s42, v3
  v_add_f32 v4, s43, v4
  v_cvt_pkrtz_f16_f32 v0, v2, v3
  v_cvt_pkrtz_f16_f32 v1, v4, v5
; abandon juste avant l'export, et sans v_cmpx : ShadPS4 sauterait l'export entier
; au lieu d'abandonner le pixel
  v_cmp_lt_f32 vcc, s36, v5
  s_and_b64 exec, exec, vcc
  exp mrt0 v0, v0, v1, v1 done compr vm
  s_endpgm
