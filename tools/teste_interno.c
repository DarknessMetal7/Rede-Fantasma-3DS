/* Teste interno deterministico: inclui o motor e confere direto
   moedas, loja entre fases, os 48 chips, os inimigos novos e os
   cenarios novos. Nao entra no build 3DS.
   Uso: cc -O1 -Wall -Wextra -o /tmp/teste_interno tools/teste_interno.c -lm */
#include "../source/motor.c"
#include <stdio.h>

static int falhas = 0;
static void conferir(int cond, const char *nome) {
  printf("%s %s\n", cond ? "OK  " : "FALHA", nome);
  if (!cond) falhas++;
}
static void por_inimigo(int slot, int tipo, int col, int lin, int hp) {
  Inimigo *e = &inimigos[slot];
  memset(e, 0, sizeof *e);
  e->ativo = 1; e->tipo = tipo; e->col = col; e->lin = lin;
  e->x = centro_x(col); e->y = centro_y(lin);
  e->hp_max = hp; e->hp = hp; e->timer = 40;
}
static void luta_limpa(int fase_n) {
  pers_sel = 0; modo_infinito = 0;
  iniciar_jogo();
  iniciar_fase(fase_n);
  estado = T_LUTA; faixa_timer = 0; aviso_timer = 0;
  j_hp = j_hp_max = 5000; /* nao morrer no meio do teste */
  memset(&ant, 0, sizeof ant);
}

/* rodada 2026-12-27 15:04: botoes de borda no fim da cota
   e fragmento/chip novo sob o jogador */
static void base_borda(void) {
  luta_limpa(1);
  etapa = 1; abatidos_f = 0; abatidos_v = 0; spawn_timer = 100000;
  memset(inimigos, 0, sizeof inimigos);
  memset(tiros, 0, sizeof tiros);
  memset(minas, 0, sizeof minas);
  memset(itens, 0, sizeof itens);
  for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
    paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
  }
  j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
  j_x = centro_x(1); j_y = centro_y(1);
  j_invuln = 0; escudo_timer = 0; barreira_hp = 0;
  reflexo_timer = 0; buster_timer = 0; passo_timer = 0;
  regen_timer = 0; j_lento = 0; mover_cd = 0; tiro_cd = 0;
  carregando = 0; carga = 0; b_espera_soltar = 0;
  aliado_tipo = 0; aliado_timer = 0; area_extra = 0; area_timer = 0;
  custom_medidor = 720; especial_medidor = 100;
  moedas = 100; pontuacao = 0; dano_na_fase = 0;
  chips_tem_lo = 0xFFF; chips_tem_hi = 0; /* pasta inicial 0..11 */
  fila_chips[0] = 4; fila_chips[1] = 1; fila_chips[2] = 2;
  fila_n = 3; ultimo_chip = -1; loja_sel = 0; loja_confirmando = 0;
}
static int itens_ativos_t(void) {
  int n = 0;
  for (int k = 0; k < 6; k++) if (itens[k].ativo) n++;
  return n;
}
static int tiros_jogador_t(void) {
  int n = 0;
  for (int k = 0; k < 32; k++)
    if (tiros[k].ativo && tiros[k].dono == 0) n++;
  return n;
}
/* volta: 0 mina vira etapa, 1 cota vira, 2 mina fecha p/ loja,
   3 cota p/ loja, 4 mina fecha final, 5 cota final */
static void montar_fechamento_t(int volta) {
  base_borda(); vitoria = 0; pontuacao = 777; recorde = 0;
  if (volta == 0) {
    etapa = 0; abatidos_f = cota_fantasmas - 1;
    por_inimigo(0, E_FANTASMA, 4, 1, 10); usar_chip(18);
  } else if (volta == 1) {
    etapa = 0; abatidos_f = cota_fantasmas;
  } else if (volta == 2) {
    abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 4, 1, 10); usar_chip(18);
  } else if (volta == 3) {
    abatidos_v = cota_virus;
  } else if (volta == 4) {
    fase = TOTAL_FASES; abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 4, 1, 10); usar_chip(18);
  } else {
    fase = TOTAL_FASES; abatidos_v = cota_virus;
  }
}
static int estado_fim_t(int volta) {
  return volta < 2 ? T_LUTA : volta < 4 ? T_LOJA : T_FIM;
}
static int hp_fim_t(int volta) {
  return volta >= 2 && volta < 4 ? 833 : 500;
}
static void fila_cheia_t(void) {
  fila_chips[0] = 4; fila_chips[1] = 1; fila_chips[2] = 2;
  fila_chips[3] = 3; fila_chips[4] = 5; fila_n = 5;
}
/* alvo em (3,1) sobre lava, outros paineis alcancaveis
   com chip conhecido, resto buraco/lava: na volta da
   area o unico painel do fallback e o do jogador */
static void montar_volta_area_t(int chip_alvo) {
  area_extra = 1; area_timer = 1;
  const int pos[5][2] = {{0,0},{2,0},{0,1},{2,1},{0,2}};
  itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
  itens[0].chip = chip_alvo;
  for (int k = 0; k < 5; k++) {
    itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
    itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
  }
  paineis[3][0] = P_LAVA; paineis[3][1] = P_LAVA;
  paineis[3][2] = P_BURACO;
  paineis[1][0] = P_BURACO; paineis[1][2] = P_BURACO;
  paineis[2][2] = P_BURACO;
  fila_cheia_t();
}
/* alvo preso em buraco (0,0), fallback so com o painel
   do jogador */
static void montar_preso_t(int chip_alvo) {
  const int pos[5][2] = {{2,0},{0,1},{2,1},{0,2},{2,2}};
  itens[0].ativo = 1; itens[0].col = 0; itens[0].lin = 0;
  itens[0].chip = chip_alvo;
  for (int k = 0; k < 5; k++) {
    itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
    itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
  }
  paineis[0][0] = P_BURACO;
  paineis[1][0] = P_BURACO; paineis[1][2] = P_BURACO;
  fila_cheia_t();
}

/* rodada 2026-12-27 21:04: item esperando na coluna
   roubada, volta sem painel livre e diagonal na expiracao */
static void inimigo_parado_t(int slot, int col, int lin, int hp) {
  por_inimigo(slot, E_CANHAO, col, lin, hp);
  inimigos[slot].timer = 100000;
}
static void por_inimigo_longo_t(int slot, int tipo, int col,
                                int lin, int hp) {
  por_inimigo(slot, tipo, col, lin, hp);
  inimigos[slot].timer = 100000;
}
static void passo_t(int dc, int dl) {
  Entrada in = {0};
  if (dc > 0) in.dir = 1;
  if (dc < 0) in.esq = 1;
  if (dl > 0) in.baixo = 1;
  if (dl < 0) in.cima = 1;
  motor_frame(in);
}
static void apertar_a_t(void) {
  Entrada a = {0}; a.a = 1;
  motor_frame(a);
}
static void esperar_cd_t(void) {
  Entrada vazio = {0};
  for (int i = 0; i < 30 && mover_cd > 0; i++) motor_frame(vazio);
  motor_frame(vazio);
}
static int coletar_isolado_t(int slot) {
  int chip = itens[slot].chip, hp_antes = j_hp;
  int fila_antes = fila_n, tem_antes = chip >= 0 && chip_tem(chip);
  for (int k = 0; k < 6; k++) if (k != slot) itens[k].ativo = 0;
  esperar_cd_t();
  const int dc[4] = {-1, 1, 0, 0}, dl[4] = {0, 0, -1, 1};
  for (int d = 0; d < 4; d++) {
    int c = itens[slot].col + dc[d], l = itens[slot].lin + dl[d];
    if (c < 0 || c > limite_col_jogador() || l < 0 || l > 2)
      continue;
    if (paineis[c][l] == P_BURACO) continue;
    int inimigo = 0;
    for (int i = 0; i < 8; i++)
      if (inimigos[i].ativo && inimigos[i].col == c &&
          inimigos[i].lin == l) inimigo = 1;
    if (inimigo) continue;
    j_col = c; j_lin = l; j_x = centro_x(c); j_y = centro_y(l);
    j_invuln = 1000; mover_cd = 0;
    Entrada passo = {0};
    if (dc[d] < 0) passo.dir = 1;
    if (dc[d] > 0) passo.esq = 1;
    if (dl[d] < 0) passo.baixo = 1;
    if (dl[d] > 0) passo.cima = 1;
    motor_frame(passo);
    int efeito = chip < 0 ? j_hp == hp_antes + 30
                 : !tem_antes ? chip_tem(chip)
                 : fila_n == fila_antes + 1;
    return !itens[slot].ativo && efeito &&
           j_col == itens[slot].col && j_lin == itens[slot].lin;
  }
  return 0;
}
static int espera_slot_t;
static int montar_espera_t(int chip_alvo) {
  Entrada vazio = {0};
  base_borda(); vitoria = 0;
  area_extra = 2; area_timer = 1;
  const int roub[6][2] = {{3,0},{3,1},{3,2},{4,0},{4,1},{4,2}};
  itens[0].ativo = 1; itens[0].col = roub[0][0];
  itens[0].lin = roub[0][1]; itens[0].chip = chip_alvo;
  for (int k = 1; k < 6; k++) {
    itens[k].ativo = 1; itens[k].col = roub[k][0];
    itens[k].lin = roub[k][1]; itens[k].chip = 0;
  }
  paineis[0][1] = P_BURACO; paineis[1][2] = P_BURACO;
  paineis[2][0] = P_BURACO; paineis[2][2] = P_BURACO;
  fila_cheia_t();
  inimigo_parado_t(0, 5, 1, 1000);
  motor_frame(vazio); /* area expira */
  espera_slot_t = -1;
  int fora = 0, sob = 0;
  for (int k = 0; k < 6; k++) if (itens[k].ativo) {
    if (itens[k].col > 2) { espera_slot_t = k; fora++; }
    if (itens[k].col == j_col && itens[k].lin == j_lin) sob = 1;
  }
  if (espera_slot_t >= 0 && chip_alvo != 0)
    for (int k = 0; k < 6; k++)
      if (k != espera_slot_t && itens[k].ativo &&
          itens[k].chip == chip_alvo) {
        itens[k].chip = itens[espera_slot_t].chip;
        itens[espera_slot_t].chip = chip_alvo;
      }
  return area_extra == 0 && itens_ativos_t() == 6 && fora == 1 &&
         espera_slot_t >= 0 && sob && j_hp == 500 &&
         itens[espera_slot_t].chip == chip_alvo && !chip_tem(12);
}

/* rodada 2026-12-27 23:04: cadeia padrao da espera:
   coleta conhecido em (2,1), sai, resgate traz a espera
   pra (2,1), passo coleta (sob coleta se a fila nao
   estiver cheia) */
static int cadeia_espera_t(void) {
  passo_t(1, 0);
  int ok = j_col == 2 && j_lin == 1 && itens_ativos_t() == 5;
  esperar_cd_t();
  ok = ok && itens[espera_slot_t].col > 2;
  passo_t(-1, 0);
  esperar_cd_t();
  ok = ok && itens[espera_slot_t].col == 2 &&
       itens[espera_slot_t].lin == 1;
  passo_t(1, 0);
  return ok && j_col == 2 && j_lin == 1 &&
         !itens[espera_slot_t].ativo;
}

int main(void) {
  remove("/tmp/rede-fantasma-save.bin");
  motor_iniciar("/tmp");
  conferir(chips_tem_n() == 12 && moedas == 0, "comeca com 12 chips e 0 moedas");
  conferir(TOTAL_CHIPS == 48, "catalogo com 48 chips");
  {
    int precos_ok = 1, desc_ok = 1;
    for (int i = 12; i < TOTAL_CHIPS; i++) {
      if (CHIPS[i].preco < 250 || CHIPS[i].preco > 2500) precos_ok = 0;
      if (!CHIPS[i].desc || !CHIPS[i].nome[0]) desc_ok = 0;
    }
    conferir(precos_ok, "chips novos com preco entre 250 e 2500");
    conferir(desc_ok, "chips novos com nome e descricao");
  }

  /* moedas por tipo de inimigo derrotado */
  luta_limpa(1);
  por_inimigo(0, E_FANTASMA, 4, 1, 10);
  dano_inimigo(0, 50, 0);
  conferir(moedas == 12, "fantasma derrotado da 12 moedas");
  por_inimigo(0, E_LADRAO, 5, 1, 10);
  dano_inimigo(0, 50, 0);
  conferir(moedas == 132, "ladrao derrotado da 120 moedas");
  por_inimigo(0, E_REI, 5, 1, 10);
  dano_inimigo(0, 50, 0);
  conferir(moedas == 1132, "rei derrotado da 1000 moedas");

  /* os 48 chips funcionam sem travar (efeito real em luta) */
  for (int chip = 0; chip < TOTAL_CHIPS; chip++) {
    luta_limpa(6);
    ultimo_chip = 0;
    por_inimigo(0, E_CANHAO, 4, 1, 400);
    por_inimigo(1, E_ESPADA, 5, 0, 400);
    por_inimigo(2, E_CAPACETE, 4, 2, 400);
    inimigos[2].estado = 1;
    usar_chip(chip);
    Entrada vazio = {0};
    for (int i = 0; i < 90; i++) atualizar_luta(vazio);
    if (estado != T_LUTA) {
      printf("FALHA chip %d (%s) saiu da luta\n", chip, CHIPS[chip].nome);
      falhas++;
    }
  }
  conferir(1, "48 chips usados em luta sem travar");
  /* efeitos pontuais conferidos */
  luta_limpa(3);
  j_hp = 100; j_hp_max = 450;
  usar_chip(20);
  conferir(j_hp == 450, "cura total enche o HP");
  usar_chip(28);
  conferir(barreira_hp == 120, "barreira absorve 120");
  dano_jogador(50);
  conferir(j_hp == 450 && barreira_hp == 70, "barreira segura o dano");
  usar_chip(27);
  conferir(limite_col_jogador() == 4, "area dupla libera 2 colunas");
  area_timer = 100;
  usar_chip(8);
  conferir(limite_col_jogador() == 4 && area_timer == 600,
           "area depois da dupla nao encolhe, so renova o tempo");
  por_inimigo(0, E_CANHAO, 5, 1, 100000);
  usar_chip(26); /* NEVASCA congela 230 */
  usar_chip(7);  /* GELO (130) nao pode encurtar */
  usar_chip(44); /* TEMPO PARADO (200) tambem nao */
  conferir(inimigos[0].congela == 230,
           "gelo fraco nao encurta o congelamento da nevasca");
  usar_chip(41); /* TORRE VIGIA: aliado por 720 */
  usar_chip(39); /* FANTASMA ALIADO (600) troca, mas nao encurta */
  conferir(aliado_tipo == 1 && aliado_timer == 720,
           "fantasma aliado nao encurta o tempo da torre vigia");
  por_inimigo(0, E_CANHAO, 5, 1, 400);
  usar_chip(34);
  conferir(inimigos[0].veneno > 0, "nuvem toxica envenena");
  int moedas_antes = moedas;
  usar_chip(47);
  conferir(moedas == moedas_antes + 50, "ima atrai 50 moedas");
  /* bomba do inimigo E_BOMBA voa rumo ao jogador (esquerda),
     nao pra longe dele; jogador parado na mesma linha leva
     os 26 da explosao em cruz */
  luta_limpa(3);
  etapa = 1; abatidos_v = cota_virus - 1; /* sem spawn novo */
  j_col = 1; j_lin = 1; j_invuln = 0;
  por_inimigo(0, E_BOMBA, 5, 1, 100000);
  inimigos[0].timer = 1; /* age no 1o quadro */
  {
    Entrada vazio = {0};
    for (int i = 0; i < 200 && j_hp == 5000; i++)
      atualizar_luta(vazio);
  }
  conferir(j_hp == 5000 - 26,
           "bomba do inimigo voa rumo ao jogador e explode nele");
  /* perfurante (FOGO tipo 5 / buster carregado tipo 2) acerta
     1x cada inimigo da linha, nao todo quadro enquanto cruza a
     caixa dele (antes: 8x o dano nominal em cada um) */
  luta_limpa(3);
  etapa = 1; abatidos_v = cota_virus - 1; /* sem spawn novo */
  for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++)
    paineis[c][l] = P_NORMAL;
  por_inimigo(0, E_CANHAO, 4, 1, 100000);
  por_inimigo(1, E_CANHAO, 5, 1, 100000);
  inimigos[0].timer = inimigos[1].timer = 100000; /* parados */
  usar_chip(6); /* FOGO: dano 70, perfura a linha inteira */
  {
    Entrada vazio = {0};
    for (int i = 0; i < 200; i++) { quadro++; atualizar_luta(vazio); }
  }
  conferir(inimigos[0].hp == 100000 - 70 &&
           inimigos[1].hp == 100000 - 70,
           "fogo perfurante acerta 1x cada inimigo da linha");
  /* barreira que absorve o golpe inteiro nao marca dano na fase
     (bonus "sem dano" preservado, igual ao escudo); so marca
     quando sobra dano pro HP */
  luta_limpa(1);
  usar_chip(28); /* BARREIRA: absorve 120 */
  dano_jogador(50);
  int sem_dano_ok = j_hp == 5000 && barreira_hp == 70 && !dano_na_fase;
  j_invuln = 0;
  dano_jogador(100); /* barreira segura 70, sobra 30 no HP */
  conferir(sem_dano_ok && j_hp == 4970 && dano_na_fase,
           "barreira que absorve tudo preserva o bonus sem dano");
  /* lamina sombria na coluna 4 (area dupla): a 2a coluna nao
     existe e nao pode dobrar o dano na coluna 5 */
  luta_limpa(1);
  usar_chip(27); /* AREA DUPLA */
  j_col = 4; j_lin = 1;
  por_inimigo(0, E_CANHAO, 5, 0, 1000);
  por_inimigo(1, E_CANHAO, 5, 1, 1000);
  por_inimigo(2, E_CANHAO, 5, 2, 1000);
  usar_chip(16); /* LAMINA SOMBRIA: 110 em 2 colunas */
  conferir(inimigos[0].hp == 890 && inimigos[1].hp == 890 &&
           inimigos[2].hp == 890,
           "lamina sombria na coluna 4 acerta 1x a coluna 5");
  /* dreno vital cura metade do dano de verdade: capacete fechado
     bloqueia tudo e nao cura; alvo com 10 HP so drena 10 */
  luta_limpa(1);
  j_hp = 100; j_hp_max = 450; j_col = 1; j_lin = 1;
  por_inimigo(0, E_CAPACETE, 4, 1, 400); /* estado 0: fechado */
  usar_chip(35); /* DRENO VITAL: dano 70, cura metade */
  int dreno_bloqueado_ok = inimigos[0].hp == 400 && j_hp == 100;
  por_inimigo(0, E_CANHAO, 4, 1, 400);
  usar_chip(35);
  int dreno_cheio_ok = inimigos[0].hp == 330 && j_hp == 135;
  por_inimigo(0, E_CANHAO, 4, 1, 10);
  usar_chip(35);
  conferir(dreno_bloqueado_ok && dreno_cheio_ok &&
           !inimigos[0].ativo && j_hp == 140,
           "dreno vital cura so metade do que drenou de verdade");
  /* chuva de raios: 3 raios em inimigos sorteados, nao sempre
     no mais forte; dano total segue 3 * 40 por uso */
  {
    int dano_total[3] = {0, 0, 0};
    for (int s = 0; s < 30; s++) {
      luta_limpa(1);
      j_col = 1; j_lin = 1;
      por_inimigo(0, E_CANHAO, 4, 0, 100000);
      por_inimigo(1, E_CANHAO, 5, 1, 50000);
      por_inimigo(2, E_CANHAO, 4, 2, 10000);
      rng_estado = 1000u + (unsigned)s * 7919u;
      usar_chip(22); /* CHUVA DE RAIOS */
      dano_total[0] += 100000 - inimigos[0].hp;
      dano_total[1] += 50000 - inimigos[1].hp;
      dano_total[2] += 10000 - inimigos[2].hp;
    }
    conferir(dano_total[0] > 0 && dano_total[1] > 0 &&
             dano_total[2] > 0 &&
             dano_total[0] + dano_total[1] + dano_total[2] == 3600,
             "chuva de raios sorteia os alvos e mantem o dano total");
  }
  /* espada curta acerta so o painel da frente (60 + passo
     protegido); quem acerta a cruz inteira e a espada cruz (90) */
  luta_limpa(1);
  j_col = 1; j_lin = 1; j_invuln = 0;
  por_inimigo(0, E_CANHAO, 2, 1, 1000); /* frente */
  por_inimigo(1, E_CANHAO, 2, 0, 1000); /* cima */
  por_inimigo(2, E_CANHAO, 2, 2, 1000); /* baixo */
  por_inimigo(3, E_CANHAO, 3, 1, 1000); /* braco da frente */
  usar_chip(14); /* ESPADA CURTA */
  {
    int curta_ok = inimigos[0].hp == 940 && inimigos[1].hp == 1000 &&
                   inimigos[2].hp == 1000 && inimigos[3].hp == 1000 &&
                   j_invuln == 50;
    usar_chip(15); /* ESPADA CRUZ: controle, cruz inteira */
    conferir(curta_ok && inimigos[0].hp == 850 &&
             inimigos[1].hp == 910 && inimigos[2].hp == 910 &&
             inimigos[3].hp == 910,
             "espada curta acerta so a frente, cruz acerta a cruz");
  }

  /* painel gelo so congela painel inimigo de verdade: com area
     dupla as colunas 3 e 4 ja sao do jogador e nao viram gelo;
     sem area, 3, 4 e 5 congelam (controle) */
  {
    int gelo_ok = 1;
    for (int area = 0; area <= 2; area++) {
      luta_limpa(1);
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++)
        paineis[c][l] = P_NORMAL;
      if (area == 1) usar_chip(8);  /* AREA: limite 3 */
      if (area == 2) usar_chip(27); /* AREA DUPLA: limite 4 */
      usar_chip(37); /* PAINEL GELO */
      for (int c = 3; c < 6; c++) for (int l = 0; l < 3; l++) {
        int esperado = c > limite_col_jogador() ? P_GELO : P_NORMAL;
        if (paineis[c][l] != esperado) gelo_ok = 0;
      }
    }
    conferir(gelo_ok,
             "painel gelo nao congela coluna roubada do jogador");
  }

  /* transformar painel so vale em painel normal (como o gelo):
     PAINEL LAVA nao tapa buraco nem apaga rachado/gelo, e a
     QUEBRA nao apaga a lava onde o alvo esta; dano inalterado */
  {
    int lava_ok = 1;
    luta_limpa(1);
    for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_NORMAL;
    j_col = 1; j_lin = 1;
    por_inimigo(0, E_CANHAO, 3, 1, 1000);
    paineis[3][0] = P_BURACO; paineis[3][1] = P_RACHADO;
    paineis[3][2] = P_GELO;
    usar_chip(36); /* PAINEL LAVA, dano 50 na coluna 3 */
    if (paineis[3][0] != P_BURACO || paineis[3][1] != P_RACHADO ||
        paineis[3][2] != P_GELO || inimigos[0].hp != 950) lava_ok = 0;
    paineis[3][1] = P_LAVA;
    usar_chip(11); /* QUEBRA, dano 90, nao apaga a lava */
    if (paineis[3][1] != P_LAVA || inimigos[0].hp != 860) lava_ok = 0;
    paineis[3][1] = P_NORMAL;
    usar_chip(31); /* QUEBRA TOTAL, dano 130, controle: racha */
    if (paineis[3][1] != P_RACHADO || inimigos[0].hp != 730) lava_ok = 0;
    conferir(lava_ok,
             "lava/quebra nao apagam painel especial, dano igual");
  }

  /* painel lava/parede de fogo miram coluna inimiga de verdade:
     recuado (coluna 0) o j_col + 2 ainda e coluna do jogador, e
     com area dupla (jogador na 2) e a coluna 4 roubada; a lava
     queimava o proprio chao e a parede nao acertava ninguem.
     Na frente o alvo relativo segue: coluna 2 mira a 4 */
  {
    int alvo_ok = 1;
    luta_limpa(1);
    for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_NORMAL;
    j_col = 0; j_lin = 1;
    por_inimigo(0, E_CANHAO, 3, 1, 1000);
    usar_chip(36); /* PAINEL LAVA, dano 50: coluna 3, nao a 2 */
    if (paineis[2][1] != P_NORMAL || paineis[3][1] != P_LAVA ||
        inimigos[0].hp != 950) alvo_ok = 0;
    usar_chip(24); /* PAREDE DE FOGO, dano 80 na coluna 3 */
    if (inimigos[0].hp != 870) alvo_ok = 0;
    luta_limpa(1);
    for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_NORMAL;
    usar_chip(27); /* AREA DUPLA: limite 4 */
    j_col = 2; j_lin = 1;
    por_inimigo(0, E_CANHAO, 5, 1, 1000);
    usar_chip(36); /* lava na 5, nao na 4 roubada */
    if (paineis[4][1] != P_NORMAL || paineis[5][1] != P_LAVA ||
        inimigos[0].hp != 950) alvo_ok = 0;
    luta_limpa(1);
    for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_NORMAL;
    j_col = 2; j_lin = 1; /* frente sem area: mira a 4 */
    por_inimigo(0, E_CANHAO, 4, 1, 1000);
    usar_chip(36);
    if (paineis[3][1] != P_NORMAL || paineis[4][1] != P_LAVA ||
        inimigos[0].hp != 950) alvo_ok = 0;
    conferir(alvo_ok,
             "lava/parede miram coluna inimiga, nao a do jogador");
  }

  /* gelo escorregadio escorrega na direcao do passo inteiro:
     so horizontal nao escorregava andando pra cima/baixo (nem
     a parte vertical da diagonal); borda e buraco seguram */
  {
    int escorrega_ok = 1;
    const struct { int jc, jl, dir, esq, baixo, cima, ec, el; }
    casos[6] = {
      {0, 1, 1, 0, 0, 0, 2, 1}, /* horizontal dir (controle) */
      {1, 0, 0, 0, 1, 0, 1, 2}, /* vertical baixo */
      {1, 2, 0, 0, 0, 1, 1, 0}, /* vertical cima */
      {0, 0, 1, 0, 1, 0, 2, 2}, /* diagonal dir+baixo */
      {1, 1, 0, 0, 1, 0, 1, 2}, /* gelo na borda: nao sai */
      {1, 0, 0, 0, 1, 0, 1, 1}, /* buraco no destino (abaixo) */
    };
    for (int k = 0; k < 6; k++) {
      luta_limpa(1);
      etapa = 1; abatidos_v = cota_virus - 1; spawn_timer = 100000;
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++)
        paineis[c][l] = P_NORMAL;
      j_col = casos[k].jc; j_lin = casos[k].jl; mover_cd = 0;
      paineis[j_col + casos[k].dir - casos[k].esq]
             [j_lin + casos[k].baixo - casos[k].cima] = P_GELO;
      if (k == 5) paineis[1][2] = P_BURACO;
      Entrada in = {0};
      in.dir = casos[k].dir; in.esq = casos[k].esq;
      in.baixo = casos[k].baixo; in.cima = casos[k].cima;
      atualizar_luta(in);
      if (j_col != casos[k].ec || j_lin != casos[k].el)
        escorrega_ok = 0;
    }
    conferir(escorrega_ok,
             "gelo escorrega tambem na vertical e na diagonal");
  }

  /* mina oculta sem inimigo na frente na linha planta em coluna
     inimiga de verdade: recuado (coluna 0) o j_col + 2 e painel
     do jogador, e com area dupla (coluna 2) e a coluna 4
     roubada; na frente e com alvo o comportamento nao muda */
  {
    int mina_ok = 1;
    const struct { int jc, area, alvo_col, esperado; } casos[5] = {
      {0, 0, -1, 3}, /* recuado: coluna 3, nao a 2 do jogador */
      {2, 2, -1, 5}, /* area dupla: coluna 5, nao a 4 roubada */
      {2, 0, -1, 4}, /* frente sem area (controle) */
      {1, 0, -1, 3}, /* meio sem area (controle) */
      {0, 0, 4, 4},  /* inimigo na frente (controle) */
    };
    for (int k = 0; k < 5; k++) {
      luta_limpa(1);
      if (casos[k].area == 2) usar_chip(27); /* AREA DUPLA */
      j_col = casos[k].jc; j_lin = 1;
      memset(minas, 0, sizeof minas);
      if (casos[k].alvo_col >= 0)
        por_inimigo(0, E_CANHAO, casos[k].alvo_col, 1, 1000);
      usar_chip(18); /* MINA OCULTA */
      int mc = -1;
      for (int m = 0; m < 6; m++) if (minas[m].ativo) mc = minas[m].col;
      if (mc != casos[k].esperado || mc <= limite_col_jogador())
        mina_ok = 0;
    }
    conferir(mina_ok,
             "mina oculta planta em painel inimigo, nao no do jogador");
  }

  /* vento corte e furacao nao largam inimigo em buraco nem em
     cima do jogador: vento so na frente (atras nao leva dano
     nem empurrao), empurrao/puxao respeitam painel buraco */
  {
    int vento_ok = 1;
    luta_limpa(1); usar_chip(27); /* AREA DUPLA */
    j_col = 4; j_lin = 1;
    por_inimigo(0, E_CANHAO, 3, 1, 100000); /* atras do jogador */
    usar_chip(32); /* VENTO CORTE */
    if (inimigos[0].col != 3 || inimigos[0].hp != 100000) vento_ok = 0;
    luta_limpa(1); j_col = 2; j_lin = 1;
    paineis[5][1] = P_BURACO;
    por_inimigo(0, E_CANHAO, 4, 1, 100000);
    usar_chip(32);
    if (inimigos[0].col != 4 || inimigos[0].hp != 100000 - 60)
      vento_ok = 0;
    luta_limpa(1); j_col = 1; j_lin = 1;
    paineis[3][1] = P_BURACO;
    por_inimigo(0, E_CANHAO, 5, 1, 100000);
    usar_chip(33); /* FURACAO puxa pra coluna 4, nao pro buraco */
    if (inimigos[0].col != 4 || inimigos[0].hp != 100000 - 80)
      vento_ok = 0;
    conferir(vento_ok,
             "vento e furacao nao largam inimigo em buraco/jogador");
  }

  /* movimento proprio e nascimento respeitam painel valido:
     ninguem desce/teleporta/avanca pra buraco, aranha nao entra
     no painel do jogador com area dupla, recuo fica em painel
     inimigo e nascimento nao usa coluna roubada nem buraco */
  {
    int movimento_ok = 1;
    Entrada vazio = {0};
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; j_lin = 1; paineis[4][1] = P_BURACO;
    por_inimigo(0, E_CANHAO, 4, 0, 100000); inimigos[0].timer = 1;
    atualizar_luta(vazio);
    if (inimigos[0].col != 4 || inimigos[0].lin != 0) movimento_ok = 0;
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; j_col = 2; j_lin = 1; paineis[3][1] = P_BURACO;
    por_inimigo(0, E_ESPADA, 5, 0, 100000); inimigos[0].timer = 1;
    atualizar_luta(vazio);
    if (inimigos[0].col == 3 && inimigos[0].lin == 1) movimento_ok = 0;
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; usar_chip(27); j_col = 3; j_lin = 1;
    por_inimigo(0, E_ARANHA, 4, 1, 100000); inimigos[0].timer = 1;
    atualizar_luta(vazio);
    if (inimigos[0].col == j_col && inimigos[0].lin == j_lin)
      movimento_ok = 0;
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; j_col = 2; j_lin = 1; paineis[4][1] = P_BURACO;
    por_inimigo(0, E_EXPLOSIVO, 5, 1, 100000); inimigos[0].timer = 1;
    atualizar_luta(vazio);
    if (inimigos[0].col != 5 || inimigos[0].lin != 1) movimento_ok = 0;
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; usar_chip(27); j_col = 2; j_lin = 1;
    paineis[5][0] = P_BURACO; paineis[5][2] = P_BURACO;
    por_inimigo(0, E_INVOCADOR, 5, 1, 100000); inimigos[0].timer = 1;
    atualizar_luta(vazio);
    if (inimigos[0].col != 5 || inimigos[0].lin != 1) movimento_ok = 0;
    luta_limpa(1); usar_chip(27);
    for (int l = 0; l < 3; l++) paineis[5][l] = P_BURACO;
    nascer_tipo(E_CANHAO);
    if (inimigos_vivos() != 0) movimento_ok = 0;
    luta_limpa(1); usar_chip(27); /* controle: nasce na coluna 5 */
    nascer_tipo(E_CANHAO);
    if (inimigos_vivos() != 1 || inimigos[0].col != 5) movimento_ok = 0;
    conferir(movimento_ok,
             "inimigo nao anda/nasce em buraco, jogador ou area roubada");
  }

  /* espelho pro jogador: passo, gelo e expiracao da area roubada
     nao terminam no painel exato de um inimigo nem em buraco */
  {
    int jogador_ok = 1;
    Entrada dir = {0}; dir.dir = 1;
    Entrada vazio = {0};
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; j_col = 1; j_lin = 1; mover_cd = 0;
    por_inimigo(0, E_CANHAO, 2, 1, 100000); inimigos[0].timer = 100000;
    atualizar_luta(dir);
    if (j_col != 1 || j_lin != 1) jogador_ok = 0;
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; j_col = 0; j_lin = 1; mover_cd = 0;
    paineis[1][1] = P_GELO;
    por_inimigo(0, E_CANHAO, 2, 1, 100000); inimigos[0].timer = 100000;
    atualizar_luta(dir);
    if (j_col != 1 || j_lin != 1) jogador_ok = 0;
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1;
    por_inimigo(0, E_CANHAO, 2, 1, 100000); inimigos[0].timer = 100000;
    atualizar_luta(vazio);
    if (j_col > 2 || (j_col == 2 && j_lin == 1)) jogador_ok = 0;
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1; paineis[2][1] = P_BURACO;
    atualizar_luta(vazio);
    if (j_col > 2 || paineis[j_col][j_lin] == P_BURACO) jogador_ok = 0;
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; j_col = 1; j_lin = 1; mover_cd = 0;
    atualizar_luta(dir); /* controle: passo livre anda */
    if (j_col != 2 || j_lin != 1) jogador_ok = 0;
    conferir(jogador_ok,
             "jogador nao pisa/escorrega/cai em inimigo ou buraco");
  }

  /* drop nasce em painel alcancavel livre (sem buraco, inimigo,
     lava, outro item ou painel do jogador) e item de coluna
     roubada volta pra area quando ela expira */
  {
    int item_ok = 0;
    for (unsigned s = 1; s < 400 && !item_ok; s++) {
      luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
      spawn_timer = 100000; j_col = 0; j_lin = 1;
      for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
        paineis[c][l] = P_BURACO;
      paineis[0][1] = P_NORMAL; paineis[1][0] = P_NORMAL;
      paineis[2][0] = P_LAVA; paineis[2][1] = P_NORMAL;
      paineis[2][2] = P_NORMAL;
      memset(itens, 0, sizeof itens);
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 2;
      itens[0].chip = -1;
      por_inimigo(1, E_CANHAO, 2, 1, 100000);
      inimigos[1].timer = 100000;
      por_inimigo(0, E_CANHAO, 5, 1, 10);
      rng_estado = s * 2654435761u + 97u;
      dano_inimigo(0, 9999, 0);
      for (int k = 1; k < 6; k++)
        if (itens[k].ativo)
          item_ok = itens[k].col == 1 && itens[k].lin == 0;
    }
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; area_extra = 2; area_timer = 1;
    j_col = 1; j_lin = 1;
    memset(itens, 0, sizeof itens);
    itens[0].ativo = 1; itens[0].col = 4; itens[0].lin = 0;
    itens[0].chip = -1;
    Entrada vazio = {0};
    atualizar_luta(vazio);
    if (!itens[0].ativo || itens[0].col > 2 ||
        paineis[itens[0].col][itens[0].lin] == P_BURACO ||
        (itens[0].col == j_col && itens[0].lin == j_lin))
      item_ok = 0;
    conferir(item_ok,
             "drop nasce alcancavel e volta da coluna roubada");
  }

  /* item ja nascido nao fica preso: painel vira buraco/lava ou
     inimigo pisa no painel exato dele; item livre nao se mexe */
  {
    int preso_ok = 1;
    Entrada vazio = {0};
    for (int caso = 0; caso < 3; caso++) {
      luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
      spawn_timer = 100000; j_col = 0; j_lin = 1;
      memset(itens, 0, sizeof itens);
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 0;
      itens[0].chip = -1;
      if (caso == 0) paineis[2][0] = P_BURACO;
      if (caso == 1) paineis[2][0] = P_LAVA;
      if (caso == 2) {
        por_inimigo(0, E_CANHAO, 2, 0, 100000);
        inimigos[0].timer = 100000;
      }
      atualizar_luta(vazio);
      int c = itens[0].col, l = itens[0].lin;
      if (!itens[0].ativo || c > 2 || paineis[c][l] == P_BURACO ||
          paineis[c][l] == P_LAVA ||
          (c == j_col && l == j_lin)) preso_ok = 0;
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].col == c &&
            inimigos[i].lin == l) preso_ok = 0;
    }
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
    spawn_timer = 100000; j_col = 0; j_lin = 1;
    memset(itens, 0, sizeof itens);
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 0;
    itens[0].chip = -1;
    atualizar_luta(vazio);
    if (!itens[0].ativo || itens[0].col != 2 || itens[0].lin != 0)
      preso_ok = 0;
    conferir(preso_ok, "item preso em buraco/lava/inimigo e resgatado");
  }

  /* mina plantada nao fica presa: nao nasce em buraco (inimigo
     nao pisa la), painel que vira buraco e coluna roubada pela
     area dupla voltam pra painel inimigo pisavel; mina em lava
     e mina livre nao se mexem (inimigo pisa em lava) */
  {
    int mina_presa_ok = 1;
    Entrada vazio = {0};
    for (int caso = 0; caso < 3; caso++) {
      luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
      spawn_timer = 100000; j_col = 1; j_lin = 1;
      memset(minas, 0, sizeof minas);
      if (caso == 0) {
        paineis[3][1] = P_BURACO; /* coluna alvo sem inimigo */
        usar_chip(18); /* MINA OCULTA */
      } else {
        minas[0].ativo = 1; minas[0].timer = 420;
        minas[0].dano = 90; minas[0].lin = 1;
        if (caso == 1) {
          minas[0].col = 4; paineis[4][1] = P_BURACO;
        } else {
          minas[0].col = 3; area_extra = 2; area_timer = 600;
        }
      }
      atualizar_luta(vazio);
      int c = minas[0].col, l = minas[0].lin;
      if (!minas[0].ativo || c <= limite_col_jogador() ||
          paineis[c][l] == P_BURACO)
        mina_presa_ok = 0;
    }
    for (int caso = 0; caso < 2; caso++) {
      luta_limpa(1); etapa = 1; abatidos_v = cota_virus - 1;
      spawn_timer = 100000; j_col = 1; j_lin = 1;
      memset(minas, 0, sizeof minas);
      minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 1;
      minas[0].timer = 420; minas[0].dano = 90;
      if (caso == 0) paineis[4][1] = P_LAVA;
      atualizar_luta(vazio);
      if (!minas[0].ativo || minas[0].col != 4 || minas[0].lin != 1)
        mina_presa_ok = 0;
    }
    conferir(mina_presa_ok,
             "mina presa em buraco/coluna roubada e resgatada");
  }

  /* item/mina na troca de fase: a fase fecha no quadro em que
     a cota bate, sem chance de coletar o drop do ultimo
     inimigo; fragmento, chip novo e mina atravessam pra
     proxima fase em painel valido, jogo novo nao herda nada e
     na fase final o chip novo entra direto na pasta */
  {
    int troca_ok = 1;
    Entrada vazio = {0}, b = {0}; b.b = 1;
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus;
    memset(inimigos, 0, sizeof inimigos);
    memset(itens, 0, sizeof itens);
    memset(minas, 0, sizeof minas);
    itens[0].ativo = 1; itens[0].col = 0; itens[0].lin = 0;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = 30;
    minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 1;
    minas[0].timer = 300; minas[0].dano = 90;
    atualizar_luta(vazio); /* abre a loja */
    memset(&ant, 0, sizeof ant);
    atualizar_loja(b);     /* proxima fase */
    int frag = 0, chip30 = 0;
    for (int k = 0; k < 6; k++) if (itens[k].ativo) {
      int c = itens[k].col, l = itens[k].lin;
      if (c > limite_col_jogador() ||
          paineis[c][l] == P_BURACO || paineis[c][l] == P_LAVA ||
          (c == j_col && l == j_lin)) troca_ok = 0;
      if (itens[k].chip == -1) frag++;
      if (itens[k].chip == 30) chip30++;
    }
    if (estado != T_LUTA || fase != 2 || frag != 1 || chip30 != 1 ||
        chip_tem(30) || !minas[0].ativo ||
        minas[0].timer != 300 || minas[0].dano != 90 ||
        minas[0].col <= limite_col_jogador() ||
        paineis[minas[0].col][minas[0].lin] == P_BURACO)
      troca_ok = 0;
    iniciar_jogo(); /* controle: nada vaza pra partida nova */
    for (int k = 0; k < 6; k++)
      if (itens[k].ativo || minas[k].ativo) troca_ok = 0;
    luta_limpa(TOTAL_FASES); etapa = 1; abatidos_v = cota_virus;
    rei_pendente = 0; /* Rei ja derrotado neste cenario */
    memset(inimigos, 0, sizeof inimigos);
    memset(itens, 0, sizeof itens);
    itens[0].ativo = 1; itens[0].col = 0; itens[0].lin = 0;
    itens[0].chip = 31;
    atualizar_luta(vazio);
    if (estado != T_FIM || !vitoria || !chip_tem(31)) troca_ok = 0;
    conferir(troca_ok,
             "item/mina atravessam a troca de fase sem vazar");
  }

  /* fila/efeitos na troca de fase: recurso pago/ganho ainda
     ativo atravessa a loja com o restante inteiro (o quadro
     da virada nao gasta nada depois da cota completa),
     lentidao limpa e jogo novo nao herda nada */
  {
    int efeitos_ok = 1;
    Entrada vazio = {0}, b = {0}; b.b = 1;
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus;
    memset(inimigos, 0, sizeof inimigos);
    fila_n = 2; fila_chips[0] = 28; fila_chips[1] = 42;
    barreira_hp = 70; reflexo_timer = 321; buster_timer = 654;
    passo_timer = 543; regen_timer = 432; escudo_timer = 210;
    aliado_tipo = 2; aliado_timer = 678;
    area_extra = 1; area_timer = 500;
    custom_medidor = 719; j_lento = 222;
    atualizar_luta(vazio); /* abre a loja */
    memset(&ant, 0, sizeof ant);
    atualizar_loja(b);     /* proxima fase */
    if (estado != T_LUTA || fase != 2 || fila_n != 2 ||
        fila_chips[0] != 28 || fila_chips[1] != 42 ||
        barreira_hp != 70 || reflexo_timer != 321 ||
        buster_timer != 654 || passo_timer != 543 ||
        regen_timer != 432 || escudo_timer != 210 ||
        aliado_tipo != 2 || aliado_timer != 678 ||
        area_extra != 1 || area_timer != 500 ||
        custom_medidor != 719 || j_lento != 0)
      efeitos_ok = 0;
    iniciar_jogo(); /* controle: nada vaza pra partida nova */
    if (fase != 1 || fila_n != 0 || barreira_hp != 0 ||
        reflexo_timer != 0 || buster_timer != 0 ||
        passo_timer != 0 || regen_timer != 0 ||
        escudo_timer != 0 || aliado_tipo != 0 ||
        aliado_timer != 0 || area_extra != 0 ||
        area_timer != 0 || custom_medidor != 0)
      efeitos_ok = 0;
    conferir(efeitos_ok,
             "fila/efeitos atravessam a troca de fase sem vazar");
  }

  /* carga do buster nao atravessa loja/pausa/Custom: soltar o
     B depois nao dispara sozinho; tiros encerram com a arena,
     invulnerabilidade atravessa com o restante e o buster
     normal continua atirando/carregando */
  {
    int carga_ok = 1, tiros_ativos;
    Entrada vazio = {0}, b = {0}, start = {0}, x = {0};
    b.b = 1; start.start = 1; x.x = 1;
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus;
    memset(inimigos, 0, sizeof inimigos);
    carregando = 1; carga = PERSONAGENS[jogador].carga_tempo;
    tiro_cd = 7; mover_cd = 5; j_flash = 6; j_invuln = 40;
    atirar(0, 1, 1, 10, 0, -1); atirar(1, 4, 1, 10, 0, -1);
    atualizar_luta(b); /* fecha a fase, abre a loja */
    memset(&ant, 0, sizeof ant);
    atualizar_loja(b); /* B: proxima fase */
    tiros_ativos = 0;
    for (int i = 0; i < 32; i++) tiros_ativos += tiros[i].ativo != 0;
    if (estado != T_LUTA || fase != 2 || carregando || carga ||
        tiro_cd || mover_cd || j_flash || j_invuln != 40 ||
        tiros_ativos)
      carga_ok = 0;
    atualizar_luta(vazio); /* soltar o B nao dispara */
    for (int i = 0; i < 32; i++) if (tiros[i].ativo) carga_ok = 0;
    /* B de sair da loja segurado e solto na luta: sem tiro */
    luta_limpa(1); etapa = 1; abatidos_v = cota_virus;
    memset(inimigos, 0, sizeof inimigos);
    atualizar_luta(vazio);
    memset(&ant, 0, sizeof ant);
    atualizar_loja(b); atualizar_luta(b); atualizar_luta(vazio);
    for (int i = 0; i < 32; i++) if (tiros[i].ativo) carga_ok = 0;
    /* pausa e Custom cancelam a carga */
    luta_limpa(1); etapa = 0; abatidos_f = 0;
    carregando = 1; carga = PERSONAGENS[jogador].carga_tempo;
    atualizar_luta(start); estado = T_LUTA;
    memset(&ant, 0, sizeof ant);
    atualizar_luta(vazio);
    for (int i = 0; i < 32; i++) if (tiros[i].ativo) carga_ok = 0;
    luta_limpa(1); etapa = 0; abatidos_f = 0; custom_medidor = 720;
    carregando = 1; carga = PERSONAGENS[jogador].carga_tempo;
    atualizar_luta(x); confirmar_custom();
    memset(&ant, 0, sizeof ant);
    atualizar_luta(vazio);
    for (int i = 0; i < 32; i++) if (tiros[i].ativo) carga_ok = 0;
    /* controle: toque atira, segurar carrega */
    luta_limpa(1); etapa = 0; abatidos_f = 0;
    atualizar_luta(vazio); atualizar_luta(b); atualizar_luta(vazio);
    tiros_ativos = 0;
    for (int i = 0; i < 32; i++) tiros_ativos += tiros[i].ativo != 0;
    if (tiros_ativos != 1) carga_ok = 0;
    luta_limpa(1); etapa = 0; abatidos_f = 0;
    atualizar_luta(vazio);
    for (int i = 0; i < PERSONAGENS[jogador].carga_tempo + 2; i++)
      atualizar_luta(b);
    atualizar_luta(vazio);
    if (!tiros[0].ativo || tiros[0].tipo != 2) carga_ok = 0;
    conferir(carga_ok,
             "carga do buster nao vaza de loja/pausa/Custom");
  }

  /* botoes segurados fora da luta nao disparam ao voltar (tudo
     pelo motor_frame, dono do ant): A de comprar nao vira
     chip, X/Y/L/R/direcional/START segurados na
     loja/pausa/Custom nao disparam, pose/tremor zeram na fase
     nova e particula da arena nao atravessa a loja; aperto
     novo continua funcionando */
  {
    int botoes_ok = 1;
    Entrada vazio = {0}, a = {0}, ab = {0}, b = {0}, x = {0},
            y = {0}, xy = {0}, xyb = {0}, lr = {0}, lrs = {0},
            l = {0}, start = {0}, ylr = {0}, ylrs = {0},
            xb = {0}, xs = {0}, baixo = {0}, baixos = {0};
    a.a = 1; ab.a = 1; ab.b = 1; b.b = 1; x.x = 1; y.y = 1;
    xy.x = 1; xy.y = 1; xyb.x = 1; xyb.y = 1; xyb.b = 1;
    lr.l = 1; lr.r = 1; lrs.l = 1; lrs.r = 1; lrs.start = 1;
    l.l = 1; start.start = 1;
    ylr.y = 1; ylr.l = 1; ylr.r = 1; ylrs = ylr; ylrs.start = 1;
    xb.x = 1; xb.b = 1; xs.x = 1; xs.start = 1;
    baixo.baixo = 1; baixos.baixo = 1; baixos.start = 1;
    /* A de comprar/confirmar segurado */
    luta_limpa(1); spawn_timer = 100000;
    fila_chips[0] = 5; fila_chips[1] = 9; fila_n = 2;
    etapa = 1; abatidos_v = cota_virus;
    motor_frame(vazio); /* fecha a fase, abre a loja */
    moedas = 5000; loja_sel = 12;
    motor_frame(a); motor_frame(vazio); motor_frame(a); /* compra */
    motor_frame(ab); /* sai segurando o A */
    motor_frame(a); motor_frame(a);
    if (estado != T_LUTA || fila_n != 2 || fila_chips[0] != 5)
      botoes_ok = 0;
    motor_frame(vazio); motor_frame(a); /* aperto novo usa */
    if (fila_n != 1) botoes_ok = 0;
    /* X/Y segurados na loja, L/R segurados no Custom */
    luta_limpa(1); spawn_timer = 100000;
    especial_medidor = 100; custom_medidor = 720;
    etapa = 1; abatidos_v = cota_virus;
    motor_frame(vazio);
    motor_frame(xy); motor_frame(xyb);
    motor_frame(xy); motor_frame(xy);
    if (estado != T_LUTA || especial_medidor != 100) botoes_ok = 0;
    motor_frame(vazio); motor_frame(y);
    if (especial_medidor != 0) botoes_ok = 0;
    motor_frame(vazio); motor_frame(x);
    if (estado != T_CUSTOM) botoes_ok = 0;
    mao_chip[0] = 5; mao_chip[1] = 9;
    mao_sel[0] = 1; mao_sel[1] = 1;
    mao_sel[2] = mao_sel[3] = mao_sel[4] = 0;
    motor_frame(lr); motor_frame(lrs); /* confirma segurando L/R */
    motor_frame(lr); motor_frame(lr);
    if (fila_n != 2 || fila_chips[0] != 5) botoes_ok = 0;
    motor_frame(vazio); motor_frame(l);
    if (fila_chips[0] != 9) botoes_ok = 0;
    /* pausa: Y/L/R segurados, X abre a loja e nao reabre */
    luta_limpa(1); spawn_timer = 100000;
    especial_medidor = 100; custom_medidor = 720;
    fila_chips[0] = 5; fila_chips[1] = 9; fila_n = 2;
    j_ataque = 10; j_movendo = 10; tremor = 5;
    motor_frame(start);
    motor_frame(ylr); motor_frame(ylr);
    if (j_ataque != 10 || j_movendo != 10 || tremor != 5)
      botoes_ok = 0; /* pose/tremor congelam na pausa */
    motor_frame(ylrs); motor_frame(ylr); motor_frame(ylr);
    if (estado != T_LUTA || especial_medidor != 100 ||
        fila_chips[0] != 5)
      botoes_ok = 0;
    motor_frame(vazio); motor_frame(start); motor_frame(vazio);
    motor_frame(x); /* X da pausa: loja */
    motor_frame(xb); motor_frame(x); /* volta segurando o X */
    if (estado != T_PAUSA) botoes_ok = 0;
    motor_frame(xs); motor_frame(x); motor_frame(x);
    if (estado != T_LUTA) botoes_ok = 0;
    /* direcional/START segurados na loja */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus;
    motor_frame(vazio);
    motor_frame(baixo); motor_frame(baixos);
    motor_frame(baixos); motor_frame(baixos);
    if (estado != T_LUTA || j_lin != 1) botoes_ok = 0;
    motor_frame(vazio); motor_frame(baixo);
    if (j_lin != 2) botoes_ok = 0;
    /* pose/tremor/particula no fechamento da fase */
    luta_limpa(1); spawn_timer = 100000;
    j_ataque = 12; j_movendo = 12; tremor = 7;
    explodir(200, 120, COR(255, 220, 90), 10);
    etapa = 1; abatidos_v = cota_virus;
    motor_frame(vazio); motor_frame(b); /* loja -> fase 2 */
    if (estado != T_LUTA || fase != 2 || j_ataque || j_movendo ||
        tremor)
      botoes_ok = 0;
    for (int i = 0; i < 96; i++) if (particulas[i].ativo)
      botoes_ok = 0;
    conferir(botoes_ok,
             "botao segurado fora da luta nao dispara ao voltar");
  }

  /* apertos simultaneos: uma acao de tela por quadro; cancelar
     vence confirmar, navegar nao confirma o item novo junto e
     desistir (SELECT) nunca vence START/X na pausa */
  {
    int sim_ok = 1;
    Entrada vazio = {0}, a = {0}, sa = {0}, da = {0}, ba = {0};
    Entrada xs = {0}, xsel = {0}, ssel = {0}, as = {0}, ab = {0};
    a.a = 1; sa.select = 1; sa.a = 1; da.dir = 1; da.a = 1;
    ba.baixo = 1; ba.a = 1; xs.x = 1; xs.start = 1;
    xsel.x = 1; xsel.select = 1; ssel.start = 1; ssel.select = 1;
    as.a = 1; as.start = 1; ab.a = 1; ab.b = 1;
    estado = T_SELECAO; pers_sel = 0; memset(&ant, 0, sizeof ant);
    motor_frame(sa);
    if (estado != T_TITULO) sim_ok = 0;
    estado = T_SELECAO; pers_sel = 0; memset(&ant, 0, sizeof ant);
    motor_frame(da);
    if (estado != T_SELECAO || pers_sel != 1) sim_ok = 0;
    motor_frame(vazio); motor_frame(a);
    if (estado != T_LUTA || jogador != 1) sim_ok = 0;
    estado = T_TITULO; menu_sel = 0; memset(&ant, 0, sizeof ant);
    motor_frame(ba);
    if (estado != T_TITULO || menu_sel != 1) sim_ok = 0;
    luta_limpa(1); spawn_timer = 100000; estado = T_PAUSA;
    motor_frame(xs);
    if (estado != T_LUTA) sim_ok = 0;
    luta_limpa(1); spawn_timer = 100000; estado = T_PAUSA;
    motor_frame(xsel);
    if (estado != T_LOJA || loja_volta != T_PAUSA) sim_ok = 0;
    luta_limpa(1); spawn_timer = 100000; estado = T_PAUSA;
    motor_frame(ssel);
    if (estado != T_LUTA) sim_ok = 0;
    luta_limpa(1); spawn_timer = 100000; custom_medidor = 720;
    motor_frame(xs);
    if (estado != T_CUSTOM) sim_ok = 0;
    mao_chip[0] = 5; mao_chip[1] = 9; mao_cursor = 0;
    mao_sel[0] = mao_sel[1] = mao_sel[2] = mao_sel[3] = mao_sel[4] = 0;
    memset(&ant, 0, sizeof ant);
    motor_frame(da);
    if (estado != T_CUSTOM || mao_cursor != 1 || mao_sel[1]) sim_ok = 0;
    motor_frame(vazio); motor_frame(as);
    if (estado != T_CUSTOM || !mao_sel[1]) sim_ok = 0;
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus;
    motor_frame(vazio); /* loja entre fases */
    moedas = 5000; loja_sel = 13; /* 12 ja comprado acima */
    memset(&ant, 0, sizeof ant);
    motor_frame(ba);
    if (estado != T_LOJA || loja_sel != 14 || loja_confirmando)
      sim_ok = 0;
    motor_frame(vazio); loja_sel = 13; motor_frame(ab);
    if (estado != T_LUTA || chip_tem(13) || moedas != 5000) sim_ok = 0;
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus;
    motor_frame(vazio);
    moedas = 5000; loja_sel = 13; memset(&ant, 0, sizeof ant);
    motor_frame(a); motor_frame(vazio); motor_frame(ab);
    if (estado != T_LOJA || loja_confirmando || chip_tem(13) ||
        moedas != 5000)
      sim_ok = 0;
    conferir(sim_ok, "aperto simultaneo faz uma acao de tela so");
  }

  /* apertos simultaneos dentro da luta: A+Y gasta chip e
     especial uma vez cada (segurar nao dobra), L/R+A gira a
     fila e usa o chip da frente nova, oposto se cancela e
     diagonal bloqueada tenta um eixo de cada vez */
  {
    int luta_ok = 1;
    Entrada ay = {0}, la = {0}, lra = {0}, cb = {0}, ed = {0};
    Entrada db = {0};
    ay.a = 1; ay.y = 1; la.l = 1; la.a = 1;
    lra.l = 1; lra.r = 1; lra.a = 1;
    cb.cima = 1; cb.baixo = 1; ed.esq = 1; ed.dir = 1;
    db.dir = 1; db.baixo = 1;
    luta_limpa(1); spawn_timer = 100000;
    por_inimigo(0, E_FANTASMA, 3, 1, 1000);
    inimigos[0].timer = 100000;
    fila_chips[0] = 4; fila_chips[1] = 9; fila_n = 2;
    j_hp = 4000; especial_medidor = 100;
    motor_frame(ay); motor_frame(ay); /* segundo quadro segurando */
    /* especial gastou os 100 e o acerto devolveu +4 */
    if (j_hp != 4080 || fila_n != 1 || especial_medidor != 4 ||
        inimigos[0].hp != 880)
      luta_ok = 0;
    luta_limpa(1); spawn_timer = 100000;
    fila_chips[0] = 5; fila_chips[1] = 9; fila_chips[2] = 13;
    fila_n = 3;
    motor_frame(la);
    if (ultimo_chip != 9 || fila_n != 2 || fila_chips[0] != 13 ||
        fila_chips[1] != 5)
      luta_ok = 0;
    luta_limpa(1); spawn_timer = 100000;
    fila_chips[0] = 5; fila_chips[1] = 9; fila_chips[2] = 13;
    fila_n = 3;
    motor_frame(lra); /* L+R juntos giram uma vez so */
    if (ultimo_chip != 9 || fila_n != 2) luta_ok = 0;
    luta_limpa(1); spawn_timer = 100000;
    j_col = 1; j_lin = 1; mover_cd = 0;
    motor_frame(cb);
    if (j_col != 1 || j_lin != 1) luta_ok = 0;
    luta_limpa(1); spawn_timer = 100000;
    j_col = 1; j_lin = 1; mover_cd = 0;
    motor_frame(ed);
    if (j_col != 1 || j_lin != 1) luta_ok = 0;
    luta_limpa(1); spawn_timer = 100000;
    for (int c = 0; c < 6; c++) for (int l2 = 0; l2 < 3; l2++)
      paineis[c][l2] = P_NORMAL;
    j_col = 1; j_lin = 1; mover_cd = 0;
    paineis[2][2] = P_BURACO; /* diagonal fechada */
    motor_frame(db);
    if (j_col != 2 || j_lin != 1) luta_ok = 0;
    luta_limpa(1); spawn_timer = 100000;
    for (int c = 0; c < 6; c++) for (int l2 = 0; l2 < 3; l2++)
      paineis[c][l2] = P_NORMAL;
    j_col = 1; j_lin = 1; mover_cd = 0;
    paineis[2][2] = P_BURACO; paineis[2][1] = P_BURACO;
    motor_frame(db);
    if (j_col != 1 || j_lin != 2) luta_ok = 0;
    luta_limpa(1); spawn_timer = 100000;
    for (int c = 0; c < 6; c++) for (int l2 = 0; l2 < 3; l2++)
      paineis[c][l2] = P_NORMAL;
    j_col = 2; j_lin = 1; mover_cd = 0; /* borda da area */
    motor_frame(db);
    if (j_col != 2 || j_lin != 2) luta_ok = 0;
    conferir(luta_ok,
             "aperto simultaneo na luta nao perde nem dobra acao");
  }

  /* B solto junto de X/START/A/Y e golpe que fecha a fase
     com outro recurso junto: tiro carregado nao se perde, o
     primeiro B ao voltar vale, B segurado de dentro do
     Custom nao carrega sozinho e recurso nenhum gasta depois
     da etapa/fase ganha (nem no quadro seguinte ao tiro/mina
     que fechou) */
  {
    int fim_ok = 1;
    Entrada vazio = {0}, b = {0}, x = {0}, start = {0};
    Entrada ay = {0}, yx = {0}, sb = {0};
    b.b = 1; x.x = 1; start.start = 1;
    ay.a = 1; ay.y = 1; yx.y = 1; yx.x = 1;
    sb.start = 1; sb.b = 1;
    /* B solto+X: tiro sai, Custom abre, B ao voltar carrega */
    luta_limpa(1); motor_frame(vazio); spawn_timer = 100000;
    por_inimigo(0, E_FANTASMA, 4, 1, 1000);
    inimigos[0].timer = 100000;
    for (int i = 0; i < PERSONAGENS[jogador].carga_tempo + 2; i++)
      motor_frame(b);
    custom_medidor = 720;
    motor_frame(x); /* solta o B e aperta X */
    if (estado != T_CUSTOM || !tiros[0].ativo || tiros[0].tipo != 2)
      fim_ok = 0;
    motor_frame(vazio); motor_frame(start); motor_frame(b);
    if (!carregando) fim_ok = 0;
    for (int i = 0; i < 12; i++) motor_frame(b);
    motor_frame(vazio);
    for (int i = 0; i < 40; i++) motor_frame(vazio);
    if (inimigos[0].hp != 940) fim_ok = 0; /* carga 55 + toque 5 */
    /* B apertado no Custom e segurado ao voltar nao carrega */
    luta_limpa(1); motor_frame(vazio); spawn_timer = 100000;
    custom_medidor = 720;
    motor_frame(x); motor_frame(b); motor_frame(sb);
    for (int i = 0; i < 5; i++) motor_frame(b);
    if (carregando) fim_ok = 0;
    motor_frame(vazio);
    for (int i = 0; i < 32; i++) if (tiros[i].ativo) fim_ok = 0;
    /* A fecha a fase+Y: especial nao gasta a toa */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 4, 1, 50);
    fila_chips[0] = 5; fila_chips[1] = 9; fila_n = 2;
    especial_medidor = 100;
    memset(&ant, 0, sizeof ant);
    motor_frame(ay);
    if (estado != T_LOJA || fila_n != 1 || especial_medidor != 100)
      fim_ok = 0;
    /* A fecha a etapa+Y: especial fica pros virus */
    luta_limpa(1); spawn_timer = 100000;
    abatidos_f = cota_fantasmas - 1;
    por_inimigo(0, E_FANTASMA, 4, 1, 50);
    fila_chips[0] = 5; fila_n = 1; especial_medidor = 100;
    memset(&ant, 0, sizeof ant);
    motor_frame(ay);
    if (estado != T_LUTA || etapa != 1 || especial_medidor != 100)
      fim_ok = 0;
    /* Y fecha a fase+X: Custom nao abre, barra atravessa */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 3, 1, 100);
    fila_chips[0] = 9; fila_n = 1;
    especial_medidor = 100; custom_medidor = 720;
    memset(&ant, 0, sizeof ant);
    motor_frame(yx);
    if (estado != T_LOJA || pend_custom_medidor != 720 || fila_n != 1)
      fim_ok = 0;
    /* tiro fecha: no quadro seguinte A+Y nao gastam */
    luta_limpa(1); motor_frame(vazio); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 3, 1, 5);
    inimigos[0].timer = 100000;
    fila_chips[0] = 4; fila_n = 1; j_hp = 1000;
    especial_medidor = 100;
    motor_frame(b); motor_frame(vazio);
    for (int i = 0; i < 60 && inimigos[0].ativo; i++)
      motor_frame(vazio);
    motor_frame(ay);
    if (estado != T_LOJA || j_hp != 2666 || fila_n != 1 ||
        especial_medidor != 100)
      fim_ok = 0;
    /* mina fecha no mesmo quadro+A+Y: nada gasta */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 4, 1, 50);
    minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 1;
    minas[0].timer = 300; minas[0].dano = 90;
    fila_chips[0] = 4; fila_chips[1] = 9; fila_n = 2; j_hp = 1000;
    especial_medidor = 100;
    memset(&ant, 0, sizeof ant);
    motor_frame(ay);
    if (estado != T_LOJA || j_hp != 2666 || fila_n != 2 ||
        especial_medidor != 100)
      fim_ok = 0;
    conferir(fim_ok,
             "B solto e golpe que fecha nao perdem nem gastam a toa");
  }

  /* dano depois do fim no mesmo quadro: quem fecha primeiro
     vence -- depois da queda nada acerta/ganha/age, e cota
     completa antes do dano letal fecha a fase sem derrubar */
  {
    int fim_ok = 1;
    Entrada vazio = {0};
    /* tiro derruba; chip em voo nao mata o ultimo depois */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 4, 1, 40);
    inimigos[0].timer = 100000;
    j_hp = 10; moedas = 100; pontuacao = 0; especial_medidor = 37;
    tiros[0] = (Tiro){.ativo = 1, .dono = 1, .dano = 20,
                      .x = j_x + 10, .y = j_y - 20, .vx = -4.2f,
                      .lin = 1, .alvo = -1};
    tiros[1] = (Tiro){.ativo = 1, .dono = 0, .dano = 40, .tipo = 3,
                      .x = inimigos[0].x - 10,
                      .y = inimigos[0].y - 20, .vx = 5.2f,
                      .lin = 1, .alvo = -1};
    motor_frame(vazio);
    if (estado != T_FIM || vitoria || !inimigos[0].ativo ||
        inimigos[0].hp != 40 || moedas != 100 || pontuacao != 0 ||
        abatidos_v != cota_virus - 1 || especial_medidor != 37)
      fim_ok = 0;
    /* chip fecha a cota; tiro e ladrao depois nao pegam */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 4, 1, 40);
    inimigos[0].timer = 100000;
    j_hp = 10; moedas = 100;
    tiros[0] = (Tiro){.ativo = 1, .dono = 0, .dano = 40, .tipo = 3,
                      .x = inimigos[0].x - 10,
                      .y = inimigos[0].y - 20, .vx = 5.2f,
                      .lin = 1, .alvo = -1};
    tiros[1] = (Tiro){.ativo = 1, .dono = 1, .dano = 20,
                      .x = j_x + 10, .y = j_y - 20, .vx = -4.2f,
                      .lin = 1, .alvo = -1};
    tiros[2] = (Tiro){.ativo = 1, .dono = 1, .dano = 15, .tipo = 13,
                      .x = j_x + 10, .y = j_y - 20, .vx = -3.6f,
                      .lin = 1, .alvo = -1};
    motor_frame(vazio);
    if (estado != T_LUTA || j_hp != 10 || moedas != 125) fim_ok = 0;
    motor_frame(vazio);
    if (estado != T_LOJA || moedas != 265) fim_ok = 0;
    /* espada derruba; seguintes nao atiram/curam/envenenam */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = 0; moedas = 100;
    por_inimigo(0, E_ESPADA, 2, 1, 1000);
    inimigos[0].estado = 1; inimigos[0].timer = 1;
    por_inimigo(1, E_CANHAO, 4, 1, 1000); inimigos[1].timer = 1;
    por_inimigo(2, E_CURANDEIRO, 5, 0, 1000); inimigos[2].timer = 1;
    por_inimigo(3, E_CANHAO, 5, 2, 100); inimigos[3].hp_max = 1000;
    inimigos[3].timer = 100000;
    por_inimigo(4, E_CANHAO, 4, 2, 8);
    inimigos[4].veneno = 46; inimigos[4].timer = 100000;
    j_hp = 10;
    motor_frame(vazio);
    for (int i = 0; i < 32; i++)
      if (tiros[i].ativo && tiros[i].dono == 1) fim_ok = 0;
    if (estado != T_FIM || inimigos[3].hp != 100 ||
        !inimigos[4].ativo || inimigos[4].hp != 8 || moedas != 100)
      fim_ok = 0;
    /* bomba viva conta pra cota e explode: cota fecha antes
       do dano; sem fechar (outro vivo), derruba normal */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1; moedas = 100;
    por_inimigo(0, E_EXPLOSIVO, 2, 1, 70);
    inimigos[0].estado = 4; inimigos[0].timer = 1;
    j_hp = 10;
    motor_frame(vazio);
    if (estado != T_LUTA || j_hp != 10 || moedas != 100) fim_ok = 0;
    motor_frame(vazio);
    if (estado != T_LOJA || moedas != 240) fim_ok = 0;
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 2; moedas = 100;
    por_inimigo(0, E_EXPLOSIVO, 2, 1, 70);
    inimigos[0].estado = 4; inimigos[0].timer = 1;
    por_inimigo(1, E_CANHAO, 4, 1, 1000);
    inimigos[1].timer = 100000;
    j_hp = 10;
    motor_frame(vazio);
    if (estado != T_FIM || vitoria ||
        abatidos_v != cota_virus - 1) fim_ok = 0;
    /* mina fecha no topo; lava do jogador nao derruba */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1; moedas = 100;
    por_inimigo(0, E_CANHAO, 4, 1, 50);
    inimigos[0].timer = 100000;
    minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 1;
    minas[0].timer = 300; minas[0].dano = 90;
    paineis[j_col][j_lin] = P_LAVA; quadro = 44;
    j_hp = 5;
    motor_frame(vazio);
    if (estado != T_LOJA || j_hp != 1671 || moedas != 265)
      fim_ok = 0;
    /* veneno fecha a cota; tiro em voo nao derruba */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1; moedas = 100;
    por_inimigo(0, E_CANHAO, 4, 1, 8);
    inimigos[0].veneno = 46; inimigos[0].timer = 100000;
    j_hp = 10;
    tiros[0] = (Tiro){.ativo = 1, .dono = 1, .dano = 20,
                      .x = j_x + 10, .y = j_y - 20, .vx = -4.2f,
                      .lin = 1, .alvo = -1};
    motor_frame(vazio);
    if (estado != T_LUTA || j_hp != 10 || moedas != 125) fim_ok = 0;
    motor_frame(vazio);
    if (estado != T_LOJA) fim_ok = 0;
    /* reflexo mata o ultimo no golpe que derrubaria */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1; moedas = 100;
    por_inimigo(0, E_CANHAO, 4, 1, 10);
    inimigos[0].timer = 100000;
    j_hp = 10; reflexo_timer = 100;
    tiros[0] = (Tiro){.ativo = 1, .dono = 1, .dano = 20,
                      .x = j_x + 10, .y = j_y - 20, .vx = -4.2f,
                      .lin = 1, .alvo = -1};
    motor_frame(vazio);
    if (estado != T_LUTA || j_hp != 10 || moedas != 125) fim_ok = 0;
    motor_frame(vazio);
    if (estado != T_LOJA) fim_ok = 0;
    conferir(fim_ok,
             "dano depois do fim no mesmo quadro nao conta");
  }

  /* cadeia depois do fim: dreno/ima/eco que fecham a cota
     nao curam nem ganham depois do golpe que fechou, e no
     quadro entre a cota completa e a virada nada gasta,
     cura ou ganha (aliado/regen/mina/barra atravessam
     inteiros, item nao coleta, buster nao dispara) */
  {
    int cadeia_ok = 1;
    Entrada vazio = {0}, a = {0}, dir = {0};
    a.a = 1; dir.dir = 1;
    /* dreno mata o ultimo da cota: sem cura depois */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 3, 1, 50); inimigos[0].timer = 100000;
    j_hp = 1000; moedas = 100; dano_na_fase = 0;
    fila_chips[0] = 35; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a);
    if (estado != T_LOJA || j_hp != 2666 || moedas != 265)
      cadeia_ok = 0;
    /* ima idem: sem as +50 depois (eco repetindo, idem) */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 4, 1, 30); inimigos[0].timer = 100000;
    j_hp = 1000; moedas = 100; dano_na_fase = 0; ultimo_chip = 47;
    fila_chips[0] = 46; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a);
    if (estado != T_LOJA || moedas != 265) cadeia_ok = 0;
    /* controle: dreno/ima sem fechar curam/ganham normal */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 3, 1, 50); inimigos[0].timer = 100000;
    por_inimigo(1, E_CANHAO, 5, 0, 1000); inimigos[1].timer = 100000;
    j_hp = 1000; moedas = 100;
    fila_chips[0] = 35; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a);
    if (estado != T_LUTA || j_hp != 1025) cadeia_ok = 0;
    /* virada: efeitos atravessam inteiros, nada ticka */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus;
    memset(inimigos, 0, sizeof inimigos);
    j_hp = 1000; moedas = 100; dano_na_fase = 0;
    aliado_tipo = 1; aliado_timer = 1; escudo_timer = 1;
    regen_timer = 31; custom_medidor = 100;
    minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 1;
    minas[0].timer = 1; minas[0].dano = 90;
    memset(&ant, 0, sizeof ant);
    motor_frame(vazio);
    if (estado != T_LOJA || j_hp != 2666 ||
        pend_aliado_timer != 1 || pend_escudo_timer != 1 ||
        pend_regen_timer != 31 || pend_custom_medidor != 100 ||
        !minas_pendentes[0].ativo || minas_pendentes[0].timer != 1)
      cadeia_ok = 0;
    /* virada: item nao coleta, buster nao dispara */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus;
    memset(inimigos, 0, sizeof inimigos);
    j_hp = 1000; moedas = 100; dano_na_fase = 0;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    carregando = 1; carga = PERSONAGENS[jogador].carga_tempo;
    memset(&ant, 0, sizeof ant);
    motor_frame(dir);
    if (estado != T_LOJA || j_hp != 2666 || j_col != 1 ||
        !itens_pendentes[0].ativo || tiros[0].ativo)
      cadeia_ok = 0;
    /* aliado atira no quadro da queda: nao acerta depois */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 1; abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 4, 1, 40); inimigos[0].timer = 100000;
    j_hp = 10; moedas = 100; aliado_tipo = 1; aliado_timer = 56;
    tiros[0] = (Tiro){.ativo = 1, .dono = 1, .dano = 20,
                      .x = j_x + 10, .y = j_y - 20, .vx = -4.2f,
                      .lin = 1, .alvo = -1};
    memset(&ant, 0, sizeof ant);
    motor_frame(vazio);
    if (estado != T_FIM || !inimigos[0].ativo ||
        inimigos[0].hp != 40 || moedas != 100)
      cadeia_ok = 0;
    conferir(cadeia_ok,
             "cadeia depois do fim nao ganha, cura nem gasta");
  }

  /* virada de etapa 0 -> 1 com coisas em voo: tiro guiado
     cujo alvo morreu nao troca de alvo pro virus que reusa
     o slot (nem ganha moedas/pontos/cota nele), mas mina,
     lava e tiro lento atravessam e valem no recem-nascido,
     e veneno/congela morrem com o fantasma */
  {
    int virada_ok = 1;
    Entrada vazio = {0}, a = {0};
    a.a = 1;
    /* missil guiado no ultimo fantasma, trovao derruba ele
       com o missil subindo em voo: alvo morre, missil perde
       o alvo e encerra sem acertar o virus do slot reusado */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 0; abatidos_f = cota_fantasmas - 1; abatidos_v = 0;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 1; j_lin = 2; j_x = centro_x(1); j_y = centro_y(2);
    j_hp = 1000; moedas = 100; pontuacao = 0;
    por_inimigo(0, E_FANTASMA, 2, 0, 30); inimigos[0].timer = 100000;
    fila_chips[0] = 10; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a); /* MISSIL guiado */
    for (int i = 0; i < 6; i++) motor_frame(vazio);
    fila_chips[0] = 5; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a); /* TROVAO fecha os fantasmas */
    if (etapa != 1 || moedas != 112) virada_ok = 0;
    motor_frame(vazio);
    if (!tiros[0].ativo || tiros[0].alvo != -1) virada_ok = 0;
    escudo_timer = 100000;
    for (int i = 0; i < 400; i++) motor_frame(vazio);
    if (abatidos_v != 0 || moedas != 112 || pontuacao != 100)
      virada_ok = 0;
    /* controle: missil guiado acerta o alvo vivo normal */
    luta_limpa(1); spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    por_inimigo(0, E_FANTASMA, 4, 1, 200); inimigos[0].timer = 100000;
    fila_chips[0] = 10; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a);
    for (int i = 0; i < 80; i++) motor_frame(vazio);
    if (!inimigos[0].ativo || inimigos[0].hp != 150) virada_ok = 0;
    /* mina atravessa e explode no virus recem-nascido */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 0; abatidos_f = cota_fantasmas - 1; abatidos_v = 0;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    memset(minas, 0, sizeof minas);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    moedas = 100;
    por_inimigo(0, E_FANTASMA, 5, 0, 30); inimigos[0].timer = 100000;
    minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 1;
    minas[0].timer = 420; minas[0].dano = 90;
    fila_chips[0] = 5; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a); /* vira a etapa */
    for (int c = 3; c < 6; c++) for (int l = 0; l < 3; l++)
      if (c != 4 || l != 1) paineis[c][l] = P_BURACO;
    for (int i = 0; i < 60; i++) motor_frame(vazio);
    if (inimigos[0].ativo) {
      inimigos[0].tipo = E_CANHAO;
      inimigos[0].hp = inimigos[0].hp_max = 200;
      inimigos[0].timer = 100000;
    }
    for (int i = 0; i < 3; i++) motor_frame(vazio);
    if (minas[0].ativo || inimigos[0].hp != 110 || moedas != 112)
      virada_ok = 0;
    /* veneno fecha os fantasmas; virus nasce limpo e a lava
       do painel atravessa queimando ele */
    luta_limpa(1); spawn_timer = 100000;
    etapa = 0; abatidos_f = cota_fantasmas - 1; abatidos_v = 0;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    moedas = 100;
    por_inimigo(0, E_FANTASMA, 4, 1, 8); inimigos[0].timer = 100000;
    inimigos[0].veneno = 46; inimigos[0].congela = 200;
    paineis[4][1] = P_LAVA;
    motor_frame(vazio); motor_frame(vazio);
    if (etapa != 1 || moedas != 112) virada_ok = 0;
    for (int c = 3; c < 6; c++) for (int l = 0; l < 3; l++)
      if (c != 4 || l != 1) paineis[c][l] = P_BURACO;
    for (int i = 0; i < 70; i++) motor_frame(vazio);
    if (inimigos[0].ativo) {
      inimigos[0].tipo = E_CANHAO;
      inimigos[0].hp = inimigos[0].hp_max = 200;
      inimigos[0].timer = 100000;
    }
    if (!inimigos[0].ativo || inimigos[0].veneno != 0 ||
        inimigos[0].congela != 0) virada_ok = 0;
    for (int i = 0; i < 70; i++) motor_frame(vazio);
    if (inimigos[0].hp >= 200 || moedas != 112 || abatidos_v != 0)
      virada_ok = 0;
    conferir(virada_ok,
             "virada de etapa: guiado sem alvo, mina/lava valem");
  }

  /* identidade de slot: morte solta as referencias na hora.
     Perfurante que derrubou um inimigo acerta 1x o
     recem-nascido que reusar o slot na linha dele (antes o
     bit `acertou` do morto fazia ele atravessar ileso), e
     guiado (missil/aliado) cujo alvo morre com o slot
     reusado no mesmo quadro nao troca de alvo pro
     recem-nascido. Reflexo nao guarda referencia: devolve
     no vivo mais perto. */
  {
    int slot_ok = 1;
    Entrada vazio = {0}, a = {0};
    a.a = 1;
    /* FOGO derruba o slot 0 na coluna 3; nasce outro no
       slot 0 na coluna 5, mesma linha, chama ainda em voo */
    luta_limpa(1);
    etapa = 0; abatidos_f = 0; abatidos_v = 0;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    por_inimigo(0, E_FANTASMA, 3, 1, 40); inimigos[0].timer = 100000;
    for (int c = 3; c < 6; c++) for (int l = 0; l < 3; l++)
      if (c != 5 || l != 1) paineis[c][l] = P_BURACO;
    spawn_timer = 14;
    fila_chips[0] = 6; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a); /* FOGO perfurante */
    for (int i = 0; i < 30; i++) {
      motor_frame(vazio);
      if (inimigos[0].ativo && inimigos[0].col == 5 &&
          inimigos[0].lin == 1) {
        inimigos[0].hp = inimigos[0].hp_max = 200;
        inimigos[0].timer = 100000;
        break;
      }
    }
    if (!inimigos[0].ativo || inimigos[0].col != 5 || moedas != 112)
      slot_ok = 0;
    for (int i = 0; i < 60; i++) motor_frame(vazio);
    if (inimigos[0].hp != 130 || moedas != 112 || abatidos_f != 1)
      slot_ok = 0;
    /* missil guiado: mina mata o alvo e o slot e reusado no
       mesmo quadro, antes do loop dos tiros */
    luta_limpa(1);
    etapa = 0; abatidos_f = 0; abatidos_v = 0;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    memset(minas, 0, sizeof minas);
    j_col = 1; j_lin = 2; j_x = centro_x(1); j_y = centro_y(2);
    j_hp = 1000; moedas = 100; spawn_timer = 100000;
    por_inimigo(0, E_FANTASMA, 4, 0, 30); inimigos[0].timer = 100000;
    fila_chips[0] = 10; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a); /* MISSIL guiado */
    for (int i = 0; i < 5; i++) motor_frame(vazio);
    minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 0;
    minas[0].timer = 420; minas[0].dano = 90;
    for (int c = 3; c < 6; c++) for (int l = 0; l < 3; l++)
      if (c != 5 || l != 1) paineis[c][l] = P_BURACO;
    spawn_timer = 1;
    motor_frame(vazio); /* mina mata e nasce outro no slot */
    if (!inimigos[0].ativo || inimigos[0].col != 5 ||
        tiros[0].alvo != -1 || moedas != 112) slot_ok = 0;
    if (inimigos[0].ativo) {
      inimigos[0].hp = inimigos[0].hp_max = 200;
      inimigos[0].timer = 100000;
    }
    for (int i = 0; i < 200; i++) motor_frame(vazio);
    if (inimigos[0].hp != 200 || moedas != 112 || abatidos_f != 1)
      slot_ok = 0;
    /* aliado guiado idem, recem-nascido fora da linha reta */
    luta_limpa(1);
    etapa = 0; abatidos_f = 0; abatidos_v = 0;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    memset(minas, 0, sizeof minas);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    por_inimigo(0, E_FANTASMA, 4, 0, 30); inimigos[0].timer = 100000;
    minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 0;
    minas[0].timer = 420; minas[0].dano = 90;
    for (int c = 3; c < 6; c++) for (int l = 0; l < 3; l++)
      if (c != 5 || l != 2) paineis[c][l] = P_BURACO;
    spawn_timer = 1;
    aliado_tipo = 1; aliado_timer = 56;
    motor_frame(vazio); /* aliado atira, mina mata, nasce outro */
    if (!inimigos[0].ativo || inimigos[0].col != 5 ||
        tiros[0].alvo != -1 || moedas != 112) slot_ok = 0;
    if (inimigos[0].ativo) {
      inimigos[0].hp = inimigos[0].hp_max = 200;
      inimigos[0].timer = 100000;
    }
    aliado_tipo = 0; aliado_timer = 0;
    for (int i = 0; i < 200; i++) motor_frame(vazio);
    if (inimigos[0].hp != 200 || moedas != 112) slot_ok = 0;
    /* reflexo: o mais perto morre de veneno no quadro em
       que a espada ataca; devolve na espada viva */
    luta_limpa(1);
    etapa = 1; abatidos_v = 0; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    por_inimigo(0, E_CANHAO, 3, 1, 8); inimigos[0].timer = 100000;
    inimigos[0].veneno = 46;
    por_inimigo(1, E_ESPADA, 2, 1, 200);
    inimigos[1].estado = 1; inimigos[1].timer = 1;
    reflexo_timer = 600;
    motor_frame(vazio);
    if (inimigos[0].ativo || inimigos[1].hp != 170 || j_hp != 970)
      slot_ok = 0;
    conferir(slot_ok,
             "identidade de slot: perfurante acerta, guiado nao troca");
  }

  /* acao instantanea no quadro da morte: quem morre de lava
     no quadro da acao nao age neste quadro (curandeiro nao
     cura, invocador/rei nao chama nem atira, bomba viva nao
     explode contando a cota 2x, espada nao golpeia), igual
     ao veneno, que ja parava. ECO sem alvo nao ganha/cura e
     fechando a cota nao ganha o extra depois do fim. */
  {
    int morto_ok = 1;
    Entrada vazio = {0}, a = {0};
    a.a = 1;
    /* curandeiro morto de lava nao cura; vivo cura (controle) */
    luta_limpa(1);
    etapa = 1; abatidos_v = 0; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    por_inimigo(0, E_CURANDEIRO, 4, 1, 6); inimigos[0].timer = 1;
    por_inimigo(1, E_CANHAO, 5, 1, 200);
    inimigos[1].hp = 100; inimigos[1].timer = 100000;
    paineis[4][1] = P_LAVA;
    quadro = 59; motor_frame(vazio); /* tick de lava */
    if (inimigos[0].ativo || inimigos[1].hp != 100 ||
        moedas != 140 || abatidos_v != 1) morto_ok = 0;
    luta_limpa(1);
    etapa = 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    por_inimigo(0, E_CURANDEIRO, 4, 1, 80); inimigos[0].timer = 1;
    por_inimigo(1, E_CANHAO, 5, 1, 200);
    inimigos[1].hp = 100; inimigos[1].timer = 100000;
    motor_frame(vazio);
    if (inimigos[1].hp != 140) morto_ok = 0;
    /* rei morto de lava sendo o ultimo da cota nao atira nem
       chama depois do fim; bomba viva idem, sem contar 2x */
    luta_limpa(1);
    etapa = 1; abatidos_v = cota_virus - 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    por_inimigo(0, E_REI, 4, 1, 6); inimigos[0].timer = 1;
    paineis[4][1] = P_LAVA;
    quadro = 59; motor_frame(vazio);
    if (inimigos[0].ativo || inimigos_vivos() != 0 ||
        moedas != 1100 || abatidos_v != cota_virus ||
        !etapa_completa()) morto_ok = 0;
    for (int i = 0; i < 32; i++)
      if (tiros[i].ativo && tiros[i].dono == 1) morto_ok = 0;
    luta_limpa(1);
    etapa = 1; abatidos_v = 0; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    por_inimigo(0, E_EXPLOSIVO, 3, 1, 6); inimigos[0].timer = 1;
    inimigos[0].estado = 4;
    paineis[3][1] = P_LAVA;
    quadro = 59; motor_frame(vazio);
    if (inimigos[0].ativo || abatidos_v != 1 || j_hp != 1000 ||
        moedas != 135) morto_ok = 0;
    /* eco de dreno sem alvo nao cura; eco de ima fechando a
       cota nao ganha as +50 depois do fim */
    luta_limpa(1);
    etapa = 1; abatidos_v = 0; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    j_hp = j_hp_max = 1000; j_hp = 500; moedas = 100;
    por_inimigo(0, E_CANHAO, 4, 0, 200); inimigos[0].timer = 100000;
    ultimo_chip = 35; /* DRENO VITAL */
    fila_chips[0] = 46; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a); /* ECO sem alvo na linha */
    if (j_hp != 500 || inimigos[0].hp != 200 || moedas != 100)
      morto_ok = 0;
    luta_limpa(1);
    etapa = 1; abatidos_v = cota_virus - 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    j_hp = 1000; moedas = 100; dano_na_fase = 0;
    por_inimigo(0, E_CANHAO, 4, 1, 30); inimigos[0].timer = 100000;
    ultimo_chip = 47; /* IMA MOEDAS */
    fila_chips[0] = 46; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a); /* ECO fecha a cota */
    if (estado != T_LOJA || moedas != 100 + 25 + 140) morto_ok = 0;
    conferir(morto_ok,
             "morto de lava nao age, eco sem alvo nao ganha");
  }

  /* recem-nascido no mesmo quadro: onda nascia antes do
     loop dos inimigos e ja levava timer/lava no nascimento;
     filho de invocador/rei so levava se o slot livre viesse
     depois do pai (mesmo nascimento, hp/timer diferentes
     pela ordem do slot). Nascimento so vale no loop do
     quadro seguinte, igual pra todos; mina explode nele no
     quadro seguinte e tiro em voo acerta nele no mesmo. */
  {
    int nasceu_ok = 1;
    Entrada vazio = {0};
    /* onda em lava no tick: hp/timer de nascimento intactos,
       timer decrementa no quadro seguinte */
    luta_limpa(1);
    etapa = 1; abatidos_v = 0;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    memset(minas, 0, sizeof minas);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    for (int c = 3; c < 6; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[5][0] = P_NORMAL; paineis[4][1] = P_LAVA;
    spawn_timer = 1; rng_estado = 1; quadro = 59;
    motor_frame(vazio);
    if (!inimigos[0].ativo || inimigos[0].hp != 80 ||
        inimigos[0].timer != 118 || moedas != 100) nasceu_ok = 0;
    spawn_timer = 100000;
    motor_frame(vazio);
    if (inimigos[0].hp != 80 || inimigos[0].timer != 117)
      nasceu_ok = 0;
    /* rei chama em lava: filho igual nos dois slots */
    for (int caso = 0; caso < 2; caso++) {
      luta_limpa(1);
      etapa = 1; abatidos_v = 0; spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(minas, 0, sizeof minas);
      j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
      j_hp = 1000; moedas = 100;
      for (int c = 3; c < 6; c++) for (int l = 0; l < 3; l++)
        paineis[c][l] = P_BURACO;
      paineis[5][0] = P_NORMAL; paineis[4][1] = P_LAVA;
      por_inimigo(caso, E_REI, 5, 0, 900);
      inimigos[caso].timer = 1;
      rng_estado = 4; quadro = 59;
      motor_frame(vazio);
      int filho = 1 - caso;
      if (!inimigos[filho].ativo || inimigos[filho].hp != 80 ||
          inimigos[filho].timer != 104 || moedas != 100)
        nasceu_ok = 0;
    }
    /* mina plantada explode no recem-nascido no quadro
       seguinte; tiro perfurante em voo acerta no mesmo */
    luta_limpa(1);
    etapa = 1; abatidos_v = 0;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    memset(minas, 0, sizeof minas);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    for (int c = 3; c < 6; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[5][0] = P_NORMAL; paineis[4][1] = P_NORMAL;
    minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 1;
    minas[0].timer = 420; minas[0].dano = 30;
    spawn_timer = 1; rng_estado = 1; quadro = 59;
    motor_frame(vazio);
    if (inimigos[0].hp != 80 || !minas[0].ativo) nasceu_ok = 0;
    spawn_timer = 100000;
    motor_frame(vazio);
    if (inimigos[0].hp != 50 || minas[0].ativo) nasceu_ok = 0;
    luta_limpa(1);
    etapa = 1; abatidos_v = 0;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    memset(minas, 0, sizeof minas);
    j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    for (int c = 3; c < 6; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[5][0] = P_NORMAL; paineis[4][1] = P_NORMAL;
    tiros[0].ativo = 1; tiros[0].dono = 0; tiros[0].tipo = 2;
    tiros[0].dano = 10; tiros[0].alvo = -1;
    tiros[0].x = centro_x(4) - 5; tiros[0].y = centro_y(1) - 20;
    tiros[0].vx = 5; tiros[0].vy = 0;
    spawn_timer = 1; rng_estado = 1; quadro = 59;
    motor_frame(vazio);
    if (!inimigos[0].ativo || inimigos[0].hp != 70 ||
        moedas != 100) nasceu_ok = 0;
    conferir(nasceu_ok,
             "recem-nascido espera o quadro seguinte, mina/tiro valem");
  }

  /* tiro recem-nascido no mesmo quadro (medido 2026-12-27
     09:04, sem defeito): todo tiro anda exatamente um passo
     no quadro do nascimento, igual pra inimigo, aliado,
     chip e buster, independente do slot, e nenhum acerta
     no nascimento nem a queima-roupa (separacao minima de
     um painel contra raio 17/20). O mais rapido do jogador
     (canhao vx 8) acerta no nascimento+1, o do inimigo
     (rei vx -6) no +2; sair da linha no +1 nao basta contra
     o rei pelo j_y suave, recuar no +1 e sair depois evita.
     Tiro nascido na virada de etapa anda e atravessa sem
     ganhar fora de hora; no fechamento da fase e na queda
     do jogador ele congela sem acertar depois do fim. */
  {
    int tiro_ok = 1;
    Entrada vazio = {0}, a = {0}, cima = {0}, esq = {0};
    a.a = 1; cima.cima = 1; esq.esq = 1;
    /* inimigo a queima-roupa: nasce 209, anda pra 204.8,
       acerta so no nascimento+4; reagir no +1 evita */
    luta_limpa(1);
    etapa = 1; abatidos_v = 0; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    memset(minas, 0, sizeof minas);
    j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
    j_hp = 1000; moedas = 100; aliado_tipo = 0; aliado_timer = 0;
    por_inimigo(0, E_CANHAO, 3, 1, 1000); inimigos[0].timer = 1;
    motor_frame(vazio);
    if (!tiros[0].ativo || fabsf(tiros[0].x - 204.8f) > 0.05f ||
        j_hp != 1000) tiro_ok = 0;
    for (int i = 0; i < 3; i++) motor_frame(vazio);
    if (j_hp != 1000) tiro_ok = 0;
    motor_frame(vazio);
    if (j_hp != 980) tiro_ok = 0;
    luta_limpa(1);
    etapa = 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
    j_hp = 1000; moedas = 100; mover_cd = 0;
    por_inimigo(0, E_CANHAO, 3, 1, 1000); inimigos[0].timer = 1;
    motor_frame(vazio);
    motor_frame(cima);
    for (int i = 0; i < 10; i++) motor_frame(vazio);
    if (j_lin != 0 || j_hp != 1000) tiro_ok = 0;
    /* rei, tiro inimigo mais rapido (semente 5: canhao):
       nasce 209, anda pra 203, acerta no +2; vertical no +1
       nao basta, recuar no +1 e sair da linha evita */
    luta_limpa(1);
    etapa = 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
    j_hp = 1000; moedas = 100; mover_cd = 0;
    por_inimigo(0, E_REI, 3, 1, 1000); inimigos[0].timer = 1;
    rng_estado = 5;
    motor_frame(vazio);
    if (tiros[0].tipo != 3 || fabsf(tiros[0].x - 203.0f) > 0.05f ||
        j_hp != 1000) tiro_ok = 0;
    motor_frame(vazio);
    if (j_hp != 1000) tiro_ok = 0;
    motor_frame(vazio);
    if (j_hp != 970) tiro_ok = 0;
    luta_limpa(1);
    etapa = 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
    j_hp = 1000; moedas = 100; mover_cd = 0;
    por_inimigo(0, E_REI, 3, 1, 1000); inimigos[0].timer = 1;
    rng_estado = 5;
    motor_frame(vazio);
    motor_frame(esq);
    for (int i = 0; i < 6; i++) motor_frame(vazio);
    motor_frame(cima);
    for (int i = 0; i < 10; i++) motor_frame(vazio);
    if (j_col != 1 || j_lin != 0 || j_hp != 1000) tiro_ok = 0;
    /* aliado torre e chip canhao (vx 8): nascem 191, andam
       pra 199 sem acertar, acertam no nascimento+1 */
    luta_limpa(1);
    etapa = 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    por_inimigo(0, E_CANHAO, 3, 1, 1000); inimigos[0].timer = 100000;
    aliado_tipo = 2; aliado_timer = 56;
    motor_frame(vazio);
    if (tiros[0].tipo != 3 || fabsf(tiros[0].x - 199.0f) > 0.05f ||
        inimigos[0].hp != 1000) tiro_ok = 0;
    motor_frame(vazio);
    if (inimigos[0].hp != 970) tiro_ok = 0;
    luta_limpa(1);
    etapa = 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
    j_hp = 1000; moedas = 100; aliado_tipo = 0; aliado_timer = 0;
    por_inimigo(0, E_CANHAO, 3, 1, 1000); inimigos[0].timer = 100000;
    fila_chips[0] = 0; fila_n = 1; memset(&ant, 0, sizeof ant);
    motor_frame(a); /* CANHAO */
    if (tiros[0].tipo != 3 || fabsf(tiros[0].x - 199.0f) > 0.05f ||
        inimigos[0].hp != 1000 || fila_n != 0) tiro_ok = 0;
    motor_frame(vazio);
    if (inimigos[0].hp != 960) tiro_ok = 0;
    /* buster (controle): resposta imediata na mesma regra,
       nasce 191, anda pra 196.2, acerta no nascimento+2 */
    luta_limpa(1);
    etapa = 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    por_inimigo(0, E_CANHAO, 3, 1, 1000); inimigos[0].timer = 100000;
    carregando = 1; carga = 0; tiro_cd = 0; b_espera_soltar = 0;
    motor_frame(vazio);
    if (tiros[0].tipo != 0 || fabsf(tiros[0].x - 196.2f) > 0.05f ||
        inimigos[0].hp != 1000) tiro_ok = 0;
    motor_frame(vazio);
    if (inimigos[0].hp != 1000) tiro_ok = 0;
    motor_frame(vazio);
    if (inimigos[0].hp != 995) tiro_ok = 0;
    /* virada de etapa: aliado atira e a mina fecha a cota;
       o tiro anda no quadro da virada e atravessa sem
       ganhar fora de hora */
    luta_limpa(1);
    etapa = 0; abatidos_f = cota_fantasmas - 1;
    spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    memset(minas, 0, sizeof minas);
    j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    por_inimigo(0, E_FANTASMA, 4, 1, 30); inimigos[0].timer = 100000;
    minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 1;
    minas[0].timer = 420; minas[0].dano = 90;
    aliado_tipo = 2; aliado_timer = 56;
    motor_frame(vazio);
    if (etapa != 1 || !tiros[0].ativo ||
        fabsf(tiros[0].x - 199.0f) > 0.05f || moedas != 112)
      tiro_ok = 0;
    for (int i = 0; i < 31; i++) motor_frame(vazio);
    if (tiros[0].ativo || moedas != 112 || etapa != 1) tiro_ok = 0;
    /* fechamento da fase e queda: tiro nascido congela sem
       acertar nem ganhar depois do fim */
    luta_limpa(1);
    etapa = 1; abatidos_v = cota_virus - 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    memset(minas, 0, sizeof minas);
    j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
    j_hp = 1000; moedas = 100;
    por_inimigo(0, E_CANHAO, 4, 1, 30); inimigos[0].timer = 100000;
    minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 1;
    minas[0].timer = 420; minas[0].dano = 90;
    aliado_tipo = 2; aliado_timer = 56;
    motor_frame(vazio);
    if (estado != T_LOJA || fabsf(tiros[0].x - 191.0f) > 0.05f ||
        moedas != 265) tiro_ok = 0;
    luta_limpa(1);
    etapa = 1; abatidos_v = 0; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    memset(minas, 0, sizeof minas);
    j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
    j_hp = 10; moedas = 100;
    por_inimigo(0, E_ESPADA, 3, 1, 1000);
    inimigos[0].estado = 1; inimigos[0].timer = 1;
    aliado_tipo = 2; aliado_timer = 56;
    motor_frame(vazio);
    if (estado != T_FIM || fabsf(tiros[0].x - 191.0f) > 0.05f ||
        inimigos[0].hp != 1000 || moedas != 100) tiro_ok = 0;
    conferir(tiro_ok,
             "tiro recem-nascido anda 1 passo, sem acerto no nascimento");
  }

  /* ordem de resolucao dos tiros (medido 2026-12-27 10:04):
     o loop resolvia por slot, nao por idade -- tiro novo em
     slot livre baixo passava na frente de tiro velho em slot
     alto, e quem acertava primeiro (invulnerabilidade, cota
     completa, teia/roubo depois do fim, ganho depois da
     queda) dependia do reuso de slot. Agora resolve por
     carimbo de disparo: quem atirou antes resolve antes,
     esteja no slot que estiver. */
  {
    int ordem_ok = 1;
    Entrada vazio = {0};
    /* velho fraco no slot 5, novo forte no slot 0: entra o 10 */
    for (int volta = 0; volta < 2; volta++) {
      luta_limpa(1);
      etapa = 1; abatidos_v = 0; spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(minas, 0, sizeof minas);
      j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
      j_hp = 1000; j_invuln = 0; escudo_timer = 0;
      barreira_hp = 0; reflexo_timer = 0; moedas = 100;
      aliado_tipo = 0; aliado_timer = 0;
      int dano_velho = volta ? 40 : 10, dano_novo = volta ? 10 : 40;
      for (int i = 0; i < 5; i++) atirar(0, 0, 0, 1, 0, -1);
      atirar(1, 3, 1, dano_velho, 0, -1); /* cai no slot 5 */
      for (int i = 0; i < 5; i++) tiros[i].ativo = 0;
      atirar(1, 3, 1, dano_novo, 0, -1);  /* ocupa o slot 0 */
      if (!tiros[5].ativo || !tiros[0].ativo) ordem_ok = 0;
      tiros[5].x = tiros[0].x = j_x + 10;
      tiros[5].y = tiros[0].y = j_y - 20;
      tiros[5].vx = tiros[0].vx = -4.2f;
      tiros[5].vy = tiros[0].vy = 0;
      motor_frame(vazio);
      if (j_hp != 1000 - dano_velho) ordem_ok = 0;
    }
    /* tiro velho do jogador fecha a cota: teia nova nao pega;
       teia velha pega antes do tiro novo fechar */
    for (int volta = 0; volta < 2; volta++) {
      luta_limpa(1);
      etapa = 1; abatidos_v = cota_virus - 1;
      spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(minas, 0, sizeof minas);
      j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
      j_hp = 1000; j_invuln = 0; escudo_timer = 0;
      barreira_hp = 0; reflexo_timer = 0; j_lento = 0;
      moedas = 100; aliado_tipo = 0; aliado_timer = 0;
      por_inimigo(0, E_CANHAO, 4, 1, 10);
      for (int i = 0; i < 5; i++) atirar(0, 0, 0, 1, 0, -1);
      if (volta == 0) atirar(0, 3, 1, 40, 3, -1);
      else atirar(1, 3, 1, 10, 12, -1);
      for (int i = 0; i < 5; i++) tiros[i].ativo = 0;
      if (volta == 0) atirar(1, 3, 1, 10, 12, -1);
      else atirar(0, 3, 1, 40, 3, -1);
      int s_jog = volta == 0 ? 5 : 0, s_teia = volta == 0 ? 0 : 5;
      tiros[s_jog].x = inimigos[0].x - 10;
      tiros[s_jog].y = inimigos[0].y - 20;
      tiros[s_jog].vx = 5.2f; tiros[s_jog].vy = 0;
      tiros[s_teia].x = j_x + 10; tiros[s_teia].y = j_y - 20;
      tiros[s_teia].vx = -4.2f; tiros[s_teia].vy = 0;
      motor_frame(vazio);
      if (moedas != 125 || abatidos_v != cota_virus) ordem_ok = 0;
      if (volta == 0 && (j_hp != 1000 || j_lento != 0)) ordem_ok = 0;
      if (volta == 1 && (j_hp != 990 || j_lento != 300)) ordem_ok = 0;
    }
    conferir(ordem_ok, "tiros resolvem por idade, nao pelo slot");
  }

  /* ordem das minas e dos itens (medido 2026-12-27 11:04):
     mina que fechava a cota nao impedia o passo de coletar
     fragmento/chip/drop depois do fim no mesmo quadro, e a
     segunda mina gastava depois do fechamento em vez de
     atravessar inteira; duas minas no mesmo painel, quem
     explodia era a do slot baixo, nao a plantada antes.
     Agora mina resolve por carimbo de plantio, depois do
     fim nada coleta/gasta e o efeito legitimo atravessa. */
  {
    int minas_ok = 1;
    Entrada vazio = {0}, dir = {0};
    dir.dir = 1;
    /* mina fecha a cota: fragmento nao coleta depois */
    luta_limpa(1);
    etapa = 1; abatidos_v = cota_virus - 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(minas, 0, sizeof minas);
    memset(itens, 0, sizeof itens);
    j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
    j_x = centro_x(1); j_y = centro_y(1);
    moedas = 100; dano_na_fase = 0; mover_cd = 0;
    aliado_tipo = 0; aliado_timer = 0;
    por_inimigo(0, E_CANHAO, 4, 1, 10); inimigos[0].timer = 100000;
    usar_chip(18); /* mina no painel do inimigo */
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    memset(&ant, 0, sizeof ant);
    motor_frame(dir);
    if (estado != T_LOJA || j_hp != 833 || moedas != 265 ||
        j_col != 1 || !itens_pendentes[0].ativo ||
        itens_pendentes[0].chip != -1)
      minas_ok = 0;
    /* duas minas: velha no slot 2 fecha, nova no slot 0
       atravessa inteira; idades trocadas, nenhuma atravessa;
       mesmo painel, a velha explode e a recompensa e uma so */
    for (int volta = 0; volta < 3; volta++) {
      luta_limpa(1);
      etapa = 1; spawn_timer = 100000;
      abatidos_v = volta < 2 ? cota_virus - 1 : 0;
      memset(inimigos, 0, sizeof inimigos);
      memset(minas, 0, sizeof minas);
      memset(itens, 0, sizeof itens);
      j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
      j_x = centro_x(1); j_y = centro_y(1); j_invuln = 0;
      moedas = 100; dano_na_fase = 0;
      aliado_tipo = 0; aliado_timer = 0;
      por_inimigo(0, E_CANHAO, 4, 1, 10); inimigos[0].timer = 100000;
      /* plantio de verdade: descartaveis ocupam 0/1, velha
         cai no slot 2, descartaveis somem, nova ocupa o 0 */
      int vc = volta == 1 ? 5 : 4, vl = volta == 1 ? 0 : 1;
      int nc = volta == 0 ? 5 : 4, nl = volta == 0 ? 0 : 1;
      usar_chip(18); usar_chip(18);
      j_lin = vl; inimigos[0].col = vc; inimigos[0].lin = vl;
      usar_chip(18); /* velha, slot 2 */
      minas[0].ativo = 0; minas[1].ativo = 0;
      j_lin = nl; inimigos[0].col = nc; inimigos[0].lin = nl;
      usar_chip(18); /* nova, slot 0 */
      j_lin = 1; inimigos[0].col = 4; inimigos[0].lin = 1;
      inimigos[0].x = centro_x(4); inimigos[0].y = centro_y(1);
      if (!minas[2].ativo || !minas[0].ativo) minas_ok = 0;
      if (volta == 0) minas[0].timer = 1;  /* nova expirando */
      if (volta == 1) minas[2].timer = 1;  /* velha expirando */
      if (volta == 2) minas[2].timer = 300;
      memset(&ant, 0, sizeof ant);
      motor_frame(vazio);
      int np = 0, pt = -1;
      for (int k = 0; k < 6; k++) if (minas_pendentes[k].ativo) {
        np++; pt = minas_pendentes[k].timer;
      }
      if (volta == 0 && (estado != T_LOJA || moedas != 265 ||
                         np != 1 || pt != 1))
        minas_ok = 0;
      if (volta == 1 && (estado != T_LOJA || moedas != 265 || np != 0))
        minas_ok = 0;
      if (volta == 2 && (moedas != 125 || abatidos_v != 1 ||
                         j_hp != 500 || j_invuln != 0 ||
                         minas[2].ativo || !minas[0].ativo ||
                         minas[0].timer != 419))
        minas_ok = 0;
    }
    conferir(minas_ok,
             "minas por idade, item nao coleta depois do fim");
  }

  /* resto do quadro pos-mina e drop com chao cheio (medido
     2026-12-27 12:04): area expirando, barra enchendo,
     buster solto/segurado, L girando a fila, buraco se
     recuperando e resgate resolviam depois que a mina
     fechava a cota, gastando/ganhando depois do fim em
     vez de atravessar inteiros ou esperar o quadro
     seguinte da virada; e o drop sorteado com os 6 itens
     no chao se perdia quando a coleta do mesmo quadro
     liberava um slot so depois da morte pela mina (o
     chip que matava depois da coleta dropava normal).
     Agora depois do fim nada gasta/ganha e o drop adiado
     nasce no slot que a coleta liberou, sem virar setimo
     item quando nenhum slot libera. */
  {
    int resto_ok = 1;
    Entrada vazio = {0}, dir = {0}, aperta_l = {0};
    dir.dir = 1; aperta_l.l = 1;
    /* fechamento: area/barra/buster/L nao resolvem depois */
    luta_limpa(1);
    etapa = 1; abatidos_v = cota_virus - 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(minas, 0, sizeof minas);
    memset(itens, 0, sizeof itens);
    memset(tiros, 0, sizeof tiros);
    j_hp = 500; j_hp_max = 1000; j_col = 3; j_lin = 1;
    j_x = centro_x(3); j_y = centro_y(1);
    moedas = 100; dano_na_fase = 0; mover_cd = 0; tiro_cd = 0;
    aliado_tipo = 0; aliado_timer = 0;
    area_extra = 1; area_timer = 1; custom_medidor = 719;
    carregando = 1; carga = 45; b_espera_soltar = 0;
    fila_chips[0] = 5; fila_chips[1] = 9; fila_chips[2] = 12;
    fila_n = 3;
    por_inimigo(0, E_CANHAO, 4, 1, 10); inimigos[0].timer = 100000;
    usar_chip(18); /* mina no painel do inimigo */
    itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 0;
    itens[0].chip = -1;
    memset(&ant, 0, sizeof ant); ant.b = 1;
    motor_frame(aperta_l);
    int tiros_n = 0;
    for (int i = 0; i < 32; i++) if (tiros[i].ativo) tiros_n++;
    if (estado != T_LOJA || j_col != 3 ||
        pend_area_extra != 1 || pend_area_timer != 1 ||
        pend_custom_medidor != 719 || tiros_n != 0 ||
        tiro_cd != 0 || carregando != 1 || carga != 45 ||
        pend_fila_n != 3 || pend_fila_chips[0] != 5 ||
        pend_fila_chips[1] != 9 || pend_fila_chips[2] != 12 ||
        !itens_pendentes[0].ativo ||
        itens_pendentes[0].col != 3 || itens_pendentes[0].lin != 0)
      resto_ok = 0;
    /* virada: area e buster esperam o quadro seguinte */
    luta_limpa(1);
    etapa = 0; abatidos_f = cota_fantasmas - 1;
    spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(minas, 0, sizeof minas);
    memset(itens, 0, sizeof itens);
    memset(tiros, 0, sizeof tiros);
    j_hp = 500; j_hp_max = 1000; j_col = 3; j_lin = 1;
    j_x = centro_x(3); j_y = centro_y(1);
    moedas = 100; dano_na_fase = 0; mover_cd = 0; tiro_cd = 0;
    aliado_tipo = 0; aliado_timer = 0;
    area_extra = 1; area_timer = 1;
    carregando = 1; carga = 45; b_espera_soltar = 0;
    fila_n = 0;
    por_inimigo(0, E_FANTASMA, 4, 1, 10); inimigos[0].timer = 100000;
    usar_chip(18);
    memset(&ant, 0, sizeof ant); ant.b = 1;
    motor_frame(vazio);
    tiros_n = 0;
    for (int i = 0; i < 32; i++) if (tiros[i].ativo) tiros_n++;
    if (etapa != 1 || j_col != 3 || area_extra != 1 ||
        area_timer != 1 || tiros_n != 0 || carga != 45)
      resto_ok = 0;
    motor_frame(vazio);
    tiros_n = 0;
    for (int i = 0; i < 32; i++) if (tiros[i].ativo) tiros_n++;
    if (j_col != 2 || area_extra != 0 || area_timer != 0 ||
        tiros_n != 1 || carga != 0 || tiro_cd != 9)
      resto_ok = 0;
    /* drop com 6 itens: coleta do mesmo quadro libera o
       slot depois da morte pela mina, o drop nasce nele;
       no fechamento nenhum slot libera e nao ha setimo */
    for (int volta = 0; volta < 2; volta++) {
      luta_limpa(1);
      etapa = 1; spawn_timer = 100000;
      abatidos_v = volta == 0 ? 0 : cota_virus - 1;
      memset(inimigos, 0, sizeof inimigos);
      memset(minas, 0, sizeof minas);
      memset(itens, 0, sizeof itens);
      memset(tiros, 0, sizeof tiros);
      j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
      j_x = centro_x(1); j_y = centro_y(1); j_invuln = 0;
      moedas = 100; dano_na_fase = 0; mover_cd = 0;
      aliado_tipo = 0; aliado_timer = 0;
      area_extra = 0; area_timer = 0; fila_n = 0;
      por_inimigo(0, E_CANHAO, 4, 1, 10); inimigos[0].timer = 100000;
      if (volta == 0) {
        por_inimigo(1, E_CANHAO, 5, 0, 1000);
        inimigos[1].timer = 100000;
      }
      usar_chip(18);
      const int pos[6][2] = {{2,1},{0,0},{1,0},{2,0},{0,2},{1,2}};
      for (int k = 0; k < 6; k++) {
        itens[k].ativo = 1; itens[k].col = pos[k][0];
        itens[k].lin = pos[k][1]; itens[k].chip = -1;
      }
      rng_estado = 79; /* fragmento sorteado na morte */
      memset(&ant, 0, sizeof ant);
      motor_frame(dir);
      int itens_n = 0, pend_n = 0;
      for (int k = 0; k < 6; k++) {
        if (itens[k].ativo) itens_n++;
        if (itens_pendentes[k].ativo) pend_n++;
      }
      if (volta == 0 && (estado != T_LUTA || j_hp != 530 ||
                         moedas != 125 || j_col != 2 ||
                         itens_n != 6))
        resto_ok = 0;
      if (volta == 1 && (estado != T_LOJA || j_hp != 833 ||
                         moedas != 265 || j_col != 1 ||
                         pend_n != 6))
        resto_ok = 0;
    }
    conferir(resto_ok,
             "resto do quadro nao gasta, drop nasce no slot");
  }

  /* fila de drop adiado e comeco do quadro (medido
     2026-12-27 13:04, sem defeito): duas mortes antes do
     passo com um slot so liberado pela coleta -- nasce o
     drop de quem morreu primeiro (fragmento ou chip,
     numa cruz so ou em duas minas com a primeira morte
     no slot alto) e o segundo perde pro teto, sem virar
     setimo item; chip conhecido pisado com a fila cheia
     nao libera slot (drop adiado nao nasce e o chip fica
     no chao), com vaga na fila coleta e o drop nasce.
     Comeco do quadro antes das minas: aliado atirando,
     regen curando e escudo/reflexo/buster/passo tickando
     antes da mina fechar a cota resolvem antes do fim --
     o restante atravessa pendente/na virada igual ao
     quadro sem fechamento (55/30/1/1/1/1, e zerado na
     beira 1 -> 0), a cura fica e o tiro do aliado nao
     ganha depois do fim. Sementes do sorteio: 3 = sortes
     0,2 e 442 = 1,0 na cruz; 167 = 0,2 e 4 = 1,0 nas
     duas minas; 79 = fragmento de uma morte so. */
  {
    int fila_ok = 1;
    Entrada vazio = {0}, dir = {0};
    dir.dir = 1;
    const int pos[6][2] = {{2,1},{0,0},{1,0},{2,0},{0,2},{1,2}};
    /* duas mortes na cruz da mina, um slot da coleta */
    for (int volta = 0; volta < 2; volta++) {
      luta_limpa(1);
      etapa = 1; abatidos_v = 0; spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(minas, 0, sizeof minas);
      memset(itens, 0, sizeof itens);
      memset(tiros, 0, sizeof tiros);
      j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
      j_x = centro_x(1); j_y = centro_y(1); j_invuln = 0;
      moedas = 100; dano_na_fase = 0; mover_cd = 0;
      aliado_tipo = 0; aliado_timer = 0; fila_n = 0;
      por_inimigo(0, E_CANHAO, 4, 1, 10); inimigos[0].timer = 100000;
      por_inimigo(1, E_CANHAO, 4, 0, 10); inimigos[1].timer = 100000;
      por_inimigo(2, E_CANHAO, 5, 2, 1000); inimigos[2].timer = 100000;
      usar_chip(18);
      for (int k = 0; k < 6; k++) {
        itens[k].ativo = 1; itens[k].col = pos[k][0];
        itens[k].lin = pos[k][1]; itens[k].chip = -1;
      }
      rng_estado = volta == 0 ? 3 : 442;
      memset(&ant, 0, sizeof ant);
      motor_frame(dir);
      int itens_n = 0;
      for (int k = 0; k < 6; k++) if (itens[k].ativo) itens_n++;
      if (estado != T_LUTA || j_hp != 530 || moedas != 150 ||
          j_col != 2 || itens_n != 6 || !itens[0].ativo ||
          (volta == 0 ? itens[0].chip != -1 : itens[0].chip < 0) ||
          drops_adiados_n != 0)
        fila_ok = 0;
    }
    /* duas minas: primeira morte no slot alto manda igual */
    for (int volta = 0; volta < 2; volta++) {
      luta_limpa(1);
      etapa = 1; abatidos_v = 0; spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(minas, 0, sizeof minas);
      memset(itens, 0, sizeof itens);
      memset(tiros, 0, sizeof tiros);
      j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
      j_x = centro_x(1); j_y = centro_y(1); j_invuln = 0;
      moedas = 100; dano_na_fase = 0; mover_cd = 0;
      aliado_tipo = 0; aliado_timer = 0; fila_n = 0;
      por_inimigo(1, E_CANHAO, 4, 1, 10); inimigos[1].timer = 100000;
      por_inimigo(0, E_CANHAO, 5, 0, 10); inimigos[0].timer = 100000;
      por_inimigo(2, E_CANHAO, 5, 2, 1000); inimigos[2].timer = 100000;
      usar_chip(18); /* velha em (4,1), mata o slot 1 */
      j_lin = 0; j_y = centro_y(0);
      usar_chip(18); /* nova em (5,0), mata o slot 0 */
      j_lin = 1; j_y = centro_y(1);
      for (int k = 0; k < 6; k++) {
        itens[k].ativo = 1; itens[k].col = pos[k][0];
        itens[k].lin = pos[k][1]; itens[k].chip = -1;
      }
      rng_estado = volta == 0 ? 167 : 4;
      memset(&ant, 0, sizeof ant);
      motor_frame(dir);
      int itens_n = 0;
      for (int k = 0; k < 6; k++) if (itens[k].ativo) itens_n++;
      if (j_hp != 530 || moedas != 150 || itens_n != 6 ||
          !itens[0].ativo ||
          (volta == 0 ? itens[0].chip != -1 : itens[0].chip < 0))
        fila_ok = 0;
    }
    /* chip conhecido com fila cheia nao libera slot;
       com vaga coleta e o drop adiado nasce */
    for (int volta = 0; volta < 2; volta++) {
      luta_limpa(1);
      etapa = 1; abatidos_v = 0; spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(minas, 0, sizeof minas);
      memset(itens, 0, sizeof itens);
      memset(tiros, 0, sizeof tiros);
      j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
      j_x = centro_x(1); j_y = centro_y(1); j_invuln = 0;
      moedas = 100; dano_na_fase = 0; mover_cd = 0;
      aliado_tipo = 0; aliado_timer = 0;
      por_inimigo(0, E_CANHAO, 4, 1, 10); inimigos[0].timer = 100000;
      por_inimigo(1, E_CANHAO, 5, 2, 1000); inimigos[1].timer = 100000;
      usar_chip(18);
      for (int k = 0; k < 6; k++) {
        itens[k].ativo = 1; itens[k].col = pos[k][0];
        itens[k].lin = pos[k][1]; itens[k].chip = -1;
      }
      itens[0].chip = 0; /* conhecido, no destino do passo */
      fila_chips[0] = 1; fila_chips[1] = 2; fila_chips[2] = 3;
      fila_chips[3] = 4; fila_chips[4] = 5;
      fila_n = volta == 0 ? 5 : 4;
      rng_estado = 79;
      memset(&ant, 0, sizeof ant);
      motor_frame(dir);
      int itens_n = 0;
      for (int k = 0; k < 6; k++) if (itens[k].ativo) itens_n++;
      if (volta == 0 && (j_hp != 500 || moedas != 125 ||
                         j_col != 2 || itens_n != 6 ||
                         !itens[0].ativo || itens[0].chip != 0 ||
                         itens[0].col != 2 || itens[0].lin != 1 ||
                         fila_n != 5 || drops_adiados_n != 0))
        fila_ok = 0;
      if (volta == 1 && (j_hp != 500 || moedas != 125 ||
                         itens_n != 6 || !itens[0].ativo ||
                         itens[0].chip != -1 || fila_n != 5 ||
                         fila_chips[4] != 0))
        fila_ok = 0;
    }
    /* comeco do quadro x fechamento e virada: restante
       igual ao controle sem fechar, cura fica */
    for (int volta = 0; volta < 3; volta++) {
      luta_limpa(1);
      spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(minas, 0, sizeof minas);
      memset(itens, 0, sizeof itens);
      memset(tiros, 0, sizeof tiros);
      j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
      j_x = centro_x(1); j_y = centro_y(1); j_invuln = 0;
      moedas = 100; dano_na_fase = 0; mover_cd = 0; fila_n = 0;
      if (volta == 0) { /* fechamento */
        etapa = 1; abatidos_v = cota_virus - 1;
        por_inimigo(0, E_CANHAO, 4, 1, 10);
      } else if (volta == 1) { /* virada */
        etapa = 0; abatidos_f = cota_fantasmas - 1;
        por_inimigo(0, E_FANTASMA, 4, 1, 10);
      } else { /* controle sem fechar */
        etapa = 1; abatidos_v = 0;
        por_inimigo(0, E_CANHAO, 4, 1, 10);
        por_inimigo(1, E_CANHAO, 5, 0, 1000);
        inimigos[1].timer = 100000;
      }
      inimigos[0].timer = 100000;
      usar_chip(18);
      aliado_tipo = 2; aliado_timer = 56; regen_timer = 31;
      escudo_timer = 2; reflexo_timer = 2;
      buster_timer = 2; passo_timer = 2;
      memset(&ant, 0, sizeof ant);
      motor_frame(vazio);
      if (volta == 0 && (estado != T_LOJA || j_hp != 834 ||
                         moedas != 265 ||
                         pend_aliado_tipo != 2 ||
                         pend_aliado_timer != 55 ||
                         pend_regen_timer != 30 ||
                         pend_escudo_timer != 1 ||
                         pend_reflexo_timer != 1 ||
                         pend_buster_timer != 1 ||
                         pend_passo_timer != 1 ||
                         !tiros[0].ativo ||
                         fabsf(tiros[0].x - 141.0f) > 0.05f))
        fila_ok = 0;
      if (volta > 0 && (j_hp != 501 || aliado_tipo != 2 ||
                        aliado_timer != 55 || regen_timer != 30 ||
                        escudo_timer != 1 || reflexo_timer != 1 ||
                        buster_timer != 1 || passo_timer != 1 ||
                        fabsf(tiros[0].x - 149.0f) > 0.05f))
        fila_ok = 0;
      if (volta == 1) {
        if (etapa != 1 || moedas != 112) fila_ok = 0;
        motor_frame(vazio); /* ticka de novo na etapa nova */
        if (aliado_timer != 54 || regen_timer != 29 ||
            escudo_timer != 0 || reflexo_timer != 0 ||
            buster_timer != 0 || passo_timer != 0 ||
            j_hp != 501 || fabsf(tiros[0].x - 157.0f) > 0.05f)
          fila_ok = 0;
      }
      if (volta == 2 && (estado != T_LUTA || moedas != 125))
        fila_ok = 0;
    }
    /* beira 1 -> 0 x fechamento: atravessa zerado igual */
    luta_limpa(1);
    etapa = 1; abatidos_v = cota_virus - 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(minas, 0, sizeof minas);
    memset(itens, 0, sizeof itens);
    memset(tiros, 0, sizeof tiros);
    j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
    j_x = centro_x(1); j_y = centro_y(1); j_invuln = 0;
    moedas = 100; dano_na_fase = 0; mover_cd = 0; fila_n = 0;
    por_inimigo(0, E_CANHAO, 4, 1, 10); inimigos[0].timer = 100000;
    usar_chip(18);
    aliado_tipo = 1; aliado_timer = 1; regen_timer = 1;
    escudo_timer = 1; reflexo_timer = 1;
    buster_timer = 1; passo_timer = 1;
    memset(&ant, 0, sizeof ant);
    motor_frame(vazio);
    if (estado != T_LOJA || j_hp != 834 || moedas != 265 ||
        pend_aliado_tipo != 0 || pend_aliado_timer != 0 ||
        pend_regen_timer != 0 || pend_escudo_timer != 0 ||
        pend_reflexo_timer != 0 || pend_buster_timer != 0 ||
        pend_passo_timer != 0 || !tiros[0].ativo ||
        tiros[0].alvo != -1 ||
        fabsf(tiros[0].x - 141.0f) > 0.05f)
      fila_ok = 0;
    conferir(fila_ok,
             "fila de drop por ordem de morte, comeco atravessa");
  }

  /* resto do comeco do quadro (mover/tiro/invuln/lento)
     antes da mina que fecha, buster solto depois do fim
     e chip conhecido sob o jogador com a fila cheia
     liberando vaga com o A: quem fecha primeiro vence,
     passo/buster nao agem depois do fim, carga solta
     depois do fim espera e sai uma vez na etapa nova
     (B segurado atravessa congelado), invuln atravessa
     a loja sem
     pendente e lento limpa, item sob o jogador so
     coleta saindo e voltando, uma vez so */
  {
    int resto_ok = 1;
    Entrada vazio = {0}, dir = {0}, esq = {0}, a = {0}, b = {0};
    Entrada dir_a = {0};
    dir.dir = 1; esq.esq = 1; a.a = 1; b.b = 1;
    dir_a.dir = 1; dir_a.a = 1;
    const int pos[6][2] = {{2,1},{0,0},{1,0},{2,0},{0,2},{1,2}};
    /* fechamento/virada/controle, valores 2 -> 1 */
    for (int volta = 0; volta < 3; volta++) {
      luta_limpa(1);
      spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(minas, 0, sizeof minas);
      memset(itens, 0, sizeof itens);
      memset(tiros, 0, sizeof tiros);
      j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
      j_x = centro_x(1); j_y = centro_y(1);
      moedas = 100; dano_na_fase = 0; fila_n = 0;
      aliado_tipo = 0; aliado_timer = 0; regen_timer = 0;
      escudo_timer = 0; reflexo_timer = 0;
      buster_timer = 0; passo_timer = 0;
      carregando = 0; carga = 0; b_espera_soltar = 0;
      if (volta == 0) {
        etapa = 1; abatidos_v = cota_virus - 1;
        por_inimigo(0, E_CANHAO, 4, 1, 10);
      } else if (volta == 1) {
        etapa = 0; abatidos_f = cota_fantasmas - 1;
        por_inimigo(0, E_FANTASMA, 4, 1, 10);
      } else {
        etapa = 1; abatidos_v = 0;
        por_inimigo(0, E_CANHAO, 4, 1, 10);
        por_inimigo(1, E_CANHAO, 5, 0, 1000);
        inimigos[1].timer = 100000;
      }
      inimigos[0].timer = 100000;
      usar_chip(18);
      mover_cd = 2; tiro_cd = 2; j_invuln = 2; j_lento = 2;
      memset(&ant, 0, sizeof ant);
      motor_frame(dir);
      if (j_col != 1 || mover_cd != 1 || tiro_cd != 1 ||
          j_invuln != 1 || j_lento != 1)
        resto_ok = 0;
      if (volta == 0) {
        if (estado != T_LOJA || j_hp != 833 || moedas != 265)
          resto_ok = 0;
        for (int i = 0; i < 5; i++) motor_frame(vazio);
        if (j_invuln != 1 || j_lento != 1) resto_ok = 0;
        motor_frame(b); /* sair da loja: fase 2 */
        if (estado != T_LUTA || fase != 2 || mover_cd != 0 ||
            tiro_cd != 0 || j_invuln != 1 || j_lento != 0)
          resto_ok = 0;
      } else {
        if (etapa != 1 || moedas != (volta == 1 ? 112 : 125))
          resto_ok = 0;
        motor_frame(vazio);
        if (mover_cd != 0 || tiro_cd != 0 || j_invuln != 0 ||
            j_lento != 0)
          resto_ok = 0;
      }
    }
    /* beira 1 -> 0: passo bloqueado no fim/virada, anda
       reapertando com mover_cd normal; controle anda ja */
    for (int volta = 0; volta < 3; volta++) {
      luta_limpa(1);
      spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(minas, 0, sizeof minas);
      memset(itens, 0, sizeof itens);
      memset(tiros, 0, sizeof tiros);
      j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
      j_x = centro_x(1); j_y = centro_y(1);
      moedas = 100; dano_na_fase = 0; fila_n = 0;
      aliado_tipo = 0; aliado_timer = 0; regen_timer = 0;
      carregando = 0; carga = 0; b_espera_soltar = 0;
      if (volta == 0) {
        etapa = 1; abatidos_v = cota_virus - 1;
        por_inimigo(0, E_CANHAO, 4, 1, 10);
      } else if (volta == 1) {
        etapa = 0; abatidos_f = cota_fantasmas - 1;
        por_inimigo(0, E_FANTASMA, 4, 1, 10);
      } else {
        etapa = 1; abatidos_v = 0;
        por_inimigo(0, E_CANHAO, 4, 1, 10);
        por_inimigo(1, E_CANHAO, 5, 0, 1000);
        inimigos[1].timer = 100000;
      }
      inimigos[0].timer = 100000;
      usar_chip(18);
      mover_cd = 1; tiro_cd = 1; j_invuln = 1; j_lento = 1;
      memset(&ant, 0, sizeof ant);
      motor_frame(dir);
      if (volta < 2 && (j_col != 1 || mover_cd != 0 ||
                        tiro_cd != 0 || j_invuln != 0 ||
                        j_lento != 0))
        resto_ok = 0;
      if (volta == 1) {
        motor_frame(dir); /* segurado nao anda */
        if (j_col != 1) resto_ok = 0;
        motor_frame(vazio);
        motor_frame(dir); /* reaperta: anda, lento acabou */
        if (j_col != 2 || mover_cd != 7) resto_ok = 0;
      }
      if (volta == 2 && (j_col != 2 || mover_cd != 7 ||
                         j_lento != 0))
        resto_ok = 0;
    }
    /* buster solto depois do fim espera a virada e sai
       uma vez na etapa nova: virada pela mina, cota ja
       completa no comeco e controle sem fechar
       disparando no quadro; B segurado atravessa a
       virada congelado e soltar depois dispara */
    for (int volta = 0; volta < 4; volta++) {
      luta_limpa(1);
      spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(minas, 0, sizeof minas);
      memset(itens, 0, sizeof itens);
      memset(tiros, 0, sizeof tiros);
      j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
      j_x = centro_x(1); j_y = centro_y(1);
      moedas = 100; dano_na_fase = 0; fila_n = 0;
      aliado_tipo = 0; aliado_timer = 0; regen_timer = 0;
      j_invuln = 0; j_lento = 0; mover_cd = 0;
      if (volta == 0 || volta == 3) {
        etapa = 1; abatidos_v = 0;
        if (volta == 3) {
          etapa = 0; abatidos_f = cota_fantasmas - 1;
          por_inimigo(0, E_FANTASMA, 4, 1, 10);
        } else {
          por_inimigo(0, E_CANHAO, 4, 1, 10);
          por_inimigo(1, E_CANHAO, 5, 0, 1000);
          inimigos[1].timer = 100000;
        }
        inimigos[0].timer = 100000;
        usar_chip(18);
      } else if (volta == 1) {
        etapa = 0; abatidos_f = cota_fantasmas - 1;
        por_inimigo(0, E_FANTASMA, 4, 1, 10);
        inimigos[0].timer = 100000;
        usar_chip(18);
      } else { /* cota ja completa no comeco do quadro */
        etapa = 0; abatidos_f = cota_fantasmas;
      }
      tiro_cd = volta == 2 ? 0 : 1;
      carregando = 1; carga = volta == 3 ? 10 : 45;
      b_espera_soltar = 0;
      memset(&ant, 0, sizeof ant);
      motor_frame(volta == 3 ? b : vazio);
      int tiros_n = 0;
      for (int k = 0; k < 32; k++) if (tiros[k].ativo) tiros_n++;
      if (volta == 0) { /* controle: dispara a carga */
        if (tiros_n != 1 || tiros[0].tipo != 2 ||
            tiro_cd != 9 || carregando != 0)
          resto_ok = 0;
      } else if (volta < 3) {
        if (etapa != 1 || tiros_n != 0 || carregando != 1 ||
            carga != 45)
          resto_ok = 0;
        motor_frame(vazio);
        tiros_n = 0;
        for (int k = 0; k < 32; k++) if (tiros[k].ativo) tiros_n++;
        if (tiros_n != 1 || tiro_cd != 9 || carregando != 0 ||
            carga != 0)
          resto_ok = 0;
      } else { /* segurado atravessa congelado */
        if (etapa != 1 || tiros_n != 0 || carregando != 1 ||
            carga != 10 || tiro_cd != 0)
          resto_ok = 0;
        motor_frame(b);
        if (carga != 11) resto_ok = 0;
        motor_frame(vazio);
        tiros_n = 0;
        for (int k = 0; k < 32; k++) if (tiros[k].ativo) tiros_n++;
        if (tiros_n != 1 || tiro_cd != 9) resto_ok = 0;
      }
    }
    /* chip sob o jogador: A no mesmo quadro e no
       seguinte libera vaga sem coletar parado; drop
       adiado nesse meio perde pro teto; sair e voltar
       coleta uma vez; A antes do passo coleta e o drop
       nasce no slot liberado */
    for (int volta = 0; volta < 3; volta++) {
      luta_limpa(1);
      etapa = 1; abatidos_v = 0; spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(minas, 0, sizeof minas);
      memset(itens, 0, sizeof itens);
      memset(tiros, 0, sizeof tiros);
      j_hp = 500; j_hp_max = 1000; j_col = 1; j_lin = 1;
      j_x = centro_x(1); j_y = centro_y(1); j_invuln = 0;
      moedas = 100; dano_na_fase = 0; mover_cd = 0;
      aliado_tipo = 0; aliado_timer = 0;
      por_inimigo(0, E_CANHAO, 4, 1, 10);
      inimigos[0].timer = 100000;
      por_inimigo(1, E_CANHAO, 5, 2, 1000);
      inimigos[1].timer = 100000;
      for (int k = 0; k < 6; k++) {
        itens[k].ativo = 1; itens[k].col = pos[k][0];
        itens[k].lin = pos[k][1]; itens[k].chip = -1;
      }
      itens[0].chip = 0; /* conhecido, no destino */
      fila_chips[0] = 4; fila_chips[1] = 1; fila_chips[2] = 2;
      fila_chips[3] = 3; fila_chips[4] = 5; fila_n = 5;
      memset(&ant, 0, sizeof ant);
      if (volta == 0) { /* mina + passo + A no mesmo quadro */
        usar_chip(18);
        rng_estado = 79;
        motor_frame(dir_a);
        if (j_hp != 580 || moedas != 125 || j_col != 2 ||
            !itens[0].ativo || itens[0].chip != 0 ||
            fila_n != 4 || drops_adiados_n != 0)
          resto_ok = 0;
        motor_frame(vazio); /* parado nao coleta */
        if (!itens[0].ativo || fila_n != 4) resto_ok = 0;
      } else if (volta == 1) { /* A no quadro seguinte */
        motor_frame(dir);
        if (j_hp != 500 || j_col != 2 || !itens[0].ativo ||
            fila_n != 5)
          resto_ok = 0;
        motor_frame(a);
        if (j_hp != 580 || !itens[0].ativo || fila_n != 4)
          resto_ok = 0;
        usar_chip(18); /* drop adiado parado sobre o chip */
        rng_estado = 79;
        motor_frame(vazio);
        if (moedas != 125 || !itens[0].ativo ||
            itens[0].chip != 0 || fila_n != 4 ||
            drops_adiados_n != 0)
          resto_ok = 0;
      } else { /* controle: A antes do passo */
        motor_frame(a);
        usar_chip(18);
        rng_estado = 79;
        motor_frame(dir);
        int itens_n = 0;
        for (int k = 0; k < 6; k++) if (itens[k].ativo) itens_n++;
        if (j_hp != 580 || moedas != 125 || j_col != 2 ||
            itens_n != 6 || !itens[0].ativo ||
            itens[0].chip != -1 || fila_n != 5 ||
            fila_chips[4] != 0)
          resto_ok = 0;
      }
      if (volta < 2) { /* sair e voltar coleta uma vez */
        for (int i = 0; i < 20 && mover_cd > 0; i++)
          motor_frame(vazio);
        motor_frame(esq);
        for (int i = 0; i < 20 && mover_cd > 0; i++)
          motor_frame(vazio);
        motor_frame(dir);
        int itens_n = 0, chip0_fila = 0;
        for (int k = 0; k < 6; k++) if (itens[k].ativo) itens_n++;
        for (int i = 0; i < fila_n; i++)
          if (fila_chips[i] == 0) chip0_fila++;
        if (j_col != 2 || itens_n != 5 || fila_n != 5 ||
            fila_chips[4] != 0 || chip0_fila != 1)
          resto_ok = 0;
      }
    }
    conferir(resto_ok,
             "resto do comeco, buster solto e chip sob jogador");
  }

  /* botoes de borda (A/Y/X/START/L/R) no quadro em que a
     mina fecha a cota e no da cota ja completa: perdidos
     igual ao passo, sem gastar recurso nem abrir tela
     (na loja nem pagina/confirma/sai), segurado continua
     perdido e reapertar na etapa nova age uma vez -- em
     contraste com o buster solto, que espera. Fragmento/
     chip novo que termina sob o jogador (volta da area
     roubada, resgate sem destino, drop adiado nascendo
     sob ele) so coleta saindo e voltando, uma vez so;
     resgate com fallback so no painel do jogador nao
     despeja o item sob ele, espera sem sumir e traz
     quando um painel libera. Drop adiado parado perde
     pro teto, coletando no quadro da morte nasce. */
  {
    int borda_ok = 1;
    Entrada vazio = {0}, dir = {0}, esq = {0}, a = {0};
    dir.dir = 1; esq.esq = 1; a.a = 1;
    Entrada botoes[6] = {{0}, {0}, {0}, {0}, {0}, {0}};
    botoes[0].a = 1; botoes[1].y = 1; botoes[2].x = 1;
    botoes[3].start = 1; botoes[4].l = 1; botoes[5].r = 1;
    for (int botao = 0; botao < 6; botao++)
      for (int volta = 0; volta < 5; volta++) {
        base_borda();
        if (volta == 0) {
          etapa = 0; abatidos_f = cota_fantasmas - 1;
          por_inimigo(0, E_FANTASMA, 4, 1, 10);
          inimigos[0].timer = 100000; usar_chip(18);
        } else if (volta == 1) {
          etapa = 0; abatidos_f = cota_fantasmas;
        } else if (volta == 2) {
          abatidos_v = cota_virus - 1;
          por_inimigo(0, E_CANHAO, 4, 1, 10);
          inimigos[0].timer = 100000; usar_chip(18);
        } else if (volta == 3) {
          abatidos_v = cota_virus;
        } else { /* controle sem fechar: age no mesmo quadro */
          por_inimigo(0, E_CANHAO, 4, 1, 10);
          por_inimigo(1, E_CANHAO, 5, 0, 1000);
          inimigos[0].timer = inimigos[1].timer = 100000;
          usar_chip(18);
        }
        motor_frame(botoes[botao]);
        if (volta == 4) {
          int agiu = botao == 0 ? (j_hp == 580 && fila_n == 2)
                   : botao == 1 ? especial_medidor == 0
                   : botao == 2 ? estado == T_CUSTOM
                   : botao == 3 ? estado == T_PAUSA
                   : (fila_n == 3 && fila_chips[0] == 1 &&
                      fila_chips[2] == 4);
          if (!agiu) borda_ok = 0;
          continue;
        }
        int hp_fim = j_hp;
        if (fila_n != 3 || fila_chips[0] != 4 ||
            especial_medidor != 100 || custom_medidor != 720 ||
            (volta < 2 ? (estado != T_LUTA || etapa != 1 ||
                          hp_fim != 500)
                       : (estado != T_LOJA || hp_fim != 833 ||
                          loja_confirmando != 0 || loja_sel != 0)))
          borda_ok = 0;
        motor_frame(botoes[botao]); /* segurado: continua perdido */
        if (fila_n != 3 || fila_chips[0] != 4 ||
            especial_medidor != 100 || custom_medidor != 720 ||
            j_hp != hp_fim ||
            (volta < 2 ? estado != T_LUTA
                       : (estado != T_LOJA ||
                          loja_confirmando != 0 || loja_sel != 0)))
          borda_ok = 0;
        if (volta < 2) { /* reapertar age uma vez */
          motor_frame(vazio);
          motor_frame(botoes[botao]);
          int agiu = botao == 0 ? (j_hp == 580 && fila_n == 2)
                   : botao == 1 ? especial_medidor == 0
                   : botao == 2 ? estado == T_CUSTOM
                   : botao == 3 ? estado == T_PAUSA
                   : (fila_n == 3 && fila_chips[0] == 1 &&
                      fila_chips[2] == 4);
          if (!agiu) borda_ok = 0;
        }
      }
    /* volta da area: fragmento, chip novo fila cheia e
       chip novo com vaga terminam sob o jogador */
    for (int volta = 0; volta < 3; volta++) {
      base_borda();
      montar_volta_area_t(volta == 0 ? -1 : 12);
      if (volta == 2) {
        fila_chips[0] = 4; fila_chips[1] = 1; fila_n = 2;
      }
      motor_frame(vazio); /* area expira */
      if (area_extra != 0 || !itens[0].ativo ||
          itens[0].col != 1 || itens[0].lin != 1 ||
          j_hp != 500 || itens_ativos_t() != 6 || chip_tem(12))
        borda_ok = 0;
      motor_frame(vazio); /* parado nao coleta/desbloqueia */
      if (!itens[0].ativo || j_hp != 500 ||
          itens_ativos_t() != 6 || chip_tem(12))
        borda_ok = 0;
      for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
      motor_frame(esq);
      for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
      motor_frame(dir); /* sair e voltar coleta uma vez */
      if (itens_ativos_t() != (volta == 2 ? 4 : 5) ||
          fila_n != (volta == 2 ? 4 : 5) ||
          (volta == 2 && fila_chips[3] != 12) ||
          (volta == 0 ? (j_hp != 530 || chip_tem(12))
                      : (j_hp != 500 || !chip_tem(12))))
        borda_ok = 0;
    }
    /* drop adiado parado no quadro da volta perde; o
       fragmento sob o jogador fica e coleta depois */
    base_borda();
    montar_volta_area_t(-1);
    por_inimigo(0, E_CANHAO, 4, 1, 10);
    por_inimigo(1, E_CANHAO, 5, 2, 1000);
    inimigos[0].timer = inimigos[1].timer = 100000;
    usar_chip(18); rng_estado = 79;
    motor_frame(vazio);
    if (j_hp != 500 || moedas != 125 || itens_ativos_t() != 6 ||
        !itens[0].ativo || itens[0].col != 1 ||
        drops_adiados_n != 0)
      borda_ok = 0;
    for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
    motor_frame(esq);
    for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
    motor_frame(dir);
    if (j_hp != 530 || itens_ativos_t() != 5) borda_ok = 0;
    /* coletando no quadro da morte o drop adiado nasce
       sob o jogador; parado nao coleta, sair/voltar sim */
    base_borda();
    montar_volta_area_t(-1);
    por_inimigo(0, E_CANHAO, 4, 1, 10);
    por_inimigo(1, E_CANHAO, 5, 2, 1000);
    inimigos[0].timer = inimigos[1].timer = 100000;
    motor_frame(vazio); /* area expira */
    for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
    motor_frame(esq);
    for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
    usar_chip(18); rng_estado = 79;
    motor_frame(dir); /* mina mata, volta e coleta */
    if (j_hp != 530 || moedas != 125 || itens_ativos_t() != 6 ||
        !itens[0].ativo || itens[0].chip != -1 ||
        itens[0].col != 1 || itens[0].lin != 1)
      borda_ok = 0;
    motor_frame(vazio);
    if (j_hp != 530 || itens_ativos_t() != 6) borda_ok = 0;
    for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
    motor_frame(esq);
    for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
    motor_frame(dir);
    if (j_hp != 560 || itens_ativos_t() != 5) borda_ok = 0;
    /* resgate preso: nao despeja sob o jogador, espera
       sem sumir (drop adiado parado perde no fragmento),
       painel liberado traz e o passo coleta */
    for (int volta = 0; volta < 2; volta++) {
      base_borda();
      montar_preso_t(volta == 0 ? -1 : 12);
      if (volta == 0) {
        por_inimigo(0, E_CANHAO, 4, 1, 10);
        por_inimigo(1, E_CANHAO, 5, 2, 1000);
        inimigos[0].timer = inimigos[1].timer = 100000;
        usar_chip(18); rng_estado = 79;
      }
      motor_frame(vazio);
      if (!itens[0].ativo || itens[0].col != 0 ||
          itens[0].lin != 0 || j_hp != 500 ||
          itens_ativos_t() != 6 || chip_tem(12) ||
          moedas != (volta == 0 ? 125 : 100))
        borda_ok = 0;
      motor_frame(vazio);
      if (!itens[0].ativo || itens[0].col != 0 ||
          itens_ativos_t() != 6 || j_hp != 500)
        borda_ok = 0;
      motor_frame(a); /* cura libera vaga */
      for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
      motor_frame(dir); /* coleta o conhecido em (2,1) */
      if (itens_ativos_t() != 5) borda_ok = 0;
      for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
      if (!itens[0].ativo || itens[0].col != 1 ||
          itens[0].lin != 1 || j_hp != 580 || fila_n != 5 ||
          chip_tem(12))
        borda_ok = 0;
      motor_frame(esq); /* volta pisando e coleta */
      if (itens_ativos_t() != 4 || fila_n != 5 ||
          (volta == 0 ? (j_hp != 610 || chip_tem(12))
                      : (j_hp != 580 || !chip_tem(12))))
        borda_ok = 0;
    }
    /* fragmento ja sob o jogador em lava, sem destino de
       resgate: fica sob ele, sair e voltar coleta */
    base_borda();
    montar_volta_area_t(-1);
    area_extra = 0; area_timer = 0;
    itens[0].col = 1; itens[0].lin = 1;
    paineis[1][1] = P_LAVA;
    j_invuln = 1000;
    motor_frame(vazio);
    motor_frame(vazio);
    if (!itens[0].ativo || itens[0].col != 1 ||
        j_hp != 500 || itens_ativos_t() != 6)
      borda_ok = 0;
    for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
    motor_frame(esq);
    for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
    motor_frame(dir);
    if (j_hp != 530 || itens_ativos_t() != 5) borda_ok = 0;
    conferir(borda_ok,
             "botoes de borda no fim e item novo sob jogador");
  }

  /* combinacoes simultaneas de botoes de borda (A+Y,
     X+START, L/R+A) no quadro em que a mina fecha e no
     da cota ja completa (virada, loja e fase final):
     nenhum vaza nem gasta, segurado continua perdido e
     reapertar na etapa nova age uma vez -- em contraste
     com o buster solto, que espera na virada e cancela
     na troca de fase. Fragmento/chip novo sob o jogador
     no fechamento da fase: pendente pra proxima (renasce
     fora do painel do jogador, coleta so com passo) e
     chip novo direto na pasta na final, fragmento sem
     curar; drop adiado nesse meio perde pro teto sem
     virar setimo pendente. */
  {
    int combo_ok = 1;
    Entrada vazio = {0}, dir = {0}, esq = {0}, cima = {0},
            baixo = {0}, start = {0};
    dir.dir = 1; esq.esq = 1; cima.cima = 1; baixo.baixo = 1;
    start.start = 1;
    Entrada combos[4] = {{0}, {0}, {0}, {0}};
    combos[0].a = 1; combos[0].y = 1;
    combos[1].x = 1; combos[1].start = 1;
    combos[2].l = 1; combos[2].a = 1;
    combos[3].r = 1; combos[3].a = 1;
    for (int combo = 0; combo < 4; combo++)
      for (int volta = 0; volta < 6; volta++) {
        base_borda(); vitoria = 0;
        if (volta == 0) {
          etapa = 0; abatidos_f = cota_fantasmas - 1;
          por_inimigo(0, E_FANTASMA, 4, 1, 10); usar_chip(18);
        } else if (volta == 1) {
          etapa = 0; abatidos_f = cota_fantasmas;
        } else if (volta == 2) {
          abatidos_v = cota_virus - 1;
          por_inimigo(0, E_CANHAO, 4, 1, 10); usar_chip(18);
        } else if (volta == 3) {
          abatidos_v = cota_virus;
        } else if (volta == 4) {
          fase = TOTAL_FASES; abatidos_v = cota_virus - 1;
          por_inimigo(0, E_CANHAO, 4, 1, 10); usar_chip(18);
        } else {
          fase = TOTAL_FASES; abatidos_v = cota_virus;
        }
        motor_frame(combos[combo]);
        int hp_fim = j_hp;
        int estado_fim = volta < 2 ? T_LUTA :
                         volta < 4 ? T_LOJA : T_FIM;
        if (fila_n != 3 || fila_chips[0] != 4 ||
            especial_medidor != 100 || custom_medidor != 720 ||
            estado != estado_fim ||
            hp_fim != (volta >= 2 && volta < 4 ? 833 : 500) ||
            (volta < 2 && etapa != 1) ||
            (volta >= 4 && vitoria != 1))
          combo_ok = 0;
        motor_frame(combos[combo]); /* segurado */
        if (fila_n != 3 || especial_medidor != 100 ||
            estado != estado_fim || j_hp != hp_fim ||
            (volta >= 2 && volta < 4 &&
             (loja_confirmando != 0 || loja_sel != 0)))
          combo_ok = 0;
        if (volta < 2) { /* reapertar age uma vez */
          motor_frame(vazio);
          motor_frame(combos[combo]);
          int agiu = combo == 0
            ? (j_hp == 580 && fila_n == 2 && especial_medidor == 0)
            : combo == 1
            ? (estado == T_CUSTOM && j_hp == 500)
            : (j_hp == 500 && fila_n == 2 && fila_chips[0] == 2 &&
               fila_chips[1] == 4);
          if (!agiu) combo_ok = 0;
        }
      }
    /* controle sem fechar: cada combo age no mesmo quadro */
    for (int combo = 0; combo < 4; combo++) {
      base_borda(); vitoria = 0;
      por_inimigo(0, E_CANHAO, 4, 1, 10);
      por_inimigo(1, E_CANHAO, 5, 0, 1000);
      usar_chip(18);
      motor_frame(combos[combo]);
      int agiu = combo == 0
        ? (j_hp == 580 && fila_n == 2 && especial_medidor == 0)
        : combo == 1
        ? (estado == T_CUSTOM && j_hp == 500)
        : (j_hp == 500 && fila_n == 2 && fila_chips[0] == 2 &&
           fila_chips[1] == 4);
      if (!agiu) combo_ok = 0;
    }
    /* contraste com o buster solto no quadro do combo */
    base_borda(); vitoria = 0;
    etapa = 0; abatidos_f = cota_fantasmas - 1;
    por_inimigo(0, E_FANTASMA, 4, 1, 10); usar_chip(18);
    carregando = 1; carga = 10; ant.b = 1;
    motor_frame(combos[0]); /* mina vira a etapa */
    int tiros_n = 0;
    for (int k = 0; k < 32; k++) if (tiros[k].ativo) tiros_n++;
    if (etapa != 1 || j_hp != 500 || especial_medidor != 100 ||
        carregando != 1 || carga != 10 || tiros_n != 0)
      combo_ok = 0;
    motor_frame(combos[0]); /* segurado: buster sai, combo nao */
    tiros_n = 0;
    for (int k = 0; k < 32; k++) if (tiros[k].ativo) tiros_n++;
    if (tiros_n != 1 || carregando != 0 || j_hp != 500 ||
        especial_medidor != 100)
      combo_ok = 0;
    base_borda(); vitoria = 0;
    abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 4, 1, 10); usar_chip(18);
    carregando = 1; carga = 10; ant.b = 1;
    motor_frame(combos[0]); /* mina fecha a fase */
    if (estado != T_LOJA || j_hp != 833 ||
        especial_medidor != 100 || carregando != 1)
      combo_ok = 0;
    motor_frame(vazio);
    motor_frame(start); /* sai da loja: carga cancela */
    spawn_timer = 100000;
    tiros_n = 0;
    for (int k = 0; k < 32; k++) if (tiros[k].ativo) tiros_n++;
    if (estado != T_LUTA || fase != 2 || carregando != 0 ||
        tiros_n != 0)
      combo_ok = 0;
    motor_frame(vazio);
    if (b_espera_soltar != 0) combo_ok = 0;
    motor_frame(combos[0]);
    if (j_hp != 913 || fila_n != 2 || especial_medidor != 0)
      combo_ok = 0;
    /* item sob o jogador no fechamento, com e sem drop */
    for (int destino = 0; destino < 2; destino++)
      for (int fecha = 0; fecha < 2; fecha++)
        for (int alvo = 0; alvo < 2; alvo++)
          for (int drop = 0; drop < 2; drop++) {
            if (drop && fecha) continue; /* drop e da mina */
            int chip_alvo = alvo == 0 ? -1 : 12;
            base_borda(); vitoria = 0;
            itens[0].ativo = 1; itens[0].col = 1;
            itens[0].lin = 1; itens[0].chip = chip_alvo;
            if (drop) {
              const int pos[5][2] =
                {{0,0},{2,0},{0,1},{2,1},{0,2}};
              for (int k = 0; k < 5; k++) {
                itens[k + 1].ativo = 1;
                itens[k + 1].col = pos[k][0];
                itens[k + 1].lin = pos[k][1];
                itens[k + 1].chip = 0;
              }
            }
            fila_cheia_t();
            if (destino == 1) fase = TOTAL_FASES;
            if (fecha == 0) {
              abatidos_v = cota_virus - 1;
              por_inimigo(0, E_CANHAO, 4, 1, 10);
              usar_chip(18);
              if (drop) rng_estado = 79;
            } else {
              abatidos_v = cota_virus;
            }
            motor_frame(vazio);
            int moedas_esperadas = 100 + (fecha == 0 ? 25 : 0) +
                                   (destino == 0 ? 140 : 700);
            if (moedas != moedas_esperadas ||
                drops_adiados_n != 0)
              combo_ok = 0;
            if (destino == 1) {
              if (estado != T_FIM || vitoria != 1 ||
                  j_hp != 500 || pendentes_da_fase != 0 ||
                  (alvo == 0 ? chip_tem(12) : !chip_tem(12)))
                combo_ok = 0;
              continue;
            }
            int pend_n = 0;
            for (int k = 0; k < 6; k++)
              if (itens_pendentes[k].ativo) pend_n++;
            if (estado != T_LOJA || j_hp != 833 ||
                pendentes_da_fase != 1 || chip_tem(12) ||
                pend_n != (drop ? 6 : pend_n) ||
                pend_n < 1 || pend_n > (drop ? 6 : 2))
              combo_ok = 0;
            motor_frame(start); /* fase nova */
            spawn_timer = 100000;
            int sob = 0;
            for (int k = 0; k < 6; k++)
              if (itens[k].ativo && itens[k].col == j_col &&
                  itens[k].lin == j_lin) sob = 1;
            int itens_antes = itens_ativos_t();
            if (estado != T_LUTA || fase != 2 || sob ||
                itens_antes != pend_n || j_hp != 833 ||
                chip_tem(12))
              combo_ok = 0;
            for (int passo = 0; passo < 12; passo++) {
              int slot = -1;
              for (int k = 0; k < 6; k++)
                if (itens[k].ativo &&
                    itens[k].chip == chip_alvo) slot = k;
              if (slot < 0) break;
              for (int i = 0; i < 20 && mover_cd > 0; i++)
                motor_frame(vazio);
              if (itens[slot].col > j_col) motor_frame(dir);
              else if (itens[slot].col < j_col) motor_frame(esq);
              else if (itens[slot].lin > j_lin) motor_frame(baixo);
              else if (itens[slot].lin < j_lin) motor_frame(cima);
              else { combo_ok = 0; break; }
            }
            if (itens_ativos_t() != itens_antes - 1 ||
                fila_n != 5 ||
                (alvo == 0 ? (j_hp != 863 || chip_tem(12))
                           : (j_hp != 833 || !chip_tem(12))))
              combo_ok = 0;
          }
    /* drop adiado na virada: alvo continua sob o jogador */
    base_borda(); vitoria = 0;
    itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 1;
    itens[0].chip = -1;
    {
      const int pos[5][2] = {{0,0},{2,0},{0,1},{2,1},{0,2}};
      for (int k = 0; k < 5; k++) {
        itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
        itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
      }
    }
    fila_cheia_t();
    etapa = 0; abatidos_f = cota_fantasmas - 1;
    por_inimigo(0, E_FANTASMA, 4, 1, 10); usar_chip(18);
    rng_estado = 79;
    motor_frame(vazio);
    if (etapa != 1 || j_hp != 500 || moedas != 112 ||
        itens_ativos_t() != 6 || !itens[0].ativo ||
        itens[0].col != 1 || itens[0].lin != 1 ||
        drops_adiados_n != 0)
      combo_ok = 0;
    motor_frame(vazio); /* parado nao coleta */
    if (!itens[0].ativo || j_hp != 500) combo_ok = 0;
    for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
    motor_frame(esq);
    for (int i = 0; i < 20 && mover_cd > 0; i++) motor_frame(vazio);
    motor_frame(dir);
    if (j_hp != 530 || itens_ativos_t() != 5) combo_ok = 0;
    conferir(combo_ok,
             "combos de borda no fim e item sob jogador no fechamento");
  }

  /* combinacoes de borda com direcional e SELECT no fim
     da cota (direcao+A/Y e SELECT+START/X no quadro em
     que a mina fecha e no da cota ja completa: passo nao
     coleta depois do fim e desistir nao vaza) e item/mina
     pendentes renascendo na fase nova com area roubada
     ativa (coluna roubada contando no renascimento, sem
     nascer sob o jogador nem em painel inimigo), com drop
     adiado nesse meio. */
  {
    int dirsel_ok = 1;
    Entrada vazio = {0}, dir = {0}, esq = {0}, cima = {0},
            baixo = {0}, start = {0}, sel = {0};
    dir.dir = 1; esq.esq = 1; cima.cima = 1; baixo.baixo = 1;
    start.start = 1; sel.select = 1;
    Entrada dcombos[6] = {{0}, {0}, {0}, {0}, {0}, {0}};
    dcombos[0].dir = 1; dcombos[0].a = 1;
    dcombos[1].dir = 1; dcombos[1].y = 1;
    dcombos[2].esq = 1; dcombos[2].a = 1;
    dcombos[3].cima = 1; dcombos[3].a = 1;
    dcombos[4].baixo = 1; dcombos[4].a = 1;
    dcombos[5].baixo = 1; dcombos[5].y = 1;
    const int dest[6][2] =
      {{2,1},{2,1},{0,1},{1,0},{1,2},{1,2}};
    /* DIR+A/Y nos 6 fechamentos; outras direcoes na
       virada (mina) e na loja (cota completa) */
    for (int combo = 0; combo < 6; combo++)
      for (int volta = 0; volta < 6; volta++) {
        if (combo >= 2 && volta != 0 && volta != 3) continue;
        base_borda(); vitoria = 0;
        pontuacao = 777; recorde = 0;
        itens[0].ativo = 1; itens[0].col = dest[combo][0];
        itens[0].lin = dest[combo][1]; itens[0].chip = -1;
        if (volta == 0) {
          etapa = 0; abatidos_f = cota_fantasmas - 1;
          por_inimigo(0, E_FANTASMA, 4, 1, 10); usar_chip(18);
        } else if (volta == 1) {
          etapa = 0; abatidos_f = cota_fantasmas;
        } else if (volta == 2) {
          abatidos_v = cota_virus - 1;
          por_inimigo(0, E_CANHAO, 4, 1, 10); usar_chip(18);
        } else if (volta == 3) {
          abatidos_v = cota_virus;
        } else if (volta == 4) {
          fase = TOTAL_FASES; abatidos_v = cota_virus - 1;
          por_inimigo(0, E_CANHAO, 4, 1, 10); usar_chip(18);
        } else {
          fase = TOTAL_FASES; abatidos_v = cota_virus;
        }
        int estado_fim = volta < 2 ? T_LUTA :
                         volta < 4 ? T_LOJA : T_FIM;
        int hp_fim = volta >= 2 && volta < 4 ? 833 : 500;
        motor_frame(dcombos[combo]);
        if (estado != estado_fim || j_hp != hp_fim ||
            j_col != 1 || j_lin != 1 || fila_n != 3 ||
            fila_chips[0] != 4 || especial_medidor != 100 ||
            custom_medidor != 720 ||
            (volta < 4 && recorde != 0) ||
            (volta >= 4 && vitoria != 1))
          dirsel_ok = 0;
        motor_frame(dcombos[combo]); /* segurado */
        if (estado != estado_fim || j_hp != hp_fim ||
            j_col != 1 || j_lin != 1 || fila_n != 3 ||
            especial_medidor != 100 || loja_sel != 0)
          dirsel_ok = 0;
        if (volta < 2) { /* reapertar anda, coleta e age */
          motor_frame(vazio);
          motor_frame(dcombos[combo]);
          int y_combo = combo == 1 || combo == 5;
          if (j_col != dest[combo][0] || j_lin != dest[combo][1] ||
              itens[0].ativo ||
              (y_combo ? (j_hp != 530 || fila_n != 3 ||
                          especial_medidor != 0)
                       : (j_hp != 610 || fila_n != 2 ||
                          especial_medidor != 100)))
            dirsel_ok = 0;
        } else if (volta < 4) { /* fragmento renasce e coleta */
          motor_frame(vazio);
          motor_frame(start);
          spawn_timer = 100000;
          int sob = 0, frag = 0;
          for (int k = 0; k < 6; k++) if (itens[k].ativo) {
            if (itens[k].col == j_col && itens[k].lin == j_lin)
              sob = 1;
            if (itens[k].chip == -1) frag = 1;
          }
          if (estado != T_LUTA || fase != 2 || sob || !frag)
            dirsel_ok = 0;
          for (int passo = 0; passo < 12; passo++) {
            int slot = -1;
            for (int k = 0; k < 6; k++)
              if (itens[k].ativo && itens[k].chip == -1) slot = k;
            if (slot < 0) break;
            for (int i = 0; i < 20 && mover_cd > 0; i++)
              motor_frame(vazio);
            if (itens[slot].col > j_col) motor_frame(dir);
            else if (itens[slot].col < j_col) motor_frame(esq);
            else if (itens[slot].lin > j_lin) motor_frame(baixo);
            else if (itens[slot].lin < j_lin) motor_frame(cima);
            else { dirsel_ok = 0; break; }
          }
          if (j_hp != 863 || fila_chips[0] != 4 ||
              especial_medidor != 100)
            dirsel_ok = 0;
        }
      }
    /* controle sem fechar: DIR+A/Y agem no mesmo quadro */
    for (int combo = 0; combo < 2; combo++) {
      base_borda(); vitoria = 0;
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
      itens[0].chip = -1;
      por_inimigo(0, E_CANHAO, 4, 1, 10);
      por_inimigo(1, E_CANHAO, 5, 0, 1000);
      usar_chip(18);
      motor_frame(dcombos[combo]);
      if (estado != T_LUTA || j_col != 2 || itens[0].ativo ||
          (combo == 0 ? (j_hp != 610 || fila_n != 2 ||
                         especial_medidor != 100)
                      : (j_hp != 530 || fila_n != 3 ||
                         especial_medidor != 0)))
        dirsel_ok = 0;
    }
    /* SELECT+START e SELECT+X nos 6 fechamentos */
    Entrada scombos[2] = {{0}, {0}};
    scombos[0].select = 1; scombos[0].start = 1;
    scombos[1].select = 1; scombos[1].x = 1;
    for (int combo = 0; combo < 2; combo++)
      for (int volta = 0; volta < 6; volta++) {
        base_borda(); vitoria = 0;
        pontuacao = 777; recorde = 0;
        if (volta == 0) {
          etapa = 0; abatidos_f = cota_fantasmas - 1;
          por_inimigo(0, E_FANTASMA, 4, 1, 10); usar_chip(18);
        } else if (volta == 1) {
          etapa = 0; abatidos_f = cota_fantasmas;
        } else if (volta == 2) {
          abatidos_v = cota_virus - 1;
          por_inimigo(0, E_CANHAO, 4, 1, 10); usar_chip(18);
        } else if (volta == 3) {
          abatidos_v = cota_virus;
        } else if (volta == 4) {
          fase = TOTAL_FASES; abatidos_v = cota_virus - 1;
          por_inimigo(0, E_CANHAO, 4, 1, 10); usar_chip(18);
        } else {
          fase = TOTAL_FASES; abatidos_v = cota_virus;
        }
        int estado_fim = volta < 2 ? T_LUTA :
                         volta < 4 ? T_LOJA : T_FIM;
        int hp_fim = volta >= 2 && volta < 4 ? 833 : 500;
        int moedas_fim = volta == 0 ? 112 : volta == 1 ? 100 :
                         volta == 2 ? 265 : volta == 3 ? 240 :
                         volta == 4 ? 825 : 800;
        motor_frame(scombos[combo]);
        if (estado != estado_fim || j_hp != hp_fim ||
            moedas != moedas_fim || fila_n != 3 ||
            especial_medidor != 100 || custom_medidor != 720 ||
            (volta < 4 && recorde != 0) ||
            (volta >= 4 && vitoria != 1))
          dirsel_ok = 0;
        motor_frame(scombos[combo]); /* segurado */
        if (estado != estado_fim || j_hp != hp_fim ||
            moedas != moedas_fim || fila_n != 3 ||
            (volta < 4 && recorde != 0))
          dirsel_ok = 0;
        motor_frame(vazio); /* solta e reaperta legitimo */
        if (volta < 2 && combo == 0) {
          motor_frame(scombos[combo]); /* pausa, nao desiste */
          if (estado != T_PAUSA || recorde != 0) dirsel_ok = 0;
          motor_frame(scombos[combo]); /* segurado na pausa */
          if (estado != T_PAUSA || recorde != 0) dirsel_ok = 0;
          motor_frame(vazio);
          motor_frame(sel); /* SELECT sozinho desiste */
          if (estado != T_TITULO ||
              recorde != (volta == 0 ? 877 : 777) ||
              moedas != moedas_fim)
            dirsel_ok = 0;
        } else if (volta < 2) {
          motor_frame(scombos[combo]); /* Custom, nao desiste */
          if (estado != T_CUSTOM || recorde != 0) dirsel_ok = 0;
          motor_frame(scombos[combo]); /* segurado no Custom */
          if (estado != T_CUSTOM || recorde != 0) dirsel_ok = 0;
          motor_frame(vazio);
          motor_frame(start); /* confirma e volta */
          if (estado != T_LUTA || recorde != 0 ||
              especial_medidor != 100 || j_hp != 500)
            dirsel_ok = 0;
        } else if (volta < 4) {
          motor_frame(scombos[combo]); /* na loja: sai */
          spawn_timer = 100000;
          if (estado != T_LUTA || fase != 2 || j_hp != 833 ||
              recorde != 0 || fila_n != 3)
            dirsel_ok = 0;
        } else {
          for (int i = 0; i < 45; i++) motor_frame(vazio);
          motor_frame(scombos[combo]);
          if (estado != (combo == 0 ? T_TITULO : T_FIM))
            dirsel_ok = 0;
        }
      }
    /* controle sem fechar e SELECT sozinho na luta */
    for (int combo = 0; combo < 3; combo++) {
      base_borda(); vitoria = 0;
      pontuacao = 777; recorde = 0;
      por_inimigo(0, E_CANHAO, 4, 1, 10);
      por_inimigo(1, E_CANHAO, 5, 0, 1000);
      usar_chip(18);
      motor_frame(combo < 2 ? scombos[combo] : sel);
      if (recorde != 0 || fila_n != 3 || j_hp != 500 ||
          estado != (combo == 0 ? T_PAUSA :
                     combo == 1 ? T_CUSTOM : T_LUTA))
        dirsel_ok = 0;
    }
    /* item/mina pendentes renascendo com area roubada */
    for (int area = 1; area <= 2; area++)
      for (int alvo = 0; alvo < 2; alvo++)
        for (int drop = 0; drop < 2; drop++) {
          int chip_alvo = alvo == 0 ? -1 : 12;
          base_borda(); vitoria = 0;
          area_extra = area; area_timer = 600;
          itens[0].ativo = 1; itens[0].col = 1;
          itens[0].lin = 1; itens[0].chip = chip_alvo;
          if (drop) {
            const int pos[5][2] =
              {{0,0},{2,0},{0,1},{2,1},{0,2}};
            for (int k = 0; k < 5; k++) {
              itens[k + 1].ativo = 1;
              itens[k + 1].col = pos[k][0];
              itens[k + 1].lin = pos[k][1];
              itens[k + 1].chip = 0;
            }
          }
          fila_cheia_t();
          abatidos_v = cota_virus - 1;
          por_inimigo(0, E_CANHAO, 4, 1, 10);
          usar_chip(18); usar_chip(18); /* fecha + pendente */
          if (drop) rng_estado = 79;
          motor_frame(vazio); /* mina velha fecha a fase */
          int pend_itens = 0, pend_minas = 0;
          for (int k = 0; k < 6; k++) {
            if (itens_pendentes[k].ativo) pend_itens++;
            if (minas_pendentes[k].ativo) pend_minas++;
          }
          if (estado != T_LOJA || j_hp != 833 || moedas != 265 ||
              chip_tem(12) || pendentes_da_fase != 1 ||
              pend_itens < 1 ||
              pend_itens > (drop ? 6 : 2) ||
              (drop && pend_itens != 6) || pend_minas != 1 ||
              drops_adiados_n != 0 ||
              pend_area_extra != area || pend_area_timer != 600)
            dirsel_ok = 0;
          motor_frame(start); /* fase nova */
          spawn_timer = 100000;
          int limite = 2 + area;
          int sob = 0, fora = 0, lava = 0, empilhado = 0;
          int mina_col = -1, minas_n = 0;
          for (int k = 0; k < 6; k++) if (itens[k].ativo) {
            if (itens[k].col == j_col && itens[k].lin == j_lin)
              sob = 1;
            if (itens[k].col > limite) fora = 1;
            if (paineis[itens[k].col][itens[k].lin] == P_LAVA)
              lava = 1;
            for (int m = k + 1; m < 6; m++)
              if (itens[m].ativo && itens[m].col == itens[k].col &&
                  itens[m].lin == itens[k].lin)
                empilhado = 1;
          }
          for (int k = 0; k < 6; k++) if (minas[k].ativo) {
            mina_col = minas[k].col; minas_n++;
          }
          int itens_fase2 = itens_ativos_t();
          if (estado != T_LUTA || fase != 2 || j_hp != 833 ||
              itens_fase2 != pend_itens || sob || fora || lava ||
              empilhado || chip_tem(12) ||
              area_extra != area || area_timer != 600 ||
              minas_n != 1 || mina_col <= limite || mina_col > 5 ||
              (area == 2 && mina_col != 5))
            dirsel_ok = 0;
          motor_frame(vazio); /* parado nao coleta de longe */
          for (int passo = 0; passo < 12; passo++) {
            int slot = -1;
            for (int k = 0; k < 6; k++)
              if (itens[k].ativo && itens[k].chip == chip_alvo)
                slot = k;
            if (slot < 0) break;
            for (int i = 0; i < 20 && mover_cd > 0; i++)
              motor_frame(vazio);
            if (itens[slot].col > j_col) motor_frame(dir);
            else if (itens[slot].col < j_col) motor_frame(esq);
            else if (itens[slot].lin > j_lin) motor_frame(baixo);
            else if (itens[slot].lin < j_lin) motor_frame(cima);
            else { dirsel_ok = 0; break; }
          }
          minas_n = 0;
          for (int k = 0; k < 6; k++)
            if (minas[k].ativo) minas_n++;
          if (itens_ativos_t() != itens_fase2 - 1 ||
              fila_n != 5 || minas_n != 1 ||
              (alvo == 0 ? (j_hp != 863 || chip_tem(12))
                         : (j_hp != 833 || !chip_tem(12))))
            dirsel_ok = 0;
        }
    /* area expirando logo depois do renascimento */
    {
      base_borda(); vitoria = 0;
      area_extra = 2; area_timer = 2;
      const int pos[6][2] =
        {{1,1},{0,0},{2,0},{0,1},{2,1},{0,2}};
      for (int k = 0; k < 6; k++) {
        itens[k].ativo = 1; itens[k].col = pos[k][0];
        itens[k].lin = pos[k][1];
        itens[k].chip = k == 0 ? -1 : 0;
      }
      fila_cheia_t();
      abatidos_v = cota_virus - 1;
      por_inimigo(0, E_CANHAO, 4, 1, 10);
      usar_chip(18); usar_chip(18);
      rng_estado = 79;
      motor_frame(vazio);
      if (estado != T_LOJA || pend_area_extra != 2 ||
          pend_area_timer != 2 || drops_adiados_n != 0)
        dirsel_ok = 0;
      rng_estado = 12345; /* semente do renascimento */
      motor_frame(start);
      spawn_timer = 100000;
      int roubada = 0, sob = 0, mina_col = -1;
      for (int k = 0; k < 6; k++) if (itens[k].ativo) {
        if (itens[k].col >= 3) roubada++;
        if (itens[k].col == j_col && itens[k].lin == j_lin)
          sob = 1;
      }
      for (int k = 0; k < 6; k++)
        if (minas[k].ativo) mina_col = minas[k].col;
      if (estado != T_LUTA || fase != 2 ||
          itens_ativos_t() != 6 || roubada < 1 || sob ||
          mina_col != 5 || area_extra != 2 || area_timer != 2)
        dirsel_ok = 0;
      motor_frame(vazio); /* timer 2 -> 1 */
      motor_frame(vazio); /* timer 1 -> 0: expira */
      int fora = 0, empilhado = 0;
      sob = 0; mina_col = -1;
      for (int k = 0; k < 6; k++) if (itens[k].ativo) {
        if (itens[k].col > 2) fora = 1;
        if (itens[k].col == j_col && itens[k].lin == j_lin)
          sob = 1;
        for (int m = k + 1; m < 6; m++)
          if (itens[m].ativo && itens[m].col == itens[k].col &&
              itens[m].lin == itens[k].lin)
            empilhado = 1;
      }
      int minas_n = 0;
      for (int k = 0; k < 6; k++) if (minas[k].ativo) {
        mina_col = minas[k].col; minas_n++;
      }
      if (area_extra != 0 || area_timer != 0 ||
          itens_ativos_t() != 6 || fora || sob || empilhado ||
          minas_n != 1 || mina_col != 5 || j_hp != 833 ||
          j_col != 1 || j_lin != 1)
        dirsel_ok = 0;
      for (int passo = 0; passo < 12; passo++) {
        int slot = -1;
        for (int k = 0; k < 6; k++)
          if (itens[k].ativo && itens[k].chip == -1) slot = k;
        if (slot < 0) break;
        for (int i = 0; i < 20 && mover_cd > 0; i++)
          motor_frame(vazio);
        if (itens[slot].col > j_col) motor_frame(dir);
        else if (itens[slot].col < j_col) motor_frame(esq);
        else if (itens[slot].lin > j_lin) motor_frame(baixo);
        else if (itens[slot].lin < j_lin) motor_frame(cima);
        else { dirsel_ok = 0; break; }
      }
      if (j_hp != 863 || itens_ativos_t() != 5) dirsel_ok = 0;
    }
    /* cota ja completa com area ativa e mina pendente */
    {
      base_borda(); vitoria = 0;
      area_extra = 2; area_timer = 600;
      itens[0].ativo = 1; itens[0].col = 1;
      itens[0].lin = 1; itens[0].chip = 12;
      fila_cheia_t();
      por_inimigo(0, E_CANHAO, 5, 1, 1000);
      usar_chip(18); /* mina em (5,1) */
      memset(inimigos, 0, sizeof inimigos);
      abatidos_v = cota_virus;
      motor_frame(vazio); /* cota completa: loja direto */
      if (estado != T_LOJA || j_hp != 833 || moedas != 240 ||
          chip_tem(12) || pend_area_extra != 2 ||
          pend_area_timer != 600 || !minas_pendentes[0].ativo)
        dirsel_ok = 0;
      motor_frame(start);
      spawn_timer = 100000;
      int sob = 0, fora = 0, mina_col = -1, minas_n = 0;
      for (int k = 0; k < 6; k++) if (itens[k].ativo) {
        if (itens[k].col == j_col && itens[k].lin == j_lin)
          sob = 1;
        if (itens[k].col > 4) fora = 1;
      }
      for (int k = 0; k < 6; k++) if (minas[k].ativo) {
        mina_col = minas[k].col; minas_n++;
      }
      if (estado != T_LUTA || fase != 2 ||
          itens_ativos_t() != 1 || sob || fora || minas_n != 1 ||
          mina_col != 5 || area_extra != 2 ||
          area_timer != 600 || j_hp != 833)
        dirsel_ok = 0;
      for (int passo = 0; passo < 12; passo++) {
        int slot = -1;
        for (int k = 0; k < 6; k++)
          if (itens[k].ativo && itens[k].chip == 12) slot = k;
        if (slot < 0) break;
        for (int i = 0; i < 20 && mover_cd > 0; i++)
          motor_frame(vazio);
        if (itens[slot].col > j_col) motor_frame(dir);
        else if (itens[slot].col < j_col) motor_frame(esq);
        else if (itens[slot].lin > j_lin) motor_frame(baixo);
        else if (itens[slot].lin < j_lin) motor_frame(cima);
        else { dirsel_ok = 0; break; }
      }
      if (!chip_tem(12) || j_hp != 833 ||
          itens_ativos_t() != 0 || fila_n != 5)
        dirsel_ok = 0;
    }
    conferir(dirsel_ok,
             "direcional e SELECT no fim e renascimento com area roubada");
  }

  /* diagonal e B/L/R com direcional no fim da cota (passo
     diagonal nao coleta depois do fim, buster solto espera na
     virada e cancela na troca de fase, L/R nao gira a fila) e
     item/mina pendentes renascendo em fase com paineis
     especiais nas colunas roubadas (lava, gelo e rachado da
     fase 5 em diante), com drop adiado nesse meio. */
  {
    int diag_ok = 1;
    Entrada vazio = {0}, start = {0};
    start.start = 1;
  /* diagonal (+B/L/R) nos fechamentos */
  Entrada diag[4] = {{0}, {0}, {0}, {0}};
  diag[0].dir = 1; diag[0].baixo = 1;
  diag[1].dir = 1; diag[1].cima = 1;
  diag[2].esq = 1; diag[2].baixo = 1;
  diag[3].esq = 1; diag[3].cima = 1;
  const int dest[4][2] = {{2,2},{2,0},{0,2},{0,0}};
  for (int d = 0; d < 4; d++)
    for (int extra = 0; extra < 4; extra++) /* 0 nada 1 B 2 L 3 R */
      for (int volta = 0; volta < 6; volta++) {
        if (d > 0 && volta != 0 && volta != 3) continue;
        if (d > 0 && extra > 0) continue;
        Entrada in = diag[d];
        if (extra == 1) in.b = 1;
        if (extra == 2) in.l = 1;
        if (extra == 3) in.r = 1;
        montar_fechamento_t(volta);
        itens[0].ativo = 1; itens[0].col = dest[d][0];
        itens[0].lin = dest[d][1]; itens[0].chip = -1;
        motor_frame(in);
        int ok = estado == estado_fim_t(volta) &&
                 j_hp == hp_fim_t(volta) && j_col == 1 && j_lin == 1 &&
                 fila_n == 3 && fila_chips[0] == 4 &&
                 especial_medidor == 100 && custom_medidor == 720 &&
                 loja_sel == 0 && !carregando &&
                 tiros_jogador_t() == 0 &&
                 (volta < 4 ? recorde == 0 : vitoria == 1);
        motor_frame(in); /* segurado: diagonal/L/R perdidos;
           B segurado comeca a carregar na virada (igual B
           sozinho), na loja/fim nao sai nem carrega */
        ok = ok && estado == estado_fim_t(volta) &&
             j_hp == hp_fim_t(volta) && j_col == 1 && j_lin == 1 &&
             fila_n == 3 && fila_chips[0] == 4 && loja_sel == 0 &&
             (extra == 1 && volta < 2 ? carregando : !carregando) &&
             tiros_jogador_t() == 0;
        diag_ok = diag_ok && ok;
        motor_frame(vazio); /* solta: B da virada atira 1x */
        int tiros_antes = tiros_jogador_t();
        if (volta < 2) {
          motor_frame(in);
          ok = j_col == dest[d][0] && j_lin == dest[d][1] &&
               !itens[0].ativo && j_hp == 530;
          if (extra == 1) {
            ok = ok && tiros_antes == 1 && carregando;
            for (int i = 0; i < 10; i++) motor_frame(in);
            motor_frame(vazio); /* solta apos o cooldown: atira */
            ok = ok && !carregando &&
                 tiros_jogador_t() == tiros_antes + 1;
          } else if (extra >= 2) {
            ok = ok && fila_n == 3 && fila_chips[0] == 1 &&
                 fila_chips[2] == 4;
          } else ok = ok && fila_chips[0] == 4;
          diag_ok = diag_ok && ok;
        } else if (volta < 4) {
          /* na loja reapertar: vertical navega 1x e vence
             B/L/R do mesmo quadro; nao sai nem pagina */
          motor_frame(in);
          int sel_esperado = diag[d].baixo ? 1 : TOTAL_CHIPS - 1;
          ok = estado == T_LOJA && loja_sel == sel_esperado &&
               fila_chips[0] == 4;
          motor_frame(in); /* segurado nao repete */
          ok = ok && estado == T_LOJA && loja_sel == sel_esperado;
          diag_ok = diag_ok && ok;
        } else {
          for (int i = 0; i < 45; i++) motor_frame(vazio);
          motor_frame(in); /* diagonal/B/L/R nao saem do fim */
          diag_ok = diag_ok && estado == T_FIM;
        }
      }
  /* controle sem fechar: diagonal+B/L age no mesmo quadro */
  for (int extra = 1; extra <= 2; extra++) {
    base_borda(); vitoria = 0;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 2;
    itens[0].chip = -1;
    por_inimigo(0, E_CANHAO, 4, 1, 10);
    por_inimigo(1, E_CANHAO, 5, 0, 1000);
    usar_chip(18);
    Entrada in = diag[0];
    if (extra == 1) in.b = 1; else in.l = 1;
    motor_frame(in);
    int ok = estado == T_LUTA && j_col == 2 && j_lin == 2 &&
             !itens[0].ativo && j_hp == 530 &&
             (extra == 1 ? carregando
                         : (fila_chips[0] == 1 && fila_chips[2] == 4));
    diag_ok = diag_ok && ok;
  }

  /* L/R sozinhos nos 6 fechamentos */
  for (int lado = 0; lado < 2; lado++)
    for (int volta = 0; volta < 6; volta++) {
      Entrada in = {0};
      if (lado == 0) in.l = 1; else in.r = 1;
      montar_fechamento_t(volta);
      motor_frame(in);
      int ok = estado == estado_fim_t(volta) &&
               j_hp == hp_fim_t(volta) && fila_n == 3 &&
               fila_chips[0] == 4 && loja_sel == 0;
      motor_frame(in); /* segurado: nao gira nem pagina */
      ok = ok && estado == estado_fim_t(volta) &&
           fila_chips[0] == 4 && loja_sel == 0;
      diag_ok = diag_ok && ok;
      motor_frame(vazio);
      motor_frame(in); /* reapertar legitimo */
      if (volta < 2)
        ok = estado == T_LUTA && fila_chips[0] == 1 &&
             fila_chips[2] == 4;
      else if (volta < 4)
        ok = estado == T_LOJA &&
             loja_sel == (lado == 0 ? TOTAL_CHIPS - 6 : 6) &&
             fila_chips[0] == 4;
      else {
        for (int i = 0; i < 45; i++) motor_frame(vazio);
        motor_frame(in);
        ok = estado == T_FIM;
      }
      diag_ok = diag_ok && ok;
    }

  /* B apertado no fechamento, segurado e solto depois */
  for (int volta = 0; volta < 6; volta++) {
    Entrada in = {0}; in.b = 1;
    montar_fechamento_t(volta);
    motor_frame(in);
    int ok = estado == estado_fim_t(volta) && !carregando &&
             tiros_jogador_t() == 0 && j_hp == hp_fim_t(volta);
    motor_frame(in); /* segurado */
    ok = ok && estado == estado_fim_t(volta) &&
         tiros_jogador_t() == 0 &&
         (volta < 2 ? carregando : !carregando);
    diag_ok = diag_ok && ok;
    motor_frame(vazio); /* solta */
    if (volta < 2) {
      ok = tiros_jogador_t() == 1 && !carregando;
      diag_ok = diag_ok && ok;
    } else if (volta < 4) {
      ok = estado == T_LOJA && tiros_jogador_t() == 0;
      motor_frame(in); /* reapertar B sai da loja */
      spawn_timer = 100000;
      ok = ok && estado == T_LUTA && fase == 2 &&
           tiros_jogador_t() == 0 && !carregando;
      motor_frame(in); /* B segurado da saida nao carrega */
      ok = ok && !carregando && tiros_jogador_t() == 0;
      motor_frame(vazio);
      motor_frame(in); /* B novo carrega */
      ok = ok && carregando;
      motor_frame(vazio); /* e atira ao soltar */
      ok = ok && tiros_jogador_t() == 1;
      diag_ok = diag_ok && ok;
    } else {
      for (int i = 0; i < 45; i++) motor_frame(vazio);
      motor_frame(in);
      diag_ok = diag_ok && estado == T_FIM && tiros_jogador_t() == 0;
    }
  }

  /* B carregando solto no quadro do fechamento: espera na
     virada, cancela na troca de fase/fim */
  for (int volta = 0; volta < 6; volta++) {
    montar_fechamento_t(volta);
    carregando = 1; carga = 10; ant.b = 1;
    motor_frame(vazio); /* solta justo no fechamento */
    int ok = estado == estado_fim_t(volta) &&
             tiros_jogador_t() == 0 && j_hp == hp_fim_t(volta);
    diag_ok = diag_ok && ok;
    if (volta < 2) {
      motor_frame(vazio); /* virada: o tiro guardado sai 1x */
      ok = tiros_jogador_t() == 1 && !carregando;
      motor_frame(vazio);
      ok = ok && tiros_jogador_t() <= 1;
      diag_ok = diag_ok && ok;
    } else if (volta < 4) {
      motor_frame(start); /* fase nova cancela a carga */
      spawn_timer = 100000;
      ok = estado == T_LUTA && fase == 2 && !carregando &&
           tiros_jogador_t() == 0;
      motor_frame(vazio);
      ok = ok && tiros_jogador_t() == 0;
      Entrada in = {0}; in.b = 1;
      motor_frame(in);
      ok = ok && carregando;
      motor_frame(vazio);
      ok = ok && tiros_jogador_t() == 1;
      diag_ok = diag_ok && ok;
    } else {
      for (int i = 0; i < 45; i++) motor_frame(vazio);
      diag_ok = diag_ok && estado == T_FIM && tiros_jogador_t() == 0;
    }
  }

  /* item/mina pendentes renascendo em fase 5..8 (paineis
     especiais nas colunas roubadas), area 1/2, com/sem drop */
  for (int origem = 4; origem <= 7; origem++)
    for (int area = 1; area <= 2; area++)
      for (int alvo = 0; alvo < 2; alvo++)
        for (int drop = 0; drop < 2; drop++) {
          if (origem < 7 && alvo == 1 && drop == 1) continue;
          int chip_alvo = alvo == 0 ? -1 : 12;
          base_borda(); vitoria = 0; fase = origem;
          area_extra = area; area_timer = 600;
          itens[0].ativo = 1; itens[0].col = 1;
          itens[0].lin = 1; itens[0].chip = chip_alvo;
          if (drop) {
            const int pos[5][2] =
              {{0,0},{2,0},{0,1},{2,1},{0,2}};
            for (int k = 0; k < 5; k++) {
              itens[k + 1].ativo = 1;
              itens[k + 1].col = pos[k][0];
              itens[k + 1].lin = pos[k][1];
              itens[k + 1].chip = 0;
            }
          }
          fila_cheia_t();
          abatidos_v = cota_virus - 1;
          por_inimigo(0, E_CANHAO, 4, 1, 10);
          usar_chip(18); usar_chip(18);
          if (drop) rng_estado = 79;
          motor_frame(vazio); /* mina velha fecha a fase */
          int pend_itens = 0, pend_minas = 0;
          for (int k = 0; k < 6; k++) {
            if (itens_pendentes[k].ativo) pend_itens++;
            if (minas_pendentes[k].ativo) pend_minas++;
          }
          int moedas_loja = 185 + 80 * origem;
          int ok = estado == T_LOJA && j_hp == 833 &&
                   moedas == moedas_loja && !chip_tem(12) &&
                   pendentes_da_fase == 1 && pend_minas == 1 &&
                   drops_adiados_n == 0 &&
                   pend_area_extra == area &&
                   pend_area_timer == 600 &&
                   (drop ? pend_itens == 6
                         : pend_itens >= 1 && pend_itens <= 2);
          diag_ok = diag_ok && ok;
          motor_frame(start); /* fase nova especial */
          spawn_timer = 100000;
          int limite = 2 + area;
          int sob = 0, fora = 0, lava = 0, buraco = 0, emp = 0;
          int mina_col = -1, mina_lin = -1, minas_n = 0;
          for (int k = 0; k < 6; k++) if (itens[k].ativo) {
            if (itens[k].col == j_col && itens[k].lin == j_lin)
              sob = 1;
            if (itens[k].col > limite) fora = 1;
            if (paineis[itens[k].col][itens[k].lin] == P_LAVA)
              lava = 1;
            if (paineis[itens[k].col][itens[k].lin] == P_BURACO)
              buraco = 1;
            for (int m = k + 1; m < 6; m++)
              if (itens[m].ativo &&
                  itens[m].col == itens[k].col &&
                  itens[m].lin == itens[k].lin) emp = 1;
          }
          for (int k = 0; k < 6; k++) if (minas[k].ativo) {
            mina_col = minas[k].col; mina_lin = minas[k].lin;
            minas_n++;
          }
          int itens_nova = itens_ativos_t();
          int mina_painel = minas_n == 1
            ? paineis[mina_col][mina_lin] : -1;
          ok = estado == T_LUTA && fase == origem + 1 &&
               j_hp == 833 && itens_nova == pend_itens && !sob &&
               !fora && !lava && !buraco && !emp && !chip_tem(12) &&
               area_extra == area && area_timer == 600 &&
               minas_n == 1 && mina_col > limite && mina_col <= 5 &&
               mina_painel != P_BURACO &&
               (area == 2 ? mina_col == 5 : mina_col == 4);
          diag_ok = diag_ok && ok;
          /* parado nao coleta; passo coleta o alvo 1x mesmo
             com gelo/rachado no caminho da fase especial */
          motor_frame(vazio);
          Entrada dir = {0}, esq = {0}, cima = {0}, baixo = {0};
          dir.dir = 1; esq.esq = 1; cima.cima = 1; baixo.baixo = 1;
          for (int passo = 0; passo < 16; passo++) {
            int slot = -1;
            for (int k = 0; k < 6; k++)
              if (itens[k].ativo && itens[k].chip == chip_alvo)
                slot = k;
            if (slot < 0) break;
            for (int i = 0; i < 20 && mover_cd > 0; i++)
              motor_frame(vazio);
            if (itens[slot].col > j_col) motor_frame(dir);
            else if (itens[slot].col < j_col) motor_frame(esq);
            else if (itens[slot].lin > j_lin) motor_frame(baixo);
            else if (itens[slot].lin < j_lin) motor_frame(cima);
            else break;
          }
          minas_n = 0;
          for (int k = 0; k < 6; k++)
            if (minas[k].ativo) minas_n++;
          ok = itens_ativos_t() == itens_nova - 1 && fila_n == 5 &&
               minas_n == 1 &&
               (alvo == 0 ? (j_hp == 863 && !chip_tem(12))
                          : (j_hp == 833 && chip_tem(12)));
          diag_ok = diag_ok && ok;
        }

  /* area expirando logo depois do renascimento na fase 8:
     itens voltam da coluna roubada sem cair em lava/buraco/
     jogador (rachado/gelo da area permanente sao coletaveis) */
  {
    base_borda(); vitoria = 0; fase = 7;
    area_extra = 2; area_timer = 2;
    const int pos[6][2] =
      {{1,1},{0,0},{2,0},{0,1},{2,1},{0,2}};
    for (int k = 0; k < 6; k++) {
      itens[k].ativo = 1; itens[k].col = pos[k][0];
      itens[k].lin = pos[k][1];
      itens[k].chip = k == 0 ? -1 : 0;
    }
    fila_cheia_t();
    abatidos_v = cota_virus - 1;
    por_inimigo(0, E_CANHAO, 4, 1, 10);
    usar_chip(18); usar_chip(18);
    rng_estado = 79;
    motor_frame(vazio);
    int ok = estado == T_LOJA && pend_area_extra == 2 &&
             pend_area_timer == 2 && drops_adiados_n == 0;
    rng_estado = 12345;
    motor_frame(start); /* fase 8 */
    spawn_timer = 100000;
    int roubada = 0, sob = 0, lava = 0, mina_col = -1;
    for (int k = 0; k < 6; k++) if (itens[k].ativo) {
      if (itens[k].col >= 3) roubada++;
      if (itens[k].col == j_col && itens[k].lin == j_lin) sob = 1;
      if (paineis[itens[k].col][itens[k].lin] == P_LAVA) lava = 1;
    }
    for (int k = 0; k < 6; k++)
      if (minas[k].ativo) mina_col = minas[k].col;
    diag_ok = diag_ok && ok && fase == 8 && itens_ativos_t() == 6 && roubada >= 1 && !sob && !lava && mina_col == 5 && area_extra == 2 && area_timer == 2;
    motor_frame(vazio);
    motor_frame(vazio); /* expira */
    int fora = 0, emp = 0, buraco = 0, minas_n = 0;
    sob = 0; lava = 0; mina_col = -1;
    for (int k = 0; k < 6; k++) if (itens[k].ativo) {
      if (itens[k].col > 2) fora = 1;
      if (itens[k].col == j_col && itens[k].lin == j_lin) sob = 1;
      if (paineis[itens[k].col][itens[k].lin] == P_LAVA) lava = 1;
      if (paineis[itens[k].col][itens[k].lin] == P_BURACO)
        buraco = 1;
      for (int m = k + 1; m < 6; m++)
        if (itens[m].ativo && itens[m].col == itens[k].col &&
            itens[m].lin == itens[k].lin) emp = 1;
    }
    for (int k = 0; k < 6; k++) if (minas[k].ativo) {
      mina_col = minas[k].col; minas_n++;
    }
    diag_ok = diag_ok && area_extra == 0 && area_timer == 0 && itens_ativos_t() == 6 && !fora && !sob && !lava && !buraco && !emp && minas_n == 1 && mina_col == 5 && j_hp == 833 && j_col == 1 && j_lin == 1;
  }

    conferir(diag_ok,
             "diagonal e B/L/R no fim e renascimento em painel especial");
  }

  /* opostos simultaneos e diagonal com destino bloqueado no
     fim da cota (esq+dir/cima+baixo se cancelam na luta sem
     coletar depois do fim, diagonal bloqueada tenta um eixo
     so na virada) e item/mina pendentes varios renascendo em
     fase especial com area dupla (6 itens + 2-4 minas; sem
     painel inimigo livre a mina excedente se encerra sem
     sumir item), com drop adiado */
  {
    int op_ok = 1;
    Entrada vazio = {0}, start = {0};
    start.start = 1;
    Entrada opostos[3] = {{0}, {0}, {0}};
    opostos[0].esq = 1; opostos[0].dir = 1;
    opostos[1].cima = 1; opostos[1].baixo = 1;
    opostos[2].esq = 1; opostos[2].dir = 1;
    opostos[2].cima = 1; opostos[2].baixo = 1;
    for (int o = 0; o < 3; o++)
      for (int volta = 0; volta < 6; volta++) {
        montar_fechamento_t(volta);
        const int pos[4][2] = {{0,1},{2,1},{1,0},{1,2}};
        for (int k = 0; k < 4; k++) {
          itens[k].ativo = 1; itens[k].col = pos[k][0];
          itens[k].lin = pos[k][1]; itens[k].chip = -1;
        }
        rng_estado = 1; /* morte da mina sem drop */
        motor_frame(opostos[o]);
        op_ok = op_ok && estado == estado_fim_t(volta) &&
                j_hp == hp_fim_t(volta) && j_col == 1 &&
                j_lin == 1 && itens_ativos_t() == 4 &&
                loja_sel == 0 && fila_chips[0] == 4;
        motor_frame(opostos[o]); /* segurado perdido */
        op_ok = op_ok && estado == estado_fim_t(volta) &&
                j_col == 1 && j_lin == 1 &&
                itens_ativos_t() == 4 && loja_sel == 0;
        motor_frame(vazio);
        motor_frame(opostos[o]); /* reapertar */
        if (volta < 2) {
          op_ok = op_ok && estado == T_LUTA && j_hp == 500 &&
                  j_col == 1 && j_lin == 1 &&
                  itens_ativos_t() == 4;
          motor_frame(opostos[o]);
          op_ok = op_ok && j_col == 1 && j_lin == 1 &&
                  itens_ativos_t() == 4;
        } else if (volta < 4) {
          int sel = o == 0 ? 0 : 1; /* baixo vence cima na loja */
          op_ok = op_ok && estado == T_LOJA && loja_sel == sel &&
                  itens_ativos_t() == 4;
          motor_frame(opostos[o]);
          op_ok = op_ok && estado == T_LOJA && loja_sel == sel;
        } else {
          for (int i = 0; i < 45; i++) motor_frame(vazio);
          motor_frame(opostos[o]);
          op_ok = op_ok && estado == T_FIM &&
                  itens_ativos_t() == 4;
        }
      }
    /* oposto com um lado ja segurado */
    for (int eixo = 0; eixo < 2; eixo++)
      for (int volta = 0; volta < 6; volta++) {
        montar_fechamento_t(volta);
        const int pos[4][2] = {{0,1},{2,1},{1,0},{1,2}};
        for (int k = 0; k < 4; k++) {
          itens[k].ativo = 1; itens[k].col = pos[k][0];
          itens[k].lin = pos[k][1]; itens[k].chip = -1;
        }
        Entrada ambos = {0}, so_segurado = {0}, reapertar = {0};
        if (eixo == 0) {
          ant.dir = 1; ambos.esq = 1; ambos.dir = 1;
          so_segurado.dir = 1; reapertar.dir = 1;
        } else {
          ant.cima = 1; ambos.cima = 1; ambos.baixo = 1;
          so_segurado.cima = 1; reapertar.baixo = 1;
        }
        rng_estado = 1;
        motor_frame(ambos);
        op_ok = op_ok && estado == estado_fim_t(volta) &&
                j_hp == hp_fim_t(volta) && j_col == 1 &&
                j_lin == 1 && itens_ativos_t() == 4 &&
                loja_sel == 0;
        motor_frame(ambos);
        motor_frame(so_segurado); /* solta o novo, mantem o velho */
        op_ok = op_ok && estado == estado_fim_t(volta) &&
                j_col == 1 && j_lin == 1 &&
                itens_ativos_t() == 4 && loja_sel == 0;
        motor_frame(vazio);
        if (volta < 2) {
          motor_frame(reapertar);
          op_ok = op_ok &&
                  (eixo == 0 ? (j_col == 2 && j_lin == 1)
                             : (j_col == 1 && j_lin == 2)) &&
                  j_hp == 530 && itens_ativos_t() == 3;
        } else if (volta < 4) {
          motor_frame(reapertar);
          op_ok = op_ok && estado == T_LOJA &&
                  loja_sel == (eixo == 0 ? 0 : 1) &&
                  itens_ativos_t() == 4;
        } else {
          for (int i = 0; i < 45; i++) motor_frame(vazio);
          motor_frame(reapertar);
          op_ok = op_ok && estado == T_FIM;
        }
      }
    /* oposto cancelado + um eixo livre */
    for (int caso = 0; caso < 2; caso++)
      for (int volta = 0; volta < 6; volta++) {
        montar_fechamento_t(volta);
        const int pos[4][2] = {{0,1},{2,1},{1,0},{1,2}};
        for (int k = 0; k < 4; k++) {
          itens[k].ativo = 1; itens[k].col = pos[k][0];
          itens[k].lin = pos[k][1]; itens[k].chip = -1;
        }
        Entrada in = {0};
        if (caso == 0) { in.esq = 1; in.dir = 1; in.baixo = 1; }
        else { in.cima = 1; in.baixo = 1; in.dir = 1; }
        rng_estado = 1;
        motor_frame(in);
        op_ok = op_ok && estado == estado_fim_t(volta) &&
                j_hp == hp_fim_t(volta) && j_col == 1 &&
                j_lin == 1 && itens_ativos_t() == 4 &&
                loja_sel == 0;
        motor_frame(in);
        op_ok = op_ok && estado == estado_fim_t(volta) &&
                j_col == 1 && j_lin == 1 &&
                itens_ativos_t() == 4 && loja_sel == 0;
        motor_frame(vazio);
        motor_frame(in);
        if (volta < 2) {
          op_ok = op_ok &&
                  (caso == 0 ? (j_col == 1 && j_lin == 2)
                             : (j_col == 2 && j_lin == 1)) &&
                  j_hp == 530 && itens_ativos_t() == 3;
        } else if (volta < 4) {
          op_ok = op_ok && estado == T_LOJA && loja_sel == 1 &&
                  itens_ativos_t() == 4;
        } else {
          for (int i = 0; i < 45; i++) motor_frame(vazio);
          motor_frame(in);
          op_ok = op_ok && estado == T_FIM;
        }
      }
    /* diagonal com destino bloqueado nos fechamentos */
    for (int volta = 0; volta < 6; volta++) {
      montar_fechamento_t(volta);
      paineis[2][2] = P_BURACO;
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
      itens[0].chip = -1;
      itens[1].ativo = 1; itens[1].col = 1; itens[1].lin = 2;
      itens[1].chip = -1;
      Entrada in = {0}; in.dir = 1; in.baixo = 1;
      rng_estado = 1;
      motor_frame(in);
      op_ok = op_ok && estado == estado_fim_t(volta) &&
              j_hp == hp_fim_t(volta) && j_col == 1 &&
              j_lin == 1 && itens_ativos_t() == 2 &&
              loja_sel == 0;
      motor_frame(in); /* segurada: nenhum eixo sai */
      op_ok = op_ok && estado == estado_fim_t(volta) &&
              j_col == 1 && j_lin == 1 &&
              itens_ativos_t() == 2 && loja_sel == 0;
      motor_frame(vazio);
      motor_frame(in); /* reapertar */
      if (volta < 2) {
        op_ok = op_ok && estado == T_LUTA && j_col == 2 &&
                j_lin == 1 && j_hp == 530 && !itens[0].ativo &&
                itens[1].ativo;
      } else if (volta < 4) {
        op_ok = op_ok && estado == T_LOJA && loja_sel == 1 &&
                itens_ativos_t() == 2;
        motor_frame(in);
        op_ok = op_ok && estado == T_LOJA && loja_sel == 1;
      } else {
        for (int i = 0; i < 45; i++) motor_frame(vazio);
        motor_frame(in);
        op_ok = op_ok && estado == T_FIM &&
                itens_ativos_t() == 2;
      }
    }
    /* controles sem fechar: ordem dos eixos, bloqueios, gelo */
    {
      Entrada in = {0}; in.dir = 1; in.baixo = 1;
      base_borda(); vitoria = 0;
      paineis[2][2] = P_BURACO; paineis[2][1] = P_BURACO;
      itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 2;
      itens[0].chip = -1;
      por_inimigo(0, E_CANHAO, 5, 0, 1000);
      motor_frame(in);
      op_ok = op_ok && j_col == 1 && j_lin == 2 && j_hp == 530 &&
              itens_ativos_t() == 0;
      base_borda(); vitoria = 0;
      paineis[2][2] = P_BURACO; paineis[2][1] = P_BURACO;
      paineis[1][2] = P_BURACO;
      itens[0].ativo = 1; itens[0].col = 0; itens[0].lin = 1;
      itens[0].chip = -1;
      por_inimigo(0, E_CANHAO, 5, 0, 1000);
      motor_frame(in);
      op_ok = op_ok && j_col == 1 && j_lin == 1 && j_hp == 500 &&
              itens_ativos_t() == 1 && mover_cd == 0;
      motor_frame(vazio);
      Entrada esq = {0}; esq.esq = 1;
      motor_frame(esq);
      op_ok = op_ok && j_col == 0 && j_lin == 1 && j_hp == 530 &&
              itens_ativos_t() == 0;
      base_borda(); vitoria = 0;
      por_inimigo(0, E_CANHAO, 2, 2, 1000);
      por_inimigo(1, E_CANHAO, 5, 0, 1000);
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
      itens[0].chip = -1;
      motor_frame(in);
      op_ok = op_ok && j_col == 2 && j_lin == 1 && j_hp == 530 &&
              inimigos[0].ativo && inimigos[0].col == 2 &&
              inimigos[0].lin == 2;
      base_borda(); vitoria = 0;
      j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 2;
      itens[0].chip = -1;
      por_inimigo(0, E_CANHAO, 5, 0, 1000);
      motor_frame(in);
      op_ok = op_ok && j_col == 2 && j_lin == 2 && j_hp == 530 &&
              itens_ativos_t() == 0;
      base_borda(); vitoria = 0;
      area_extra = 1; area_timer = 600;
      paineis[2][2] = P_BURACO; paineis[2][1] = P_GELO;
      itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
      itens[0].chip = -1;
      por_inimigo(0, E_CANHAO, 5, 0, 1000);
      motor_frame(in);
      op_ok = op_ok && j_col == 3 && j_lin == 1 && j_hp == 530 &&
              itens_ativos_t() == 0;
      base_borda(); vitoria = 0;
      j_col = 1; j_lin = 0; j_x = centro_x(1); j_y = centro_y(0);
      paineis[2][1] = P_BURACO; paineis[2][0] = P_BURACO;
      paineis[1][1] = P_GELO;
      itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 2;
      itens[0].chip = -1;
      por_inimigo(0, E_CANHAO, 5, 0, 1000);
      motor_frame(in);
      op_ok = op_ok && j_col == 1 && j_lin == 2 && j_hp == 530 &&
              itens_ativos_t() == 0;
      base_borda(); vitoria = 0;
      j_col = 0; j_lin = 0; j_x = centro_x(0); j_y = centro_y(0);
      paineis[1][1] = P_GELO;
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 2;
      itens[0].chip = -1;
      por_inimigo(0, E_CANHAO, 5, 0, 1000);
      motor_frame(in);
      op_ok = op_ok && j_col == 2 && j_lin == 2 && j_hp == 530 &&
              itens_ativos_t() == 0;
    }
    /* varios pendentes em fase especial com area dupla */
    for (int origem = 4; origem <= 7; origem++)
      for (int pend_minas = 2; pend_minas <= 4; pend_minas++)
        for (int alvo = 0; alvo < 2; alvo++) {
          if (alvo == 1 && !(origem == 7 && pend_minas == 3))
            continue;
          int chip_alvo = alvo == 0 ? -1 : 12;
          int plantadas = pend_minas + 1;
          base_borda(); vitoria = 0; fase = origem;
          area_extra = 2; area_timer = 600;
          itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 1;
          itens[0].chip = chip_alvo;
          const int pos[5][2] =
            {{0,0},{2,0},{0,1},{2,1},{0,2}};
          for (int k = 0; k < 5; k++) {
            itens[k + 1].ativo = 1;
            itens[k + 1].col = pos[k][0];
            itens[k + 1].lin = pos[k][1];
            itens[k + 1].chip = 0;
          }
          fila_cheia_t();
          abatidos_v = cota_virus - 1;
          const int linhas[5] = {1, 0, 2, 1, 0};
          for (int k = 0; k < plantadas; k++) {
            por_inimigo(0, E_CANHAO, 4, linhas[k], 1000);
            usar_chip(18);
          }
          por_inimigo(0, E_CANHAO, 4, 1, 10);
          for (int k = 1; k < plantadas; k++) {
            minas[k].timer = k + 1;
            minas[k].dano = 70 + k;
            minas[k].ordem = k + 1;
          }
          rng_estado = 79; /* drop de uma morte so */
          motor_frame(vazio); /* mina velha fecha a fase */
          int pend_itens = 0, pend_m = 0;
          for (int k = 0; k < 6; k++) {
            if (itens_pendentes[k].ativo) pend_itens++;
            if (minas_pendentes[k].ativo) pend_m++;
          }
          op_ok = op_ok && estado == T_LOJA && j_hp == 833 &&
                  moedas == 185 + 80 * origem && !chip_tem(12) &&
                  pendentes_da_fase == 1 && pend_itens == 6 &&
                  pend_m == pend_minas && drops_adiados_n == 0 &&
                  pend_area_extra == 2 && pend_area_timer == 600;
          motor_frame(start); /* fase nova especial */
          spawn_timer = 100000;
          int sob = 0, fora = 0, lava = 0, buraco = 0, emp = 0;
          int alvo_n = 0, chip0_n = 0;
          for (int k = 0; k < 6; k++) if (itens[k].ativo) {
            if (itens[k].chip == chip_alvo) alvo_n++;
            else if (itens[k].chip == 0) chip0_n++;
            if (itens[k].col == j_col && itens[k].lin == j_lin)
              sob = 1;
            if (itens[k].col > 4) fora = 1;
            if (paineis[itens[k].col][itens[k].lin] == P_LAVA)
              lava = 1;
            if (paineis[itens[k].col][itens[k].lin] == P_BURACO)
              buraco = 1;
            for (int m = k + 1; m < 6; m++)
              if (itens[m].ativo && itens[m].col == itens[k].col &&
                  itens[m].lin == itens[k].lin) emp = 1;
          }
          int restauradas = pend_minas < 3 ? pend_minas : 3;
          int minas_n = 0, mina_fora = 0, mina_emp = 0;
          int mina_buraco = 0, dano_ok = 1, timer_ok = 1;
          for (int k = 0; k < 6; k++) if (minas[k].ativo) {
            minas_n++;
            if (minas[k].col != 5) mina_fora = 1;
            if (paineis[minas[k].col][minas[k].lin] == P_BURACO)
              mina_buraco = 1;
            if (minas[k].dano < 71 ||
                minas[k].dano >= 71 + restauradas) dano_ok = 0;
            if (minas[k].timer != minas[k].dano - 69)
              timer_ok = 0;
            for (int m = k + 1; m < 6; m++)
              if (minas[m].ativo && minas[m].col == minas[k].col &&
                  minas[m].lin == minas[k].lin) mina_emp = 1;
          }
          op_ok = op_ok && estado == T_LUTA &&
                  fase == origem + 1 && j_hp == 833 &&
                  itens_ativos_t() == 6 && alvo_n == 1 &&
                  chip0_n == 5 && !sob && !fora && !lava &&
                  !buraco && !emp && !chip_tem(12) &&
                  area_extra == 2 && area_timer == 600 &&
                  minas_n == restauradas && !mina_fora &&
                  !mina_emp && !mina_buraco && dano_ok && timer_ok;
          motor_frame(vazio);
          minas_n = 0;
          for (int k = 0; k < 6; k++)
            if (minas[k].ativo) minas_n++;
          op_ok = op_ok && area_timer == 599 &&
                  itens_ativos_t() == 6 &&
                  minas_n == restauradas && j_hp == 833;
          motor_frame(vazio); /* a velha restaurada expira */
          minas_n = 0;
          int dano71 = 0;
          for (int k = 0; k < 6; k++) if (minas[k].ativo) {
            minas_n++;
            if (minas[k].dano == 71) dano71 = 1;
          }
          op_ok = op_ok && minas_n == restauradas - 1 &&
                  !dano71 && itens_ativos_t() == 6 && j_hp == 833;
          for (int k = 0; k < 6; k++)
            if (minas[k].ativo) minas[k].timer = 1000;
          int minas_antes = minas_n;
          Entrada dir = {0}, esq = {0}, cima = {0}, baixo = {0};
          dir.dir = 1; esq.esq = 1; cima.cima = 1; baixo.baixo = 1;
          for (int passo = 0; passo < 24; passo++) {
            int slot = -1;
            for (int k = 0; k < 6; k++)
              if (itens[k].ativo && itens[k].chip == chip_alvo)
                slot = k;
            if (slot < 0) break;
            for (int i = 0; i < 20 && mover_cd > 0; i++)
              motor_frame(vazio);
            if (itens[slot].col > j_col) motor_frame(dir);
            else if (itens[slot].col < j_col) motor_frame(esq);
            else if (itens[slot].lin > j_lin) motor_frame(baixo);
            else if (itens[slot].lin < j_lin) motor_frame(cima);
            else break;
          }
          minas_n = 0;
          for (int k = 0; k < 6; k++)
            if (minas[k].ativo) minas_n++;
          op_ok = op_ok && itens_ativos_t() == 5 && fila_n == 5 &&
                  minas_n == minas_antes &&
                  (alvo == 0 ? (j_hp == 863 && !chip_tem(12))
                             : (j_hp == 833 && chip_tem(12)));
        }
    /* 5 itens + drop adiado + 3 minas pendentes */
    {
      base_borda(); vitoria = 0; fase = 7;
      area_extra = 2; area_timer = 600;
      itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 1;
      itens[0].chip = 12;
      const int pos[4][2] = {{0,0},{2,0},{0,1},{2,1}};
      for (int k = 0; k < 4; k++) {
        itens[k + 1].ativo = 1;
        itens[k + 1].col = pos[k][0];
        itens[k + 1].lin = pos[k][1];
        itens[k + 1].chip = 0;
      }
      fila_cheia_t();
      abatidos_v = cota_virus - 1;
      const int linhas[4] = {1, 0, 2, 1};
      for (int k = 0; k < 4; k++) {
        por_inimigo(0, E_CANHAO, 4, linhas[k], 1000);
        usar_chip(18);
      }
      por_inimigo(0, E_CANHAO, 4, 1, 10);
      rng_estado = 79;
      motor_frame(vazio);
      int pend_itens = 0, pend_m = 0, pend_alvo = 0;
      for (int k = 0; k < 6; k++) {
        if (itens_pendentes[k].ativo) {
          pend_itens++;
          if (itens_pendentes[k].chip == 12) pend_alvo++;
        }
        if (minas_pendentes[k].ativo) pend_m++;
      }
      op_ok = op_ok && estado == T_LOJA && j_hp == 833 &&
              !chip_tem(12) && pend_itens == 6 &&
              pend_alvo == 1 && pend_m == 3 &&
              drops_adiados_n == 0;
      motor_frame(start);
      spawn_timer = 100000;
      int alvo_n = 0, sob = 0, lava = 0, buraco = 0, emp = 0;
      int minas_n = 0;
      for (int k = 0; k < 6; k++) {
        if (minas[k].ativo) minas_n++;
        if (itens[k].ativo) {
          if (itens[k].chip == 12) alvo_n++;
          if (itens[k].col == j_col && itens[k].lin == j_lin)
            sob = 1;
          if (paineis[itens[k].col][itens[k].lin] == P_LAVA)
            lava = 1;
          if (paineis[itens[k].col][itens[k].lin] == P_BURACO)
            buraco = 1;
          for (int m = k + 1; m < 6; m++)
            if (itens[m].ativo && itens[m].col == itens[k].col &&
                itens[m].lin == itens[k].lin) emp = 1;
        }
      }
      op_ok = op_ok && fase == 8 && itens_ativos_t() == 6 &&
              alvo_n == 1 && !sob && !lava && !buraco && !emp &&
              !chip_tem(12) && minas_n == 3;
    }
    conferir(op_ok,
             "opostos/diagonal bloqueada no fim e varios "
             "pendentes em fase especial");
  }

  /* rodada 2026-12-27 20:04: diagonal bloqueada saindo de
     rachado/gelo com cooldown/lento/passo no fim da cota
     (eixo que anda quebra o rachado de origem uma vez so,
     segurado nao repete) e varios pendentes com a area
     expirando logo depois do renascimento (6 itens + 3
     minas na fase 8, itens voltam da coluna roubada, minas
     seguem na coluna 5; sem painel livre o item espera em
     vez de sumir) e 4 minas pendentes com area simples
     renascendo todas nos 6 paineis inimigos, com drop
     adiado nesse meio */
  {
    int rg_ok = 1;
    Entrada vazio = {0}, start = {0}, diag = {0};
    start.start = 1; diag.dir = 1; diag.baixo = 1;
    for (int origem = 0; origem < 2; origem++)
      for (int mod = 0; mod < 5; mod++)
        for (int volta = 0; volta < 6; volta++) {
          montar_fechamento_t(volta);
          paineis[1][1] = origem == 0 ? P_RACHADO : P_GELO;
          paineis[2][2] = P_BURACO;
          itens[0].ativo = 1; itens[0].col = 2;
          itens[0].lin = 1; itens[0].chip = -1;
          itens[1].ativo = 1; itens[1].col = 1;
          itens[1].lin = 2; itens[1].chip = -1;
          if (mod == 1) mover_cd = 2;
          if (mod == 2 || mod == 4) j_lento = 300;
          if (mod == 3 || mod == 4) passo_timer = 720;
          rng_estado = 1; /* morte da mina sem drop */
          motor_frame(diag);
          int cd_fim = mod == 1 ? (volta % 2 == 0 ? 1 : 2) : 0;
          rg_ok = rg_ok && estado == estado_fim_t(volta) &&
                  j_hp == hp_fim_t(volta) && j_col == 1 &&
                  j_lin == 1 && itens_ativos_t() == 2 &&
                  paineis[1][1] == (origem == 0 ? P_RACHADO
                                                : P_GELO) &&
                  mover_cd == cd_fim && loja_sel == 0;
          motor_frame(diag); /* segurado continua perdido */
          rg_ok = rg_ok && estado == estado_fim_t(volta) &&
                  j_col == 1 && j_lin == 1 &&
                  itens_ativos_t() == 2 &&
                  paineis[1][1] == (origem == 0 ? P_RACHADO
                                                : P_GELO) &&
                  loja_sel == 0;
          motor_frame(vazio);
          if (volta >= 4)
            for (int i = 0; i < 45; i++) motor_frame(vazio);
          motor_frame(diag); /* reapertar */
          if (volta < 2) {
            int cd_esperado = mod == 3 || mod == 4 ? 3
                              : mod == 2 ? 14 : 7;
            rg_ok = rg_ok && estado == T_LUTA && j_col == 2 &&
                    j_lin == 1 && j_hp == 530 &&
                    !itens[0].ativo && itens[1].ativo &&
                    mover_cd == cd_esperado &&
                    paineis[1][1] == (origem == 0 ? P_BURACO
                                                  : P_GELO) &&
                    (origem != 0 || painel_timer[1][1] == 0);
            for (int i = 0; i < 20; i++) motor_frame(diag);
            rg_ok = rg_ok && j_col == 2 && j_lin == 1 &&
                    j_hp == 530 && itens_ativos_t() == 1;
          } else if (volta < 4) {
            rg_ok = rg_ok && estado == T_LOJA &&
                    loja_sel == 1 && itens_ativos_t() == 2 &&
                    paineis[1][1] == (origem == 0 ? P_RACHADO
                                                  : P_GELO);
            motor_frame(diag);
            rg_ok = rg_ok && estado == T_LOJA && loja_sel == 1;
          } else {
            rg_ok = rg_ok && estado == T_FIM &&
                    itens_ativos_t() == 2 &&
                    paineis[1][1] == (origem == 0 ? P_RACHADO
                                                  : P_GELO);
          }
        }
    /* controles sem fechar */
    base_borda(); vitoria = 0;
    paineis[1][1] = P_RACHADO; paineis[2][2] = P_BURACO;
    mover_cd = 2;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    por_inimigo(0, E_CANHAO, 5, 0, 1000);
    motor_frame(diag);
    rg_ok = rg_ok && j_col == 1 && paineis[1][1] == P_RACHADO &&
            mover_cd == 1;
    motor_frame(diag); /* cd vence segurado: nao anda */
    rg_ok = rg_ok && j_col == 1 && paineis[1][1] == P_RACHADO &&
            mover_cd == 0;
    motor_frame(vazio);
    motor_frame(diag);
    rg_ok = rg_ok && j_col == 2 && j_hp == 530 &&
            paineis[1][1] == P_BURACO && mover_cd == 7;
    const int timers[4][2] = {{1,0},{2,0},{0,1},{0,2}};
    const int cds[4] = {7, 3, 7, 14};
    for (int t = 0; t < 4; t++) {
      base_borda(); vitoria = 0;
      paineis[1][1] = P_GELO; paineis[2][2] = P_BURACO;
      passo_timer = timers[t][0]; j_lento = timers[t][1];
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
      itens[0].chip = -1;
      por_inimigo(0, E_CANHAO, 5, 0, 1000);
      motor_frame(diag);
      rg_ok = rg_ok && j_col == 2 && j_hp == 530 &&
              mover_cd == cds[t];
    }
    base_borda(); vitoria = 0;
    paineis[1][1] = P_RACHADO; paineis[2][2] = P_BURACO;
    paineis[2][1] = P_BURACO; paineis[1][2] = P_BURACO;
    por_inimigo(0, E_CANHAO, 5, 0, 1000);
    motor_frame(diag);
    rg_ok = rg_ok && j_col == 1 && j_lin == 1 &&
            paineis[1][1] == P_RACHADO && mover_cd == 0;
    base_borda(); vitoria = 0;
    paineis[1][1] = P_RACHADO; paineis[2][2] = P_BURACO;
    paineis[2][1] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 2;
    itens[0].chip = -1;
    por_inimigo(0, E_CANHAO, 5, 0, 1000);
    motor_frame(diag);
    rg_ok = rg_ok && j_col == 1 && j_lin == 2 && j_hp == 530 &&
            paineis[1][1] == P_BURACO;
    for (int origem = 0; origem < 2; origem++) {
      base_borda(); vitoria = 0;
      area_extra = 1; area_timer = 600;
      paineis[1][1] = origem == 0 ? P_RACHADO : P_GELO;
      paineis[2][2] = P_BURACO; paineis[2][1] = P_GELO;
      itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
      itens[0].chip = -1;
      por_inimigo(0, E_CANHAO, 5, 0, 1000);
      motor_frame(diag);
      rg_ok = rg_ok && j_col == 3 && j_lin == 1 &&
              j_hp == 530 &&
              paineis[1][1] == (origem == 0 ? P_BURACO
                                            : P_GELO);
    }
    /* pendentes com area expirando e 4 minas area simples */
    for (int caso = 0; caso < 8; caso++) {
      int area = caso == 3 || caso == 4 ? 1 : 2;
      int timer = caso == 0 || caso == 5 || caso >= 6 ? 1 : 2;
      int pend_minas = caso == 3 || caso == 4 ? 4 : 3;
      int n_itens = caso == 2 || caso == 4 ? 5 : 6;
      int chip_alvo = caso == 1 || caso == 2 || caso == 4
                      ? 12 : -1;
      base_borda(); vitoria = 0; fase = 7;
      area_extra = area; area_timer = timer;
      itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 1;
      itens[0].chip = chip_alvo;
      const int pos[5][2] = {{0,0},{2,0},{0,1},{2,1},{0,2}};
      for (int k = 0; k < n_itens - 1; k++) {
        itens[k + 1].ativo = 1;
        itens[k + 1].col = pos[k][0];
        itens[k + 1].lin = pos[k][1];
        itens[k + 1].chip = 0;
      }
      fila_cheia_t();
      abatidos_v = cota_virus - 1;
      const int linhas[5] = {1, 0, 2, 1, 0};
      for (int k = 0; k < pend_minas + 1; k++) {
        por_inimigo(0, E_CANHAO, 4, linhas[k], 1000);
        usar_chip(18);
      }
      por_inimigo(0, E_CANHAO, 4, 1, 10);
      for (int k = 1; k < pend_minas + 1; k++) {
        minas[k].timer = 100 + k;
        minas[k].dano = 70 + k;
        minas[k].ordem = k + 1;
      }
      rng_estado = 79; /* drop de uma morte so */
      motor_frame(vazio);
      int pend_itens = 0, pend_m = 0;
      for (int k = 0; k < 6; k++) {
        if (itens_pendentes[k].ativo) pend_itens++;
        if (minas_pendentes[k].ativo) pend_m++;
      }
      rg_ok = rg_ok && estado == T_LOJA && pend_itens == 6 &&
              pend_m == pend_minas &&
              pend_area_extra == area &&
              pend_area_timer == timer && !chip_tem(12);
      motor_frame(start); /* fase 8 */
      spawn_timer = 100000;
      int alvo_n = 0, sob = 0, fora = 0, lava = 0, buraco = 0;
      int emp = 0, minas_n = 0, mina_fora = 0, mina_emp = 0;
      int mina_col[6], mina_lin[6];
      for (int k = 0; k < 6; k++) {
        mina_col[k] = minas[k].ativo ? minas[k].col : -1;
        mina_lin[k] = minas[k].ativo ? minas[k].lin : -1;
        if (minas[k].ativo) {
          minas_n++;
          if (area == 2 ? minas[k].col != 5
                        : minas[k].col < 4 || minas[k].col > 5)
            mina_fora = 1;
          if (minas[k].timer != minas[k].dano + 30)
            mina_fora = 1;
          for (int m = k + 1; m < 6; m++)
            if (minas[m].ativo && minas[m].col == minas[k].col &&
                minas[m].lin == minas[k].lin) mina_emp = 1;
        }
        if (itens[k].ativo) {
          if (itens[k].chip == chip_alvo) alvo_n++;
          if (itens[k].col == j_col && itens[k].lin == j_lin)
            sob = 1;
          if (itens[k].col > 2 + area) fora = 1;
          if (paineis[itens[k].col][itens[k].lin] == P_LAVA)
            lava = 1;
          if (paineis[itens[k].col][itens[k].lin] == P_BURACO)
            buraco = 1;
          for (int m = k + 1; m < 6; m++)
            if (itens[m].ativo && itens[m].col == itens[k].col &&
                itens[m].lin == itens[k].lin) emp = 1;
        }
      }
      rg_ok = rg_ok && fase == 8 && itens_ativos_t() == 6 &&
              alvo_n == 1 && !sob && !fora && !lava &&
              !buraco && !emp && area_extra == area &&
              area_timer == timer && minas_n == pend_minas &&
              !mina_fora && !mina_emp;
      if (caso == 5) {
        const int roub[6][2] = {{3,0},{3,1},{3,2},
                                {4,0},{4,1},{4,2}};
        for (int k = 0; k < 6; k++) {
          itens[k].col = roub[k][0];
          itens[k].lin = roub[k][1];
        }
        paineis[0][1] = P_BURACO; painel_timer[0][1] = 0;
        paineis[1][2] = P_BURACO; painel_timer[1][2] = 0;
        paineis[2][0] = P_BURACO; painel_timer[2][0] = 0;
        paineis[2][2] = P_BURACO; painel_timer[2][2] = 0;
      }
      if (caso == 6) {
        j_col = 4; j_lin = 1;
        j_x = centro_x(4); j_y = centro_y(1);
        paineis[4][1] = P_RACHADO;
      }
      if (caso == 7) {
        j_col = 3; j_lin = 2;
        j_x = centro_x(3); j_y = centro_y(2);
      }
      for (int i = 0; i < timer; i++) motor_frame(vazio);
      alvo_n = 0; fora = 0; lava = 0; buraco = 0; emp = 0;
      minas_n = 0;
      int minas_mesmas = 1;
      for (int k = 0; k < 6; k++) {
        if (minas[k].ativo) minas_n++;
        if (mina_col[k] >= 0 &&
            (!minas[k].ativo || minas[k].col != mina_col[k] ||
             minas[k].lin != mina_lin[k] ||
             minas[k].timer != minas[k].dano + 30 - timer))
          minas_mesmas = 0;
        if (itens[k].ativo) {
          if (itens[k].chip == chip_alvo) alvo_n++;
          if (itens[k].col > 2) fora++;
          if (paineis[itens[k].col][itens[k].lin] == P_LAVA)
            lava = 1;
          if (paineis[itens[k].col][itens[k].lin] == P_BURACO)
            buraco = 1;
          for (int m = k + 1; m < 6; m++)
            if (itens[m].ativo && itens[m].col == itens[k].col &&
                itens[m].lin == itens[k].lin) emp = 1;
        }
      }
      rg_ok = rg_ok && area_extra == 0 && area_timer == 0 &&
              itens_ativos_t() == 6 && alvo_n == 1 && !emp &&
              !chip_tem(12) && j_hp == 833 &&
              minas_n == pend_minas && minas_mesmas &&
              (caso == 5 ? fora <= 1
                         : !fora && !lava && !buraco);
      if (caso == 6)
        rg_ok = rg_ok && j_col == 2 && j_lin == 1 &&
                paineis[4][1] == P_BURACO;
      if (caso == 7)
        rg_ok = rg_ok && j_col == 2 && j_lin == 2 &&
                paineis[3][2] == P_GELO;
      if (caso == 5) {
        painel_timer[0][1] = 481;
        motor_frame(vazio);
        fora = 0; buraco = 0; emp = 0;
        for (int k = 0; k < 6; k++) if (itens[k].ativo) {
          if (itens[k].col > 2) fora = 1;
          if (paineis[itens[k].col][itens[k].lin] == P_BURACO)
            buraco = 1;
          for (int m = k + 1; m < 6; m++)
            if (itens[m].ativo && itens[m].col == itens[k].col &&
                itens[m].lin == itens[k].lin) emp = 1;
        }
        rg_ok = rg_ok && itens_ativos_t() == 6 && !fora &&
                !buraco && !emp && j_hp == 833;
        continue;
      }
      for (int k = 0; k < 6; k++)
        if (minas[k].ativo) minas[k].timer = 1000;
      Entrada dir = {0}, esq = {0}, cima = {0}, baixo = {0};
      dir.dir = 1; esq.esq = 1; cima.cima = 1; baixo.baixo = 1;
      for (int passo = 0; passo < 24; passo++) {
        int slot = -1;
        for (int k = 0; k < 6; k++)
          if (itens[k].ativo && itens[k].chip == chip_alvo)
            slot = k;
        if (slot < 0) break;
        for (int i = 0; i < 20 && mover_cd > 0; i++)
          motor_frame(vazio);
        if (itens[slot].col > j_col) motor_frame(dir);
        else if (itens[slot].col < j_col) motor_frame(esq);
        else if (itens[slot].lin > j_lin) motor_frame(baixo);
        else if (itens[slot].lin < j_lin) motor_frame(cima);
        else {
          motor_frame(j_col > 0 ? esq : dir);
          for (int i = 0; i < 20 && mover_cd > 0; i++)
            motor_frame(vazio);
          motor_frame(j_col > 0 ? dir : esq);
          break;
        }
      }
      minas_n = 0;
      for (int k = 0; k < 6; k++)
        if (minas[k].ativo) minas_n++;
      rg_ok = rg_ok && itens_ativos_t() == 5 && fila_n == 5 &&
              minas_n == pend_minas &&
              (chip_alvo < 0 ? j_hp == 863 && !chip_tem(12)
                             : j_hp == 833 && chip_tem(12));
    }
    conferir(rg_ok,
             "diag rachado/gelo cooldown/lento/passo no fim e "
             "pendentes com area expirando");
  }

  /* rodada 2026-12-27 21:04: item esperando na coluna
     roubada com a area roubada de novo (AREA/DUPLA, com e
     sem inimigo no painel dele, e bloqueado em tudo),
     item no gelo coletando escorregando por cima, volta
     do jogador sem nenhum painel livre nas colunas 0-2
     (ultimo recurso evita buraco, rachado de origem
     quebra uma vez so) e diagonal bloqueada no quadro em
     que a area expira com drop adiado nesse meio */
  {
    int esp_ok = 1;
    Entrada vazio = {0}, a = {0}, dir = {0}, diag = {0};
    a.a = 1; dir.dir = 1; diag.dir = 1; diag.baixo = 1;
    for (int alvo = 0; alvo < 2; alvo++)
      for (int variante = 0; variante < 4; variante++) {
        int dupla = variante % 2, com_inimigo = variante >= 2;
        esp_ok = montar_espera_t(alvo ? 12 : -1) && esp_ok;
        int ec = itens[espera_slot_t].col;
        int el = itens[espera_slot_t].lin;
        if (com_inimigo) {
          inimigo_parado_t(1, ec, el, 1000);
          motor_frame(vazio);
          esp_ok = esp_ok && itens[espera_slot_t].col == ec &&
                   itens[espera_slot_t].lin == el &&
                   itens_ativos_t() == 6 && j_hp == 500;
        }
        fila_chips[0] = dupla ? 27 : 8; fila_n = 5;
        motor_frame(a);
        esp_ok = esp_ok && area_extra == (dupla ? 2 : 1) &&
                 area_timer == 600 && fila_n == 4 &&
                 itens_ativos_t() == 6 &&
                 itens[espera_slot_t].col == ec &&
                 itens[espera_slot_t].lin == el;
        motor_frame(vazio);
        int c = itens[espera_slot_t].col;
        int l = itens[espera_slot_t].lin;
        int inimigo_no = 0, emp = 0;
        for (int i = 0; i < 8; i++)
          if (inimigos[i].ativo && inimigos[i].col == c &&
              inimigos[i].lin == l) inimigo_no = 1;
        for (int k = 0; k < 6; k++)
          if (k != espera_slot_t && itens[k].ativo &&
              itens[k].col == c && itens[k].lin == l) emp = 1;
        esp_ok = esp_ok && itens_ativos_t() == 6 && j_hp == 500 &&
                 c <= limite_col_jogador() &&
                 paineis[c][l] != P_BURACO &&
                 paineis[c][l] != P_LAVA && !inimigo_no && !emp &&
                 !(c == j_col && l == j_lin) && !chip_tem(12) &&
                 (dupla && !com_inimigo ? c == ec && l == el : 1);
        esp_ok = coletar_isolado_t(espera_slot_t) && esp_ok;
      }
    /* espera bloqueada em tudo na DUPLA: nao some sob o
       inimigo; inimigo sai e o passo coleta */
    esp_ok = montar_espera_t(12) && esp_ok;
    {
      int ec = itens[espera_slot_t].col;
      int el = itens[espera_slot_t].lin;
      for (int l = 0; l < 3; l++) {
        if (!(ec == 3 && el == l)) paineis[3][l] = P_LAVA;
        if (!(ec == 4 && el == l)) paineis[4][l] = P_BURACO;
      }
      inimigo_parado_t(1, ec, el, 1000);
      fila_chips[0] = 27; fila_n = 5;
      motor_frame(a);
      motor_frame(vazio);
      motor_frame(vazio);
      esp_ok = esp_ok && area_extra == 2 &&
               itens_ativos_t() == 6 &&
               itens[espera_slot_t].col == ec &&
               itens[espera_slot_t].lin == el && !chip_tem(12);
      inimigos[1].col = 5; inimigos[1].lin = 0;
      motor_frame(vazio);
      esp_ok = esp_ok && itens[espera_slot_t].col == ec &&
               itens[espera_slot_t].lin == el;
      esp_ok = coletar_isolado_t(espera_slot_t) && esp_ok;
    }
    /* item no gelo: escorregar por cima coleta, diagonal
       idem, gelo + fim do escorregao coletam os dois */
    esp_ok = montar_espera_t(-1) && esp_ok;
    itens[espera_slot_t].col = 3; itens[espera_slot_t].lin = 1;
    itens[espera_slot_t].chip = -1;
    paineis[3][1] = P_GELO;
    fila_chips[0] = 27; fila_n = 5;
    motor_frame(a);
    motor_frame(vazio);
    esp_ok = esp_ok && itens[espera_slot_t].col == 3 &&
             itens[espera_slot_t].lin == 1 && j_hp == 500;
    for (int k = 0; k < 6; k++)
      if (k != espera_slot_t) itens[k].ativo = 0;
    j_col = 2; j_lin = 1; mover_cd = 0;
    motor_frame(dir);
    esp_ok = esp_ok && j_col == 4 && j_lin == 1 && j_hp == 530 &&
             itens_ativos_t() == 0;
    for (int variante = 0; variante < 2; variante++) {
      base_borda(); vitoria = 0;
      area_extra = 2; area_timer = 600;
      paineis[3][1] = P_GELO;
      itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
      itens[0].chip = -1;
      if (variante == 1) {
        itens[1].ativo = 1; itens[1].col = 4; itens[1].lin = 1;
        itens[1].chip = 12;
      }
      inimigo_parado_t(0, 5, 0, 1000);
      j_col = 2; j_lin = variante ? 1 : 0;
      motor_frame(variante ? dir : diag);
      esp_ok = esp_ok && j_hp == 530 && itens_ativos_t() == 0 &&
               (variante ? chip_tem(12) && j_col == 4 && j_lin == 1
                         : j_col == 4 && j_lin == 2);
    }
    /* volta sem painel livre: ultimo recurso evita buraco
       (inimigo sem lava, lava com inimigo, tudo buraco) */
    {
      const int esperado[5][2] = {{2,0},{2,1},{2,1},{1,1},{2,0}};
      for (int origem = 0; origem < 2; origem++)
        for (int caso = 0; caso < 5; caso++) {
          base_borda(); vitoria = 0;
          area_extra = 1; area_timer = 1;
          j_col = 3; j_lin = 1;
          paineis[3][1] = origem ? P_GELO : P_RACHADO;
          for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
            paineis[c][l] = P_BURACO;
          if (caso == 0) {
            paineis[2][0] = P_NORMAL; paineis[0][2] = P_LAVA;
            inimigo_parado_t(0, 2, 0, 1000);
            inimigo_parado_t(1, 0, 2, 1000);
          } else if (caso == 1) {
            paineis[2][1] = P_NORMAL;
            inimigo_parado_t(0, 2, 1, 1000);
          } else if (caso == 3) {
            paineis[1][1] = P_LAVA; paineis[2][0] = P_LAVA;
            inimigo_parado_t(0, 1, 1, 1000);
            inimigo_parado_t(1, 2, 0, 1000);
          } else if (caso == 4) {
            paineis[2][0] = P_NORMAL; paineis[2][2] = P_NORMAL;
            inimigo_parado_t(0, 2, 0, 1000);
            inimigo_parado_t(1, 2, 2, 1000);
          }
          inimigo_parado_t(2, 5, 1, 1000);
          itens[0].ativo = 1;
          itens[0].col = esperado[caso][0];
          itens[0].lin = esperado[caso][1];
          itens[0].chip = -1;
          j_invuln = 1000;
          motor_frame(vazio);
          esp_ok = esp_ok && area_extra == 0 &&
                   j_col == esperado[caso][0] &&
                   j_lin == esperado[caso][1] && j_hp == 500 &&
                   itens[0].ativo &&
                   itens[0].col == esperado[caso][0] &&
                   itens[0].lin == esperado[caso][1] &&
                   paineis[3][1] == (origem ? P_GELO : P_BURACO) &&
                   (caso == 2 ? paineis[j_col][j_lin] == P_BURACO
                              : paineis[j_col][j_lin] != P_BURACO);
        }
      /* preso no ultimo recurso: diagonal nao anda, buraco
         se recupera, inimigo sai e o passo coleta */
      base_borda(); vitoria = 0;
      area_extra = 1; area_timer = 1;
      j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
      for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
        paineis[c][l] = P_BURACO;
      paineis[2][0] = P_NORMAL;
      inimigo_parado_t(0, 2, 0, 1000);
      inimigo_parado_t(1, 5, 1, 1000);
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 0;
      itens[0].chip = -1;
      motor_frame(vazio);
      esp_ok = esp_ok && j_col == 2 && j_lin == 0 && j_hp == 500;
      motor_frame(diag);
      esp_ok = esp_ok && j_col == 2 && j_lin == 0 && j_hp == 500;
      motor_frame(diag);
      esp_ok = esp_ok && j_col == 2 && j_lin == 0;
      motor_frame(vazio);
      painel_timer[2][1] = 481;
      motor_frame(vazio);
      esp_ok = esp_ok && paineis[2][1] == P_NORMAL && j_hp == 500;
      inimigos[0].col = 5; inimigos[0].lin = 0;
      Entrada baixo = {0}, cima = {0};
      baixo.baixo = 1; cima.cima = 1;
      motor_frame(baixo);
      esperar_cd_t();
      motor_frame(cima);
      esp_ok = esp_ok && j_col == 2 && j_lin == 0 && j_hp == 530 &&
               itens_ativos_t() == 0;
    }
    /* diagonal bloqueada na expiracao com drop adiado:
       eixo coleta e drop nasce; segurado nao repete */
    for (int origem = 0; origem < 2; origem++) {
      base_borda(); vitoria = 0;
      area_extra = 1; area_timer = 1;
      j_col = 3; j_lin = 1;
      paineis[3][1] = origem ? P_GELO : P_RACHADO;
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 2;
      itens[0].chip = -1;
      const int pos[5][2] = {{0,0},{2,0},{0,1},{0,2},{1,0}};
      for (int k = 0; k < 5; k++) {
        itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
        itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
      }
      fila_cheia_t();
      inimigo_parado_t(0, 4, 1, 10);
      inimigo_parado_t(1, 5, 2, 1000);
      usar_chip(18); rng_estado = 79;
      motor_frame(diag);
      int drop = itens[0].ativo && itens[0].chip == -1 ? 0 : -1;
      esp_ok = esp_ok && area_extra == 0 && j_col == 2 &&
               j_lin == 2 && j_hp == 530 && moedas == 125 &&
               itens_ativos_t() == 6 && drop >= 0 &&
               itens[drop].col <= 2 &&
               paineis[itens[drop].col][itens[drop].lin] !=
                 P_BURACO &&
               paineis[itens[drop].col][itens[drop].lin] !=
                 P_LAVA &&
               !(itens[drop].col == j_col &&
                 itens[drop].lin == j_lin) &&
               paineis[3][1] == (origem ? P_GELO : P_BURACO) &&
               mover_cd == 7 && drops_adiados_n == 0;
      for (int i = 0; i < 12; i++) motor_frame(diag);
      esp_ok = esp_ok && j_col == 2 && j_lin == 2 && j_hp == 530 &&
               itens_ativos_t() == 6;
      esp_ok = drop >= 0 && coletar_isolado_t(drop) && esp_ok;
    }
    /* diagonal sem eixo na expiracao: drop perde pro teto */
    {
      base_borda(); vitoria = 0;
      area_extra = 1; area_timer = 1;
      j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
      paineis[2][2] = P_BURACO;
      itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 2;
      itens[0].chip = -1;
      const int pos[5][2] = {{0,0},{2,0},{0,1},{0,2},{1,0}};
      for (int k = 0; k < 5; k++) {
        itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
        itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
      }
      fila_cheia_t();
      inimigo_parado_t(0, 4, 1, 10);
      inimigo_parado_t(1, 5, 2, 1000);
      usar_chip(18); rng_estado = 79;
      motor_frame(diag);
      esp_ok = esp_ok && j_col == 2 && j_lin == 1 && j_hp == 500 &&
               moedas == 125 && itens_ativos_t() == 6 &&
               paineis[3][1] == P_BURACO && mover_cd == 0 &&
               drops_adiados_n == 0;
      motor_frame(diag);
      motor_frame(vazio);
      motor_frame(diag);
      esp_ok = esp_ok && j_col == 2 && j_lin == 1 && j_hp == 500;
      motor_frame(vazio);
      Entrada esq = {0}, baixo = {0};
      esq.esq = 1; baixo.baixo = 1;
      motor_frame(esq);
      esperar_cd_t();
      motor_frame(baixo);
      esp_ok = esp_ok && j_col == 1 && j_lin == 2 && j_hp == 530 &&
               itens_ativos_t() == 5;
    }
    /* alvo chip novo/conhecido com a fila cheia no eixo */
    for (int variante = 0; variante < 2; variante++) {
      base_borda(); vitoria = 0;
      area_extra = 1; area_timer = 1;
      j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 2;
      itens[0].chip = variante ? 0 : 12;
      const int pos[5][2] = {{0,0},{2,0},{0,1},{0,2},{1,0}};
      for (int k = 0; k < 5; k++) {
        itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
        itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
      }
      fila_cheia_t();
      inimigo_parado_t(0, 4, 1, 10);
      inimigo_parado_t(1, 5, 2, 1000);
      usar_chip(18); rng_estado = 79;
      motor_frame(diag);
      esp_ok = esp_ok && j_col == 2 && j_lin == 2 &&
               moedas == 125 && drops_adiados_n == 0 &&
               (variante ? j_hp == 500 && itens_ativos_t() == 6 &&
                           itens[0].ativo && fila_n == 5
                         : j_hp == 500 && itens_ativos_t() == 6 &&
                           itens[0].ativo && itens[0].chip == -1 &&
                           chip_tem(12) && fila_n == 5);
      if (variante) {
        motor_frame(a); /* cura libera vaga */
        esperar_cd_t();
        Entrada cima = {0}, baixo = {0};
        cima.cima = 1; baixo.baixo = 1;
        motor_frame(cima);
        esperar_cd_t();
        motor_frame(baixo);
        esp_ok = esp_ok && j_hp == 580 && itens_ativos_t() == 5 &&
                 fila_n == 5 && fila_chips[4] == 0;
      }
    }
    /* volta pra outra linha e diagonal esq+baixo */
    {
      base_borda(); vitoria = 0;
      area_extra = 1; area_timer = 1;
      j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
      paineis[1][1] = P_BURACO;
      itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 0;
      itens[0].chip = -1;
      const int pos[5][2] = {{0,0},{0,1},{0,2},{1,2},{2,2}};
      for (int k = 0; k < 5; k++) {
        itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
        itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
      }
      fila_cheia_t();
      inimigo_parado_t(0, 4, 1, 10);
      inimigo_parado_t(1, 5, 2, 1000);
      inimigo_parado_t(2, 2, 1, 1000);
      inimigo_parado_t(3, 0, 1, 1000);
      usar_chip(18); rng_estado = 79;
      Entrada diag_esq = {0}; diag_esq.esq = 1; diag_esq.baixo = 1;
      motor_frame(diag_esq);
      int drop = itens[0].ativo && itens[0].chip == -1 ? 0 : -1;
      esp_ok = esp_ok && j_col == 1 && j_lin == 0 && j_hp == 530 &&
               moedas == 125 && itens_ativos_t() == 6 &&
               paineis[3][1] == P_BURACO && drop >= 0 &&
               itens[drop].col == 2 && itens[drop].lin == 0;
      esp_ok = drop >= 0 && coletar_isolado_t(drop) && esp_ok;
    }
    /* volta em gelo e diagonal dir+cima */
    {
      base_borda(); vitoria = 0;
      area_extra = 1; area_timer = 1;
      j_col = 3; j_lin = 2;
      paineis[3][2] = P_GELO; paineis[2][2] = P_GELO;
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
      itens[0].chip = -1;
      const int pos[5][2] = {{0,0},{2,0},{0,1},{0,2},{1,0}};
      for (int k = 0; k < 5; k++) {
        itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
        itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
      }
      fila_cheia_t();
      inimigo_parado_t(0, 4, 2, 10);
      inimigo_parado_t(1, 5, 0, 1000);
      usar_chip(18); rng_estado = 79;
      Entrada diag_cima = {0}; diag_cima.dir = 1; diag_cima.cima = 1;
      motor_frame(diag_cima);
      int drop = itens[0].ativo && itens[0].chip == -1 ? 0 : -1;
      esp_ok = esp_ok && j_col == 2 && j_lin == 1 && j_hp == 530 &&
               moedas == 125 && itens_ativos_t() == 6 &&
               paineis[3][2] == P_GELO && paineis[2][2] == P_GELO &&
               drop >= 0 && itens[drop].col <= 2 &&
               !(itens[drop].col == j_col &&
                 itens[drop].lin == j_lin);
      esp_ok = drop >= 0 && coletar_isolado_t(drop) && esp_ok;
    }
    /* ultimo recurso + diagonal + drop adiado */
    {
      base_borda(); vitoria = 0;
      area_extra = 1; area_timer = 1;
      j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
      for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
        paineis[c][l] = P_BURACO;
      paineis[2][0] = P_NORMAL;
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 0;
      itens[0].chip = -1;
      const int pos[5][2] = {{3,0},{3,2},{4,0},{4,1},{4,2}};
      for (int k = 0; k < 5; k++) {
        itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
        itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
      }
      fila_cheia_t();
      inimigo_parado_t(0, 4, 1, 10);
      inimigo_parado_t(1, 5, 2, 1000);
      inimigo_parado_t(2, 2, 0, 1000);
      usar_chip(18); rng_estado = 79;
      motor_frame(diag);
      int fora = 0;
      for (int k = 0; k < 6; k++)
        if (itens[k].ativo && itens[k].col > 2) fora++;
      esp_ok = esp_ok && j_col == 2 && j_lin == 0 && j_hp == 500 &&
               moedas == 125 && itens_ativos_t() == 6 && fora == 5 &&
               paineis[3][1] == P_BURACO && drops_adiados_n == 0;
    }
    /* drop adiado so com fallback lava/inimigo: nao some */
    for (int variante = 0; variante < 2; variante++) {
      base_borda(); vitoria = 0;
      area_extra = 1; area_timer = 1;
      j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
      paineis[0][2] = P_BURACO; paineis[1][1] = P_BURACO;
      if (variante == 0) paineis[1][2] = P_LAVA;
      itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 2;
      itens[0].chip = -1;
      const int pos[5][2] = {{0,0},{2,0},{0,1},{2,1},{1,0}};
      for (int k = 0; k < 5; k++) {
        itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
        itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
      }
      fila_cheia_t();
      inimigo_parado_t(0, 4, 1, 10);
      inimigo_parado_t(1, 5, 0, 1000);
      if (variante == 1) inimigo_parado_t(2, 1, 2, 1000);
      usar_chip(18); rng_estado = 79;
      motor_frame(diag);
      int drop = itens[0].ativo && itens[0].chip == -1 ? 0 : -1;
      esp_ok = esp_ok && j_col == 2 && j_lin == 2 && j_hp == 530 &&
               itens_ativos_t() == 6 && drop >= 0 &&
               ((itens[drop].col == 1 && itens[drop].lin == 2) ||
                (itens[drop].col == 2 && itens[drop].lin == 2));
      motor_frame(vazio);
      esp_ok = esp_ok && itens_ativos_t() == 6 && j_hp == 530 &&
               drop >= 0 && itens[drop].ativo &&
               ((itens[drop].col == 1 && itens[drop].lin == 2) ||
                (itens[drop].col == 2 && itens[drop].lin == 2));
      if (variante == 1) { inimigos[2].col = 5; inimigos[2].lin = 2; }
      esp_ok = drop >= 0 && coletar_isolado_t(drop) && esp_ok;
    }
    conferir(esp_ok,
             "espera area roubada de novo, volta sem painel "
             "livre e diag na expiracao");
  }

  /* rodada 2026-12-27 22:04: item conhecido com a fila
     cheia no gelo escorregando por cima e voltando depois
     de liberar a fila (cura, giro R, Custom), volta de
     ultimo recurso com mina e drop adiado e inimigo
     saindo no mesmo quadro (espada/ladrao/bomba saem,
     canhao/curandeiro/capacete/aranha ficam pela regra
     deles, invocador/rei reposicionam), item esperando
     com a area re-roubada expirando de novo antes da
     coleta (volta a esperar, resgate por slot, coletar
     outro libera) e diagonal bloqueada caindo em gelo na
     volta da area (eixo, fim lava/rachado, cooldown,
     mina no fim/destino). Sem defeito provado: trava o
     comportamento consistente da medicao da rodada. */
  {
    int esp_ok = 1;
    Entrada vazio = {0}, diag = {0};
    diag.dir = 1; diag.baixo = 1;
#define conferir(cond, nome) esp_ok = (cond) && esp_ok
  /* conhecido fila cheia no gelo: escorrega por cima sem
     coletar (horizontal/diagonal/vertical), libera a fila
     com a cura e volta escorregando coletando 1x */
  for (int variante = 0; variante < 3; variante++) {
    base_borda(); vitoria = 0;
    area_extra = 2; area_timer = 600;
    paineis[3][1] = P_GELO;
    if (variante == 2) paineis[2][1] = P_GELO;
    int gc = variante == 2 ? 2 : 3;
    itens[0].ativo = 1; itens[0].col = gc; itens[0].lin = 1;
    itens[0].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 2; j_lin = variante == 1 ? 0 : 1;
    if (variante == 2) { j_col = 2; j_lin = 0; }
    j_x = centro_x(j_col); j_y = centro_y(j_lin);
    if (variante == 0) passo_t(1, 0);
    else if (variante == 1) motor_frame(diag);
    else passo_t(0, 1);
    int ok = itens[0].ativo && itens[0].col == gc &&
             itens[0].lin == 1 && fila_n == 5 && j_hp == 500 &&
             (variante == 0 ? j_col == 4 && j_lin == 1
              : variante == 1 ? j_col == 4 && j_lin == 2
                              : j_col == 2 && j_lin == 2);
    esperar_cd_t();
    apertar_a_t(); /* cura libera vaga, sem coletar de longe */
    ok = ok && j_hp == 580 && fila_n == 4 && itens[0].ativo;
    motor_frame(vazio);
    esperar_cd_t();
    if (variante == 0) passo_t(-1, 0);
    else if (variante == 1) passo_t(-1, -1);
    else passo_t(0, -1);
    char nome[192];
    snprintf(nome, sizeof nome,
             "conhecido gelo fila cheia variante=%d volta e coleta",
             variante);
    conferir(ok && !itens[0].ativo && fila_n == 5 &&
             fila_chips[4] == 0 && j_hp == 580 &&
             (variante == 0 ? j_col == 2 && j_lin == 1
              : variante == 1 ? j_col == 2 && j_lin == 0
                              : j_col == 2 && j_lin == 0), nome);
  }

  /* gelo conhecido + fim conhecido, fila cheia: os dois
     ficam; libera 1, volta coleta o do gelo; libera outro
     e a ida coleta o do fim */
  {
    base_borda(); vitoria = 0;
    area_extra = 2; area_timer = 600;
    paineis[3][1] = P_GELO; paineis[4][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
    itens[0].chip = 0;
    itens[1].ativo = 1; itens[1].col = 4; itens[1].lin = 1;
    itens[1].chip = 1;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 2; j_lin = 1;
    passo_t(1, 0); /* gelo e fim (gelo) sem coletar, sem cadeia */
    int ok = j_col == 4 && j_lin == 1 && itens_ativos_t() == 2 &&
             fila_n == 5 && j_hp == 500;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 580 && fila_n == 4 && itens_ativos_t() == 2;
    esperar_cd_t(); passo_t(-1, 0);
    ok = ok && j_col == 2 && j_lin == 1 && !itens[0].ativo &&
         itens[1].ativo && fila_n == 5 && fila_chips[4] == 0;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    /* A usa o chip 1 (espada na coluna 3, sem inimigo la) */
    ok = ok && fila_n == 4 && itens[1].ativo;
    esperar_cd_t(); passo_t(1, 0);
    conferir(ok && j_col == 4 && j_lin == 1 &&
             itens_ativos_t() == 0 && fila_n == 5 &&
             fila_chips[4] == 1,
             "gelo e fim conhecidos fila cheia coletam na volta");
  }

  /* gelo conhecido fila cheia + fim chip novo/fragmento:
     o fim coleta, o conhecido fica; libera e volta */
  for (int variante = 0; variante < 2; variante++) {
    base_borda(); vitoria = 0;
    area_extra = 2; area_timer = 600;
    paineis[3][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
    itens[0].chip = 0;
    itens[1].ativo = 1; itens[1].col = 4; itens[1].lin = 1;
    itens[1].chip = variante ? -1 : 12;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 2; j_lin = 1;
    passo_t(1, 0);
    int ok = j_col == 4 && itens[0].ativo && !itens[1].ativo &&
             fila_n == 5 &&
             (variante ? j_hp == 530 : j_hp == 500 && chip_tem(12));
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    esperar_cd_t(); passo_t(-1, 0);
    char nome[192];
    snprintf(nome, sizeof nome,
             "gelo conhecido + fim %s: volta coleta o conhecido",
             variante ? "fragmento" : "chip novo");
    conferir(ok && j_col == 2 && itens_ativos_t() == 0 &&
             fila_n == 5 && fila_chips[4] == 0 &&
             j_hp == (variante ? 610 : 580), nome);
  }

  /* escorregao bloqueado no fim (inimigo/buraco): para no
     gelo com o conhecido sob o jogador; liberar a fila
     parado nao coleta; sai e volta coletando no gelo */
  for (int variante = 0; variante < 2; variante++) {
    base_borda(); vitoria = 0;
    area_extra = 2; area_timer = 600;
    paineis[3][1] = P_GELO;
    if (variante) paineis[4][1] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
    itens[0].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    if (!variante) por_inimigo_longo_t(1, E_CANHAO, 4, 1, 1000);
    j_col = 2; j_lin = 1;
    passo_t(1, 0);
    int ok = j_col == 3 && j_lin == 1 && itens[0].ativo &&
             fila_n == 5;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 580 && fila_n == 4 && itens[0].ativo &&
         j_col == 3;
    esperar_cd_t(); passo_t(-1, 0);
    ok = ok && j_col == 2 && itens[0].ativo;
    esperar_cd_t(); passo_t(1, 0);
    char nome[192];
    snprintf(nome, sizeof nome,
             "gelo conhecido fim %s: parado nao coleta, volta sim",
             variante ? "buraco" : "inimigo");
    conferir(ok && j_col == 3 && j_lin == 1 &&
             itens_ativos_t() == 0 && fila_n == 5 &&
             fila_chips[4] == 0, nome);
  }

  /* origem rachada quebra ao pisar no gelo; na volta o
     escorregao cai no buraco da origem e para no gelo */
  {
    base_borda(); vitoria = 0;
    area_extra = 2; area_timer = 600;
    paineis[2][1] = P_RACHADO; paineis[3][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
    itens[0].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 2; j_lin = 1;
    passo_t(1, 0);
    int ok = j_col == 4 && paineis[2][1] == P_BURACO &&
             itens[0].ativo && fila_n == 5;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    esperar_cd_t(); passo_t(-1, 0);
    conferir(ok && j_col == 3 && j_lin == 1 &&
             itens_ativos_t() == 0 && fila_n == 5 &&
             paineis[2][1] == P_BURACO,
             "gelo conhecido origem rachada: volta para no gelo");
  }

  /* fila com 1 vaga: gelo conhecido coleta e enche, fim
     conhecido fica sob o jogador; liberar parado nao
     coleta o fim, sai pelo gelo e volta coletando */
  {
    base_borda(); vitoria = 0;
    area_extra = 2; area_timer = 600;
    paineis[3][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
    itens[0].chip = 0;
    itens[1].ativo = 1; itens[1].col = 4; itens[1].lin = 1;
    itens[1].chip = 1;
    fila_chips[0] = 4; fila_chips[1] = 1; fila_chips[2] = 2;
    fila_chips[3] = 3; fila_n = 4;
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 2; j_lin = 1;
    passo_t(1, 0);
    int ok = j_col == 4 && !itens[0].ativo && itens[1].ativo &&
             fila_n == 5 && fila_chips[4] == 0;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 580 && fila_n == 4 && itens[1].ativo;
    esperar_cd_t(); passo_t(-1, 0);
    ok = ok && j_col == 2 && itens[1].ativo;
    esperar_cd_t(); passo_t(1, 0);
    conferir(ok && j_col == 4 && itens_ativos_t() == 0 &&
             fila_n == 5 && fila_chips[4] == 1,
             "gelo enche a fila e fim conhecido coleta na volta");
  }

  /* volta de ultimo recurso com mina e drop adiado e o
     inimigo do painel de volta saindo no mesmo quadro
     (espada teleporta, ladrao/bomba reposicionam): mina
     mata antes, drop perde pro teto sem coleta, diagonal
     nao anda, item sob o jogador nao some; buraco se
     recupera e o passo coleta */
  for (int variante = 0; variante < 3; variante++) {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[2][0] = P_NORMAL;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 0;
    itens[0].chip = -1;
    const int pos[5][2] = {{3,2},{4,0},{4,2},{5,0},{5,2}};
    for (int k = 0; k < 5; k++) {
      itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
      itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 4, 1, 10);
    por_inimigo_longo_t(1, E_CANHAO, 5, 1, 1000);
    const int tipos[3] = {E_ESPADA, E_LADRAO, E_BOMBA};
    por_inimigo_longo_t(2, tipos[variante], 2, 0, 1000);
    inimigos[2].timer = 1; inimigos[2].estado = 0;
    j_invuln = 1000;
    usar_chip(18); rng_estado = 79;
    motor_frame(diag);
    int ok = area_extra == 0 && j_col == 2 && j_lin == 0 &&
             j_hp == 500 && moedas == 125 &&
             itens_ativos_t() == 6 && itens[0].ativo &&
             paineis[3][1] == P_BURACO && drops_adiados_n == 0 &&
             inimigos[2].ativo &&
             !(inimigos[2].col == 2 && inimigos[2].lin == 0) &&
             (variante == 0 ? inimigos[2].col == 3 &&
                              inimigos[2].lin == 0
                            : inimigos[2].col == 5);
    char nome[192];
    snprintf(nome, sizeof nome,
             "ultimo recurso mina+drop inimigo sai variante=%d",
             variante);
    conferir(ok, nome);
    painel_timer[2][1] = 481;
    motor_frame(vazio); /* buraco se recupera */
    ok = paineis[2][1] == P_NORMAL && j_hp == 500;
    passo_t(0, 1);
    esperar_cd_t(); passo_t(0, -1);
    snprintf(nome, sizeof nome,
             "ultimo recurso variante=%d: libera e coleta 1x",
             variante);
    conferir(ok && j_col == 2 && j_lin == 0 && j_hp == 530 &&
             itens_ativos_t() == 5, nome);
  }

  /* contraste: canhao no painel de volta nao sai sozinho
     (atira da mesma linha); passo pro painel dele continua
     bloqueado ate ele sair, item nao some nem coleta */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[2][0] = P_NORMAL;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 0;
    itens[0].chip = -1;
    const int pos[5][2] = {{3,2},{4,0},{4,2},{5,0},{5,2}};
    for (int k = 0; k < 5; k++) {
      itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
      itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 4, 1, 10);
    por_inimigo_longo_t(1, E_CANHAO, 5, 1, 1000);
    por_inimigo_longo_t(2, E_CANHAO, 2, 0, 1000);
    inimigos[2].timer = 1;
    j_invuln = 1000;
    usar_chip(18); rng_estado = 79;
    motor_frame(diag);
    int ok = j_col == 2 && j_lin == 0 && moedas == 125 &&
             itens_ativos_t() == 6 && inimigos[2].col == 2 &&
             inimigos[2].lin == 0 && j_hp == 500;
    painel_timer[2][1] = 481;
    motor_frame(vazio); /* fragmento resgatado pro eixo */
    ok = ok && itens[0].col == 2 && itens[0].lin == 1;
    passo_t(0, 1); /* coleta o fragmento no eixo */
    ok = ok && j_col == 2 && j_lin == 1 && j_hp == 530 &&
         !itens[0].ativo;
    esperar_cd_t(); passo_t(0, -1); /* painel do canhao: bloqueado */
    ok = ok && j_col == 2 && j_lin == 1 && j_hp == 530;
    inimigos[2].col = 5; inimigos[2].lin = 0; /* ele sai */
    motor_frame(vazio);
    esperar_cd_t(); passo_t(0, -1); /* conhecido fila cheia fica */
    conferir(ok && j_col == 2 && j_lin == 0 && j_hp == 530 &&
             itens_ativos_t() == 5,
             "ultimo recurso canhao fica: bloqueia ate sair");
    /* (conhecido da coluna roubada ficou na volta) */
  }

  /* buraco do eixo se recupera no mesmo quadro da volta:
     diagonal usa o eixo vertical recem-recuperado, item
     sob o jogador nao coleta saindo, drop perde pro teto
     e a espada sai; volta coletando */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[2][0] = P_NORMAL;
    painel_timer[2][1] = 481;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 0;
    itens[0].chip = -1;
    const int pos[5][2] = {{3,2},{4,0},{4,2},{5,0},{5,2}};
    for (int k = 0; k < 5; k++) {
      itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
      itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 4, 1, 10);
    por_inimigo_longo_t(1, E_CANHAO, 5, 1, 1000);
    por_inimigo_longo_t(2, E_ESPADA, 2, 0, 1000);
    inimigos[2].timer = 1; inimigos[2].estado = 0;
    j_invuln = 1000;
    usar_chip(18); rng_estado = 79;
    motor_frame(diag);
    int ok = j_col == 2 && j_lin == 1 && j_hp == 530 &&
             moedas == 125 && itens_ativos_t() == 6 &&
             itens[0].ativo && itens[0].chip == -1 &&
             itens[0].col == 2 && itens[0].lin == 0 &&
             paineis[2][1] == P_NORMAL &&
             inimigos[2].col == 2 && inimigos[2].lin == 0 &&
             drops_adiados_n == 0;
    esperar_cd_t(); passo_t(0, -1); /* espada na volta: bloqueado */
    ok = ok && j_col == 2 && j_lin == 1 && j_hp == 530;
    inimigos[2].col = 5; inimigos[2].lin = 0; /* espada sai */
    motor_frame(vazio);
    esperar_cd_t(); passo_t(0, -1); /* coleta o drop da volta */
    conferir(ok && j_col == 2 && j_lin == 0 && j_hp == 560 &&
             itens_ativos_t() == 5,
             "ultimo recurso eixo recuperado no quadro e coleta");
  }

  /* eixo recuperado com item coleta e libera slot: drop
     adiado nasce sob o jogador (unico fallback) antes da
     espada sair; conhecido sob a volta nao coleta com a
     fila cheia e o drop coleta voltando */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[2][0] = P_NORMAL;
    painel_timer[2][1] = 481;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 0;
    itens[1].chip = 0;
    const int pos[4][2] = {{3,2},{4,0},{4,2},{5,2}};
    for (int k = 0; k < 4; k++) {
      itens[k + 2].ativo = 1; itens[k + 2].col = pos[k][0];
      itens[k + 2].lin = pos[k][1]; itens[k + 2].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 4, 1, 10);
    por_inimigo_longo_t(1, E_CANHAO, 5, 1, 1000);
    por_inimigo_longo_t(2, E_ESPADA, 2, 0, 1000);
    inimigos[2].timer = 1; inimigos[2].estado = 0;
    j_invuln = 1000;
    usar_chip(18); rng_estado = 79;
    motor_frame(diag);
    int ok = j_col == 2 && j_lin == 1 && j_hp == 530 &&
             moedas == 125 && itens_ativos_t() == 6 &&
             itens[0].ativo && itens[0].chip == -1 &&
             itens[0].col == 2 && itens[0].lin == 1 &&
             itens[1].ativo && fila_n == 5 &&
             inimigos[2].col == 2 && inimigos[2].lin == 0;
    printf("drop sob detalhe pos=%d,%d espada=%d,%d moedas=%d "
           "fila=%d item1=%d ok=%d\n", j_col, j_lin,
           inimigos[2].col, inimigos[2].lin, moedas, fila_n,
           itens[1].ativo, ok);
    conferir(ok, "ultimo recurso coleta eixo e drop nasce sob ele");
    esperar_cd_t(); passo_t(0, -1); /* espada na volta: bloqueado */
    ok = j_col == 2 && j_lin == 1 && itens[1].ativo &&
         fila_n == 5 && j_hp == 530;
    inimigos[2].col = 5; inimigos[2].lin = 0; /* espada sai */
    motor_frame(vazio);
    esperar_cd_t(); passo_t(0, -1); /* conhecido fila cheia fica */
    ok = ok && j_col == 2 && j_lin == 0 && itens[1].ativo &&
         fila_n == 5 && j_hp == 530;
    esperar_cd_t(); passo_t(0, 1); /* volta coletando o drop */
    conferir(ok && j_col == 2 && j_lin == 1 && j_hp == 560 &&
             !itens[0].ativo && itens[1].ativo,
             "drop sob jogador coleta voltando, conhecido fica");
  }

  /* mina mata o inimigo do painel de volta antes da
     expiracao: volta vira painel livre (nao e ultimo
     recurso), item sob o jogador nao coleta sem passo e
     o drop adiado perde pro teto; eixo coleta e o drop
     nasce no painel de volta liberado */
  for (int variante = 0; variante < 2; variante++) {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[2][0] = P_NORMAL;
    if (variante) painel_timer[2][1] = 481;
    itens[0].ativo = 1; itens[0].col = 2;
    itens[0].lin = variante ? 1 : 0; itens[0].chip = -1;
    const int pos[5][2] = {{3,2},{4,0},{4,2},{5,0},{5,2}};
    for (int k = 0; k < 5; k++) {
      itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
      itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(1, E_CANHAO, 5, 1, 1000);
    por_inimigo_longo_t(2, E_CANHAO, 2, 0, 10);
    minas[0].ativo = 1; minas[0].col = 2; minas[0].lin = 0;
    minas[0].timer = 420; minas[0].dano = 90; minas[0].ordem = 1;
    j_invuln = 1000; rng_estado = 79;
    motor_frame(diag);
    int ok = !inimigos[2].ativo && area_extra == 0 &&
             moedas == 125 && drops_adiados_n == 0 &&
             paineis[3][1] == P_BURACO &&
             (variante ? j_col == 2 && j_lin == 1 && j_hp == 530 &&
                         itens_ativos_t() == 6 && itens[0].ativo &&
                         itens[0].chip == -1 &&
                         itens[0].col == 2 && itens[0].lin == 1
                       : j_col == 2 && j_lin == 0 && j_hp == 500 &&
                         itens_ativos_t() == 6 && itens[0].ativo);
    char nome[192];
    snprintf(nome, sizeof nome, variante
             ? "mina mata volta, eixo coleta e drop nasce sob ele"
             : "mina mata volta antes da expiracao, drop perde");
    conferir(ok, nome);
    if (!variante) {
      painel_timer[2][1] = 481;
      motor_frame(vazio);
      passo_t(0, 1); esperar_cd_t(); passo_t(0, -1);
      conferir(j_col == 2 && j_lin == 0 && j_hp == 530 &&
               itens_ativos_t() == 5,
               "mina mata volta: libera e coleta 1x");
    } else {
      esperar_cd_t(); passo_t(0, -1); /* conhecido fila cheia fica */
      ok = j_col == 2 && j_lin == 0 && j_hp == 530 &&
           itens_ativos_t() == 6;
      esperar_cd_t(); passo_t(0, 1); /* drop sob o jogador coleta */
      conferir(ok && j_col == 2 && j_lin == 1 && j_hp == 560 &&
               itens_ativos_t() == 5,
               "drop sob jogador na volta liberada coleta 1x");
    }
  }

  /* mina esperando na coluna roubada sem painel inimigo
     livre: espada teleporta pro painel dela no mesmo
     quadro e a mina explode nela no quadro seguinte,
     antes do resgate; coleta libera slot pro drop */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 2; paineis[3][2] = P_GELO;
    for (int c = 4; c < 6; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    const int pos[5][2] = {{0,0},{1,0},{0,1},{0,2},{1,2}};
    for (int k = 0; k < 5; k++) {
      itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
      itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(0, E_ESPADA, 2, 0, 10);
    inimigos[0].timer = 1; inimigos[0].estado = 0;
    por_inimigo_longo_t(1, E_CANHAO, 5, 1, 1000);
    minas[0].ativo = 1; minas[0].col = 3; minas[0].lin = 2;
    minas[0].timer = 420; minas[0].dano = 90; minas[0].ordem = 1;
    j_invuln = 1000; rng_estado = 79;
    motor_frame(vazio);
    int ok = j_col == 2 && j_lin == 2 && area_extra == 0 &&
             paineis[3][2] == P_GELO && minas[0].ativo &&
             minas[0].col == 3 && minas[0].lin == 2 &&
             inimigos[0].col == 3 && inimigos[0].lin == 2 &&
             itens_ativos_t() == 6 && j_hp == 500;
    passo_t(0, -1); /* mina explode na espada e coleta o eixo */
    conferir(ok && j_col == 2 && j_lin == 1 && j_hp == 530 &&
             moedas == 135 && !inimigos[0].ativo &&
             !minas[0].ativo && itens_ativos_t() == 6 &&
             itens[0].ativo && itens[0].chip == -1,
             "mina esperando explode na espada que teleportou");
    conferir(coletar_isolado_t(0), "drop da mina esperando coleta 1x");
  }

  /* item esperando + area re-roubada expirando de novo
     antes da coleta (AREA/DUPLA, sem e com inimigo):
     volta a esperar na coluna roubada sem sumir, porque
     os paineis 0-2 seguem ocupados/buraco; coletar outro
     item libera painel, o resgate traz e o passo coleta */
  for (int alvo = 0; alvo < 2; alvo++)
    for (int variante = 0; variante < 4; variante++) {
      int chip_alvo = alvo ? 12 : -1;
      int dupla = variante % 2, com_inimigo = variante >= 2;
      int ok = montar_espera_t(chip_alvo);
      int ec = itens[espera_slot_t].col, el = itens[espera_slot_t].lin;
      if (com_inimigo) {
        por_inimigo_longo_t(1, E_CANHAO, ec, el, 1000);
        motor_frame(vazio);
      }
      fila_chips[0] = dupla ? 27 : 8; fila_n = 5;
      apertar_a_t();
      motor_frame(vazio); /* resgate com a area nova */
      ok = ok && area_extra == (dupla ? 2 : 1) &&
           itens_ativos_t() == 6 && j_hp == 500 &&
           itens[espera_slot_t].col <= limite_col_jogador() &&
           !chip_tem(12);
      area_timer = 1;
      motor_frame(vazio); /* re-roubada expira de novo */
      ok = ok && area_extra == 0 && itens_ativos_t() == 6 &&
           j_hp == 500 && itens[espera_slot_t].ativo &&
           itens[espera_slot_t].col > 2 && !chip_tem(12) &&
           fila_n == 4;
      char nome[192];
      snprintf(nome, sizeof nome,
               "espera reexpira alvo=%d variante=%d volta a esperar",
               chip_alvo, variante);
      conferir(ok, nome);
      passo_t(1, 0); /* coleta conhecido em (2,1), libera painel */
      ok = j_col == 2 && j_lin == 1 && fila_n == 5 &&
           itens_ativos_t() == 5;
      esperar_cd_t(); /* sob o jogador o resgate ainda espera */
      ok = ok && itens[espera_slot_t].col > 2;
      passo_t(-1, 0);
      esperar_cd_t(); /* saiu: resgate traz pra (2,1) */
      ok = ok && itens[espera_slot_t].col == 2 &&
           itens[espera_slot_t].lin == 1;
      passo_t(1, 0);
      snprintf(nome, sizeof nome,
               "espera reexpira alvo=%d variante=%d coleta depois",
               chip_alvo, variante);
      conferir(ok && j_col == 2 && j_lin == 1 &&
               itens_ativos_t() == 4 &&
               (alvo ? chip_tem(12) && j_hp == 500
                     : j_hp == 530), nome);
    }

  /* espera bloqueada em tudo na DUPLA expirando de novo:
     inimigo sai depois e mesmo assim espera (paineis
     ocupados); coletar outro libera e ela vem */
  {
    int ok = montar_espera_t(12);
    int ec = itens[espera_slot_t].col, el = itens[espera_slot_t].lin;
    for (int l = 0; l < 3; l++) {
      if (!(ec == 3 && el == l)) paineis[3][l] = P_LAVA;
      if (!(ec == 4 && el == l)) paineis[4][l] = P_BURACO;
    }
    por_inimigo_longo_t(1, E_CANHAO, ec, el, 1000);
    fila_chips[0] = 27; fila_n = 5;
    apertar_a_t();
    motor_frame(vazio);
    area_timer = 1;
    motor_frame(vazio); /* expira bloqueada */
    ok = ok && area_extra == 0 && itens_ativos_t() == 6 &&
         itens[espera_slot_t].col == ec &&
         itens[espera_slot_t].lin == el && !chip_tem(12);
    inimigos[1].col = 5; inimigos[1].lin = 0; /* inimigo sai */
    motor_frame(vazio);
    ok = ok && itens[espera_slot_t].col == ec &&
         itens_ativos_t() == 6;
    conferir(ok, "espera bloqueada reexpira e segue esperando");
    passo_t(1, 0);
    esperar_cd_t(); passo_t(-1, 0); esperar_cd_t();
    ok = itens[espera_slot_t].col == 2 &&
         itens[espera_slot_t].lin == 1 && fila_n == 5;
    passo_t(1, 0);
    conferir(ok && chip_tem(12) && itens_ativos_t() == 4,
             "espera bloqueada reexpira coleta depois de liberar");
  }

  /* jogador na area re-roubada (rachado/gelo) expirando
     de novo com diagonal: volta, diagonal nao anda,
     espera segue fora; coletar outro traz a espera */
  for (int origem = 0; origem < 2; origem++) {
    int ok = montar_espera_t(-1);
    fila_chips[0] = 27; fila_n = 5;
    apertar_a_t();
    motor_frame(vazio);
    j_col = 4; j_lin = 1; j_x = centro_x(4); j_y = centro_y(1);
    paineis[4][1] = origem ? P_GELO : P_RACHADO;
    area_timer = 1;
    motor_frame(diag);
    ok = ok && area_extra == 0 && j_col == 2 && j_lin == 1 &&
         j_hp == 500 && itens_ativos_t() == 6 &&
         itens[espera_slot_t].col > 2 &&
         paineis[4][1] == (origem ? P_GELO : P_BURACO);
    char nome[192];
    snprintf(nome, sizeof nome,
             "espera reexpira jogador de %s volta sem andar",
             origem ? "gelo" : "rachado");
    conferir(ok, nome);
    passo_t(-1, 0); /* coleta conhecido em (1,1) */
    esperar_cd_t(); passo_t(1, 0); esperar_cd_t();
    ok = j_col == 2 && fila_n == 5 &&
         itens[espera_slot_t].col == 1 &&
         itens[espera_slot_t].lin == 1;
    passo_t(-1, 0);
    snprintf(nome, sizeof nome,
             "espera reexpira origem=%d coleta depois", origem);
    conferir(ok && j_col == 1 && j_hp == 530 &&
             itens_ativos_t() == 4, nome);
  }

  /* AREA depois da DUPLA so renova; expirando de novo a
     espera volta a esperar e coleta depois de liberar */
  {
    int ok = montar_espera_t(-1);
    fila_chips[0] = 27; fila_n = 5;
    apertar_a_t();
    motor_frame(vazio);
    fila_chips[0] = 8; fila_n = 5;
    apertar_a_t(); /* AREA na DUPLA: renova, nao encolhe */
    ok = ok && area_extra == 2 && area_timer == 600 &&
         fila_n == 4 && itens_ativos_t() == 6;
    area_timer = 1;
    motor_frame(vazio);
    ok = ok && area_extra == 0 && itens[espera_slot_t].col > 2 &&
         itens_ativos_t() == 6 && j_hp == 500;
    conferir(ok, "AREA na DUPLA renova e reexpira esperando");
    passo_t(1, 0); esperar_cd_t(); passo_t(-1, 0); esperar_cd_t();
    ok = itens[espera_slot_t].col == 2 &&
         itens[espera_slot_t].lin == 1;
    passo_t(1, 0);
    conferir(ok && j_hp == 530 && itens_ativos_t() == 4,
             "AREA na DUPLA reexpira coleta depois");
  }

  /* espera conhecida com a fila cheia reexpirando: vem
     pro painel liberado, passo com fila cheia nao coleta,
     liberar a fila e pisar de novo coleta */
  {
    int ok = montar_espera_t(0);
    fila_chips[0] = 8; fila_n = 5;
    apertar_a_t();
    motor_frame(vazio);
    area_timer = 1;
    motor_frame(vazio);
    ok = ok && area_extra == 0 && itens[espera_slot_t].col > 2 &&
         fila_n == 4 && itens_ativos_t() == 6;
    passo_t(1, 0); /* outro conhecido enche a fila */
    esperar_cd_t(); passo_t(-1, 0); esperar_cd_t();
    ok = ok && fila_n == 5 && itens[espera_slot_t].col == 2 &&
         itens[espera_slot_t].lin == 1;
    passo_t(1, 0);
    ok = ok && j_col == 2 && itens[espera_slot_t].ativo &&
         fila_n == 5;
    conferir(ok, "espera conhecida reexpira fila cheia nao coleta");
    fila_chips[0] = 4; /* cura na frente pra liberar */
    apertar_a_t(); motor_frame(vazio);
    ok = j_hp == 580 && fila_n == 4 && itens[espera_slot_t].ativo;
    conferir(ok && coletar_isolado_t(espera_slot_t),
             "espera conhecida coleta apos liberar a fila");
  }

  /* espera no gelo re-roubada expirando de novo: gelo
     fica, item volta a esperar fora e vem depois */
  {
    int ok = montar_espera_t(-1);
    itens[espera_slot_t].col = 3; itens[espera_slot_t].lin = 1;
    itens[espera_slot_t].chip = -1;
    paineis[3][1] = P_GELO;
    fila_chips[0] = 27; fila_n = 5;
    apertar_a_t();
    motor_frame(vazio);
    ok = ok && itens[espera_slot_t].col == 3 &&
         itens[espera_slot_t].lin == 1;
    area_timer = 1;
    motor_frame(vazio);
    ok = ok && area_extra == 0 && itens[espera_slot_t].col == 3 &&
         paineis[3][1] == P_GELO && itens_ativos_t() == 6 &&
         j_hp == 500;
    conferir(ok, "espera no gelo reexpira e segue esperando");
    passo_t(1, 0); esperar_cd_t(); passo_t(-1, 0); esperar_cd_t();
    ok = itens[espera_slot_t].col == 2 &&
         itens[espera_slot_t].lin == 1 && paineis[3][1] == P_GELO;
    passo_t(1, 0);
    conferir(ok && j_hp == 530 && itens_ativos_t() == 4,
             "espera no gelo reexpira coleta depois");
  }

  /* inimigo sai no mesmo quadro da re-expiracao (espada
     teleporta pro painel do eixo): espera segue fora,
     eixo bloqueado pela espada, outro passo libera */
  {
    int ok = montar_espera_t(-1);
    int ec = itens[espera_slot_t].col, el = itens[espera_slot_t].lin;
    for (int l = 0; l < 3; l++) {
      if (!(ec == 3 && el == l)) paineis[3][l] = P_LAVA;
      if (!(ec == 4 && el == l)) paineis[4][l] = P_BURACO;
    }
    por_inimigo_longo_t(1, E_ESPADA, ec, el, 1000);
    inimigos[1].estado = 0;
    fila_chips[0] = 27; fila_n = 5;
    apertar_a_t();
    motor_frame(vazio);
    inimigos[1].timer = 1;
    area_timer = 1;
    motor_frame(vazio); /* expira e a espada sai */
    ok = ok && area_extra == 0 && itens_ativos_t() == 6 &&
         itens[espera_slot_t].col == ec &&
         inimigos[1].col == 2 && inimigos[1].lin == 1 &&
         j_hp == 500;
    conferir(ok, "espera reexpira e espada sai no mesmo quadro");
    inimigos[1].timer = 100000; /* isola a cadeia do resgate */
    passo_t(1, 0); /* eixo bloqueado pela espada */
    ok = j_col == 1 && j_lin == 1 && fila_n == 4;
    motor_frame(vazio);
    passo_t(0, -1); /* coleta conhecido em (1,0), libera painel */
    esperar_cd_t(); passo_t(0, 1); esperar_cd_t();
    /* resgate por slot: conhecido sob a espada vem antes
       da espera e ocupa o painel liberado */
    ok = ok && j_col == 1 && j_lin == 1 && fila_n == 5 &&
         itens[espera_slot_t].col > 2;
    passo_t(0, -1); /* conhecido resgatado ocupa o painel */
    ok = ok && j_col == 1 && j_lin == 0 && j_hp == 500 &&
         itens[espera_slot_t].col > 2;
    fila_chips[0] = 4; /* cura libera vaga */
    apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 580 && fila_n == 4;
    esperar_cd_t(); passo_t(-1, 0); /* coleta conhecido em (0,0) */
    ok = ok && j_col == 0 && j_lin == 0 && fila_n == 5;
    esperar_cd_t(); passo_t(1, 0);
    esperar_cd_t(); /* resgate traz a espera pra (0,0) */
    ok = ok && itens[espera_slot_t].col == 0 &&
         itens[espera_slot_t].lin == 0;
    passo_t(-1, 0);
    conferir(ok && j_hp == 610 && itens_ativos_t() == 3,
             "espera reexpira espada no eixo coleta pelo outro");
  }

  /* diagonal bloqueada caindo em gelo na volta: eixo
     vertical no gelo escorrega e coleta gelo e fim */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 0; paineis[3][0] = P_RACHADO;
    paineis[2][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = 12;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    motor_frame(diag);
    conferir(area_extra == 0 && j_col == 2 && j_lin == 2 &&
             j_hp == 530 && chip_tem(12) &&
             itens_ativos_t() == 0 && paineis[3][0] == P_BURACO &&
             paineis[2][1] == P_GELO,
             "diag bloqueada na volta eixo gelo coleta os dois");
  }

  /* eixo horizontal no gelo da volta com ladrao no gelo
     saindo no mesmo quadro: diagonal nao anda com ele la,
     reapertar cai no gelo e o escorregao para fora da
     area coletando */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 0; paineis[3][0] = P_RACHADO;
    paineis[0][0] = P_BURACO; paineis[1][0] = P_BURACO;
    paineis[2][0] = P_BURACO; paineis[2][2] = P_BURACO;
    paineis[1][2] = P_BURACO; paineis[0][1] = P_BURACO;
    paineis[0][2] = P_BURACO;
    paineis[2][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 1; itens[1].lin = 1;
    itens[1].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_LADRAO, 2, 1, 1000);
    inimigos[0].timer = 1;
    por_inimigo_longo_t(1, E_CANHAO, 5, 0, 1000);
    j_invuln = 1000;
    motor_frame(diag); /* volta (1,1), eixos bloqueados */
    int ok = j_col == 1 && j_lin == 1 && j_hp == 500 &&
             itens_ativos_t() == 2 && inimigos[0].col == 5 &&
             paineis[3][0] == P_BURACO;
    motor_frame(diag); /* segurado continua perdido */
    ok = ok && j_col == 1 && j_lin == 1 && j_hp == 500;
    motor_frame(vazio);
    motor_frame(diag); /* reapertar: eixo dir pro gelo */
    conferir(ok && j_col == 2 && j_lin == 1 && j_hp == 530 &&
             itens_ativos_t() == 1,
             "diag volta eixo gelo ladrao sai e reapertar cai");
  }

  /* diagonal direto no gelo na volta escorrega na diagonal
     coletando gelo e fim */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 2; paineis[3][2] = P_RACHADO;
    paineis[1][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 0; itens[1].lin = 0;
    itens[1].chip = 12;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    passo_t(-1, -1);
    conferir(j_col == 0 && j_lin == 0 && j_hp == 530 &&
             chip_tem(12) && itens_ativos_t() == 0 &&
             paineis[3][2] == P_BURACO,
             "diagonal no gelo na volta coleta gelo e fim");
  }

  /* fim do escorregao com espada saindo no mesmo quadro:
     para no gelo coletando, segurado nao repete, reapertar
     coleta o chip que esperava sob a espada */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 0; paineis[3][0] = P_RACHADO;
    paineis[2][1] = P_GELO;
    for (int c = 0; c < 2; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = 12;
    itens[2].ativo = 1; itens[2].col = 2; itens[2].lin = 0;
    itens[2].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_ESPADA, 2, 2, 1000);
    inimigos[0].timer = 1; inimigos[0].estado = 0;
    por_inimigo_longo_t(1, E_CANHAO, 5, 0, 1000);
    motor_frame(diag);
    int ok = j_col == 2 && j_lin == 1 && j_hp == 530 &&
             !itens[0].ativo && itens[1].ativo &&
             itens[1].col == 2 && itens[1].lin == 2 &&
             inimigos[0].col == 3 && inimigos[0].lin == 1 &&
             !chip_tem(12);
    motor_frame(diag); /* segurado continua perdido */
    ok = ok && j_col == 2 && j_lin == 1 && !chip_tem(12);
    motor_frame(vazio);
    esperar_cd_t(); passo_t(0, 1);
    conferir(ok && j_col == 2 && j_lin == 2 && chip_tem(12) &&
             itens_ativos_t() == 1,
             "diag volta gelo fim espada sai e reapertar coleta");
  }

  /* fim do escorregao buraco se recuperando no mesmo
     quadro: recupera antes do passo e o escorregao cai */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 0; paineis[3][0] = P_RACHADO;
    paineis[2][1] = P_GELO; paineis[2][2] = P_BURACO;
    painel_timer[2][2] = 481;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = 12;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    motor_frame(diag);
    conferir(j_col == 2 && j_lin == 2 && j_hp == 530 &&
             chip_tem(12) && itens_ativos_t() == 0 &&
             paineis[2][2] == P_NORMAL,
             "diag volta gelo fim buraco recupera e cai");
  }

  /* destino da diagonal buraco se recuperando no mesmo
     quadro: diagonal anda direto e o gelo do eixo fica */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
    paineis[1][1] = P_GELO; paineis[1][2] = P_BURACO;
    painel_timer[1][2] = 481;
    itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 1; itens[1].lin = 2;
    itens[1].chip = 12;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    passo_t(-1, 1);
    conferir(j_col == 1 && j_lin == 2 && chip_tem(12) &&
             j_hp == 500 && itens[0].ativo &&
             paineis[1][2] == P_NORMAL,
             "diag destino recupera e anda sem cair no gelo");
  }

  /* volta em gelo com conhecido fila cheia e eixo em gelo
     com fragmento: eixo coleta, conhecido fica na volta;
     libera a fila e volta escorregando coletando */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1; paineis[3][1] = P_GELO;
    paineis[2][1] = P_GELO; paineis[2][2] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = 0;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = -1;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    motor_frame(diag);
    int ok = j_col == 2 && j_lin == 2 && j_hp == 530 &&
             itens[0].ativo && !itens[1].ativo && fila_n == 5 &&
             paineis[3][1] == P_GELO && paineis[2][1] == P_GELO;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 610 && fila_n == 4 && itens[0].ativo;
    esperar_cd_t(); passo_t(0, -1);
    conferir(ok && j_col == 2 && j_lin == 0 &&
             itens_ativos_t() == 0 && fila_n == 5 &&
             fila_chips[4] == 0,
             "volta gelo conhecido eixo fragmento e volta coleta");
  }

  /* volta em rachado, eixo gelo conhecido fila cheia e fim
     fragmento: rachado quebra, conhecido fica no gelo;
     libera e volta parando no gelo (origem virou buraco) */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 0; paineis[3][0] = P_RACHADO;
    paineis[2][0] = P_RACHADO; paineis[2][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = 0;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = -1;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    motor_frame(diag);
    int ok = j_col == 2 && j_lin == 2 && j_hp == 530 &&
             itens[0].ativo && !itens[1].ativo &&
             paineis[2][0] == P_BURACO && paineis[3][0] == P_BURACO;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    esperar_cd_t(); passo_t(0, -1);
    conferir(ok && j_col == 2 && j_lin == 1 &&
             itens_ativos_t() == 0 && fila_n == 5 &&
             fila_chips[4] == 0 && j_hp == 610,
             "volta rachado eixo gelo conhecido coleta na volta");
  }

  /* cooldown na expiracao: diagonal apertada em cooldown
     se perde mesmo segurada; reapertar cai no gelo */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 0; paineis[3][0] = P_RACHADO;
    paineis[2][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = 12;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    mover_cd = 5;
    motor_frame(diag);
    int ok = area_extra == 0 && j_col == 2 && j_lin == 0 &&
             j_hp == 500 && itens_ativos_t() == 2;
    for (int i = 0; i < 10; i++) motor_frame(diag);
    ok = ok && j_col == 2 && j_lin == 0 && j_hp == 500;
    motor_frame(vazio);
    motor_frame(diag);
    conferir(ok && j_col == 2 && j_lin == 2 && j_hp == 530 &&
             chip_tem(12) && itens_ativos_t() == 0,
             "diag gelo volta em cooldown perde e reapertar cai");
  }

  /* mina mata o inimigo do fim do escorregao antes da
     volta: escorregao cai, coleta gelo e fim e o drop
     adiado nasce no slot liberado */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 0; paineis[3][0] = P_RACHADO;
    paineis[2][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = 12;
    const int pos[4][2] = {{0,0},{1,0},{0,1},{0,2}};
    for (int k = 0; k < 4; k++) {
      itens[k + 2].ativo = 1; itens[k + 2].col = pos[k][0];
      itens[k + 2].lin = pos[k][1]; itens[k + 2].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 2, 2, 10);
    por_inimigo_longo_t(1, E_CANHAO, 5, 0, 1000);
    minas[0].ativo = 1; minas[0].col = 2; minas[0].lin = 2;
    minas[0].timer = 420; minas[0].dano = 90; minas[0].ordem = 1;
    j_invuln = 1000; rng_estado = 79;
    motor_frame(diag);
    int drop = itens[0].ativo && itens[0].chip == -1 ? 0 : -1;
    conferir(j_col == 2 && j_lin == 2 && j_hp == 530 &&
             moedas == 125 && chip_tem(12) &&
             itens_ativos_t() == 5 && drop >= 0 &&
             itens[drop].col <= 2 &&
             paineis[itens[drop].col][itens[drop].lin] != P_BURACO &&
             paineis[itens[drop].col][itens[drop].lin] != P_LAVA,
             "mina mata fim do gelo, coleta e drop nasce");
    conferir(drop >= 0 && coletar_isolado_t(drop),
             "drop da mina no fim do gelo coleta 1x");
  }

  /* mina mata o inimigo do destino da diagonal no gelo:
     diagonal cai no gelo, escorrega e o drop nasce */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 2; paineis[3][2] = P_RACHADO;
    paineis[1][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 0; itens[1].lin = 0;
    itens[1].chip = 12;
    const int pos[4][2] = {{0,1},{0,2},{1,2},{2,0}};
    for (int k = 0; k < 4; k++) {
      itens[k + 2].ativo = 1; itens[k + 2].col = pos[k][0];
      itens[k + 2].lin = pos[k][1]; itens[k + 2].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 1, 1, 10);
    por_inimigo_longo_t(1, E_CANHAO, 5, 0, 1000);
    minas[0].ativo = 1; minas[0].col = 1; minas[0].lin = 1;
    minas[0].timer = 420; minas[0].dano = 90; minas[0].ordem = 1;
    j_invuln = 1000; rng_estado = 79;
    passo_t(-1, -1);
    int drop = itens[0].ativo && itens[0].chip == -1 ? 0 : -1;
    conferir(j_col == 0 && j_lin == 0 && j_hp == 530 &&
             moedas == 125 && chip_tem(12) &&
             itens_ativos_t() == 5 && drop >= 0 &&
             itens[drop].col <= 2,
             "mina mata destino diag gelo, escorrega e drop nasce");
    conferir(drop >= 0 && coletar_isolado_t(drop),
             "drop da mina no destino diag gelo coleta 1x");
  }


  /* drop adiado fallback lava/inimigo com espada saindo no
     mesmo quadro: nasce no fallback, resgate do quadro
     seguinte deixa alcancavel e o passo coleta */
  for (int variante = 0; variante < 2; variante++) {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
    paineis[1][1] = P_BURACO;
    if (variante == 0) paineis[1][2] = P_LAVA;
    else paineis[0][2] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 2;
    itens[0].chip = -1;
    const int pos[5][2] = {{0,0},{2,0},{0,1},{2,1},{1,0}};
    for (int k = 0; k < 5; k++) {
      itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
      itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 4, 1, 10);
    por_inimigo_longo_t(1, E_CANHAO, 5, 0, 1000);
    por_inimigo_longo_t(2, E_ESPADA, variante ? 1 : 0, 2, 1000);
    inimigos[2].timer = 1; inimigos[2].estado = 0;
    j_invuln = 1000;
    usar_chip(18); rng_estado = 79;
    motor_frame(diag);
    int drop = itens[0].ativo && itens[0].chip == -1 ? 0 : -1;
    int ok = j_col == 2 && j_lin == 2 && j_hp == 530 &&
             moedas == 125 && itens_ativos_t() == 6 &&
             drop >= 0 && inimigos[2].col == 3 &&
             inimigos[2].lin == 2;
    motor_frame(vazio); /* resgate com o painel liberado */
    ok = ok && drop >= 0 && itens[drop].ativo &&
         paineis[itens[drop].col][itens[drop].lin] != P_LAVA &&
         paineis[itens[drop].col][itens[drop].lin] != P_BURACO &&
         itens[drop].col <= 2;
    char nome[192];
    snprintf(nome, sizeof nome,
             "drop fallback %s espada sai e resgate alcanca",
             variante ? "inimigo" : "lava");
    conferir(ok, nome);
    snprintf(nome, sizeof nome,
             "drop fallback espada variante=%d coleta 1x", variante);
    conferir(drop >= 0 && coletar_isolado_t(drop), nome);
  }

  /* ultimo recurso com outros tipos no painel de volta:
     fantasma/curandeiro/capacete/aranha ficam ou saem pela
     regra deles, invocador/rei reposicionam; mina e drop
     adiado iguais, nada some */
  for (int variante = 0; variante < 6; variante++) {
    const int tipos[6] = {E_FANTASMA, E_CURANDEIRO, E_CAPACETE,
                          E_ARANHA, E_INVOCADOR, E_REI};
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[2][0] = P_NORMAL;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 0;
    itens[0].chip = -1;
    const int pos[5][2] = {{3,2},{4,0},{4,2},{5,0},{5,2}};
    for (int k = 0; k < 5; k++) {
      itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
      itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 4, 1, 10);
    por_inimigo_longo_t(1, E_CANHAO, 5, 1, variante == 1 ? 500 : 1000);
    por_inimigo_longo_t(2, tipos[variante], 2, 0, 1000);
    inimigos[2].timer = 1; inimigos[2].estado = 0;
    j_invuln = 1000;
    usar_chip(18); rng_estado = 79;
    motor_frame(diag);
    int ok = j_col == 2 && j_lin == 0 && j_hp == 500 &&
             moedas == 125 && itens_ativos_t() == 6 &&
             drops_adiados_n == 0 && inimigos[2].ativo &&
             (variante == 1 ? inimigos[2].col == 2 &&
                              inimigos[2].lin == 0 &&
                              inimigos[1].hp == 450
              : variante == 2 ? inimigos[2].col == 2 &&
                                inimigos[2].estado == 1
              : variante == 3 ? inimigos[2].col == 2 &&
                                inimigos[2].lin == 0
              : variante == 4 ? inimigos[2].col >= 4
              : variante == 5 ? inimigos[2].col == 5
                              : 1);
    char nome[192];
    snprintf(nome, sizeof nome,
             "ultimo recurso mina+drop tipo=%d variante=%d",
             tipos[variante], variante);
    conferir(ok, nome);
  }

  /* liberar a fila girando L/R e usando a cura, e pelo
     Custom sem selecionar: volta no gelo coleta */
  for (int variante = 0; variante < 2; variante++) {
    base_borda(); vitoria = 0;
    area_extra = 2; area_timer = 600;
    paineis[3][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
    itens[0].chip = 0;
    fila_chips[0] = 1; fila_chips[1] = 4; fila_chips[2] = 2;
    fila_chips[3] = 3; fila_chips[4] = 5; fila_n = 5;
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 2; j_lin = 1;
    passo_t(1, 0);
    int ok = j_col == 4 && itens[0].ativo && fila_n == 5;
    esperar_cd_t();
    if (variante == 0) {
      Entrada r = {0}; r.r = 1;
      motor_frame(r); motor_frame(vazio);
      ok = ok && fila_chips[0] == 4 && fila_n == 5;
      apertar_a_t(); motor_frame(vazio);
      ok = ok && j_hp == 580 && fila_n == 4;
    } else {
      Entrada x = {0}, start = {0};
      x.x = 1; start.start = 1;
      motor_frame(x);
      ok = ok && estado == T_CUSTOM && itens[0].ativo;
      motor_frame(vazio);
      motor_frame(start);
      ok = ok && estado == T_LUTA && fila_n == 0 &&
           itens[0].ativo;
      motor_frame(vazio);
    }
    esperar_cd_t(); passo_t(-1, 0);
    char nome[192];
    snprintf(nome, sizeof nome,
             "gelo conhecido libera fila por %s e volta coleta",
             variante ? "Custom" : "giro R + cura");
    conferir(ok && j_col == 2 && itens_ativos_t() == 0 &&
             fila_chips[fila_n - 1] == 0, nome);
  }

  /* espera voltando pro eixo de gelo na expiracao:
     diagonal bloqueada cai no gelo e coleta a espera */
  {
    base_borda(); vitoria = 0;
    area_extra = 2; area_timer = 1;
    j_col = 4; j_lin = 1; paineis[4][1] = P_RACHADO;
    paineis[2][2] = P_GELO;
    paineis[0][2] = P_BURACO; paineis[1][2] = P_BURACO;
    paineis[2][0] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 4; itens[0].lin = 2;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 1;
    itens[1].chip = 0;
    const int pos[4][2] = {{0,0},{1,0},{0,1},{1,1}};
    for (int k = 0; k < 4; k++) {
      itens[k + 2].ativo = 1; itens[k + 2].col = pos[k][0];
      itens[k + 2].lin = pos[k][1]; itens[k + 2].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 1, 1000);
    motor_frame(diag);
    conferir(area_extra == 0 && j_col == 2 && j_lin == 2 &&
             j_hp == 530 && !itens[0].ativo &&
             itens_ativos_t() == 5 && paineis[4][1] == P_BURACO,
             "espera volta pro eixo gelo e diag coleta");
  }

  /* fim do escorregao em lava/rachado na volta da area */
  for (int variante = 0; variante < 2; variante++) {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 0; paineis[3][0] = P_RACHADO;
    paineis[2][1] = P_GELO;
    paineis[2][2] = variante ? P_RACHADO : P_LAVA;
    for (int c = 0; c < 2; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = variante ? 0 : 12;
    itens[2].ativo = 1; itens[2].col = 2; itens[2].lin = 0;
    itens[2].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_invuln = 1000;
    motor_frame(diag);
    int ok = j_col == 2 && j_lin == 2 && j_hp == 530 &&
             (variante ? itens[1].ativo && fila_n == 5
                       : chip_tem(12) && itens_ativos_t() == 1);
    char nome[192];
    snprintf(nome, sizeof nome,
             "diag volta gelo fim %s coleta o que pode",
             variante ? "rachado conhecido" : "lava chip novo");
    conferir(ok, nome);
    if (variante) {
      esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
      esperar_cd_t(); passo_t(0, -1); /* sai do rachado, ele quebra */
      ok = j_col == 2 && j_lin == 0 &&
           paineis[2][2] == P_BURACO && itens[1].ativo;
      motor_frame(vazio); /* resgate tira do buraco */
      ok = ok && paineis[itens[1].col][itens[1].lin] != P_BURACO;
      fila_chips[0] = 4; /* libera de novo: volta coletou outro */
      apertar_a_t(); motor_frame(vazio);
      ok = ok && j_hp == 690 && fila_n == 4;
      conferir(ok && coletar_isolado_t(1),
               "conhecido no rachado resgatado e coleta depois");
    }
  }

  /* conhecido no gelo, area expira com o jogador no fim do
     escorregao: volta pra cima do conhecido, liberar
     parado nao coleta, buraco se recupera e volta
     coletando */
  {
    base_borda(); vitoria = 0;
    area_extra = 2; area_timer = 600;
    paineis[3][1] = P_GELO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      if (!(c == 2 && l == 1)) paineis[c][l] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
    itens[0].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 2; j_lin = 1;
    passo_t(1, 0);
    int ok = j_col == 4 && itens[0].ativo && fila_n == 5;
    esperar_cd_t();
    area_timer = 1;
    motor_frame(vazio);
    ok = ok && area_extra == 0 && j_col == 2 && j_lin == 1 &&
         itens[0].ativo && itens[0].col == 2 &&
         itens[0].lin == 1 && fila_n == 5;
    painel_timer[1][1] = 481;
    apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 580 && fila_n == 4 && itens[0].ativo &&
         paineis[1][1] == P_NORMAL;
    passo_t(-1, 0); /* sai pro painel recuperado */
    ok = ok && j_col == 1 && j_lin == 1 && itens[0].ativo;
    esperar_cd_t(); passo_t(1, 0);
    conferir(ok && j_col == 2 && j_lin == 1 &&
             itens_ativos_t() == 0 && fila_n == 5 &&
             fila_chips[4] == 0,
             "gelo conhecido area expira na volta e coleta depois");
  }

  /* mina na coluna roubada com espada saindo do painel
     inimigo livre no mesmo quadro: depois da expiracao a
     coluna ja e inimiga, a mina fica onde esta */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 2; paineis[3][2] = P_GELO;
    for (int c = 4; c < 6; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[5][1] = P_NORMAL;
    por_inimigo_longo_t(0, E_ESPADA, 5, 1, 1000);
    inimigos[0].timer = 1; inimigos[0].estado = 0;
    por_inimigo_longo_t(1, E_CANHAO, 5, 0, 1000);
    minas[0].ativo = 1; minas[0].col = 3; minas[0].lin = 1;
    minas[0].timer = 420; minas[0].dano = 90; minas[0].ordem = 1;
    j_invuln = 1000;
    motor_frame(vazio);
    int ok = j_col == 2 && j_lin == 2 && area_extra == 0 &&
             minas[0].ativo && minas[0].col == 3 &&
             minas[0].lin == 1 && inimigos[0].col == 3 &&
             inimigos[0].lin == 2;
    motor_frame(vazio);
    conferir(ok && minas[0].ativo && minas[0].col == 3 &&
             minas[0].lin == 1,
             "mina na coluna expirada ja esta em painel inimigo");
  }

#undef conferir
    conferir(esp_ok,
             "conhecido gelo fila cheia, ultimo recurso mina "
             "e espera reexpira diag gelo");
  }

  /* rodada 2026-12-27 23:04: conhecido no gelo com a area
     expirando no meio do escorregao e Custom aberto com
     espera fora (timer congela, segurado nao anda), ultimo
     recurso com mina esperando e curandeiro/fantasma
     saindo depois da volta (furacao/sozinho pra cima da
     mina, timer expirando depois), espera reexpirando com
     drop adiado e mina no painel liberado pelo resgate
     (espada reposiciona pra cima, canhao entra depois) e
     diagonal no gelo com fim rachado quebrando sob
     conhecido e espada teleportando pra frente do fim.
     Sem defeito provado: trava o comportamento consistente
     da medicao da rodada. */
  {
    int esp_ok = 1;
    Entrada vazio = {0};
#define conferir(cond, nome) esp_ok = (cond) && esp_ok
  Entrada diag = {0}; diag.dir = 1; diag.baixo = 1;

  /* conhecido no gelo, area expira no quadro do passo
     horizontal: volta pra cima do conhecido, passo pra
     coluna que voltou a ser inimiga nao anda, liberar
     parado nao coleta, sai e volta parando no gelo */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    paineis[3][1] = P_RACHADO; paineis[2][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 3; j_lin = 1;
    passo_t(1, 0);
    int ok = area_extra == 0 && j_col == 2 && j_lin == 1 &&
             itens[0].ativo && fila_n == 5 && j_hp == 500 &&
             paineis[3][1] == P_BURACO;
    motor_frame(vazio);
    apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 580 && fila_n == 4 && itens[0].ativo;
    passo_t(-1, 0);
    ok = ok && j_col == 1 && itens[0].ativo;
    esperar_cd_t(); passo_t(1, 0);
    conferir(ok && j_col == 2 && j_lin == 1 &&
             itens_ativos_t() == 0 && fila_n == 5 &&
             fila_chips[4] == 0,
             "conhecido gelo expira no passo horizontal e volta");
  }

  /* diagonal no quadro da expiracao: volta, destino e
     eixo horizontal na coluna inimiga, eixo vertical no
     gelo escorrega coletando o fim, conhecido do gelo
     fica com a fila cheia e coleta na volta */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    paineis[3][0] = P_RACHADO; paineis[2][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = 0;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = -1;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 3; j_lin = 0;
    motor_frame(diag);
    int ok = area_extra == 0 && j_col == 2 && j_lin == 2 &&
             j_hp == 530 && itens[0].ativo && !itens[1].ativo &&
             fila_n == 5 && paineis[3][0] == P_BURACO;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 610 && fila_n == 4 && itens[0].ativo;
    esperar_cd_t(); passo_t(0, -1);
    conferir(ok && j_col == 2 && j_lin == 0 &&
             itens_ativos_t() == 0 && fila_n == 5 &&
             fila_chips[4] == 0,
             "conhecido gelo expira na diagonal, eixo coleta fim");
  }

  /* passo vertical no quadro da expiracao: volta, sobe
     pro gelo conhecido fila cheia, escorrega pro fim chip
     novo; libera e volta escorregando coletando */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    paineis[3][2] = P_GELO; paineis[2][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = 0;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 0;
    itens[1].chip = 12;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 3; j_lin = 2;
    passo_t(0, -1);
    int ok = area_extra == 0 && j_col == 2 && j_lin == 0 &&
             chip_tem(12) && itens[0].ativo && fila_n == 5 &&
             paineis[3][2] == P_GELO;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    esperar_cd_t(); passo_t(0, 1);
    conferir(ok && j_col == 2 && j_lin == 2 &&
             itens_ativos_t() == 0 && fila_n == 5 &&
             fila_chips[4] == 0 && j_hp == 580,
             "conhecido gelo expira no passo vertical e volta");
  }

  /* escorregao de dentro pra fora no quadro da expiracao:
     destino virou coluna inimiga, passo nao anda e o
     conhecido do gelo e resgatado pro unico painel livre */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      if (!((c == 2 && l == 1) || (c == 1 && l == 1)))
        paineis[c][l] = P_BURACO;
    paineis[3][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 3; itens[0].lin = 1;
    itens[0].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 2; j_lin = 1;
    passo_t(1, 0);
    int ok = area_extra == 0 && j_col == 2 && j_lin == 1 &&
             itens[0].ativo && itens[0].col == 1 &&
             itens[0].lin == 1 && fila_n == 5;
    motor_frame(vazio);
    apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 580 && fila_n == 4 && itens[0].ativo;
    passo_t(-1, 0);
    conferir(ok && j_col == 1 && itens_ativos_t() == 0 &&
             fila_n == 5 && fila_chips[4] == 0,
             "gelo conhecido expira na ida, resgate e coleta");
  }

  /* fim do escorregao conhecido fila cheia na expiracao:
     gelo fragmento coleta, fim fica; libera, sai e volta */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    paineis[3][0] = P_RACHADO; paineis[2][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 3; j_lin = 0;
    motor_frame(diag);
    int ok = j_col == 2 && j_lin == 2 && j_hp == 530 &&
             !itens[0].ativo && itens[1].ativo && fila_n == 5;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 610 && fila_n == 4 && itens[1].ativo;
    esperar_cd_t(); passo_t(0, -1);
    ok = ok && j_col == 2 && j_lin == 0 && itens[1].ativo;
    esperar_cd_t(); passo_t(0, 1);
    conferir(ok && j_col == 2 && j_lin == 2 &&
             itens_ativos_t() == 0 && fila_n == 5 &&
             fila_chips[4] == 0,
             "fim conhecido expira no escorregao e coleta depois");
  }

  /* cooldown no quadro da expiracao com diagonal segurada:
     volta sem escorregar, segurado continua perdido,
     reapertar cai no gelo coletando gelo e fim */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    paineis[3][0] = P_RACHADO; paineis[2][1] = P_GELO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = 12;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_CANHAO, 5, 0, 1000);
    j_col = 3; j_lin = 0; mover_cd = 5;
    motor_frame(diag);
    int ok = area_extra == 0 && j_col == 2 && j_lin == 0 &&
             j_hp == 500 && itens_ativos_t() == 2;
    for (int i = 0; i < 10; i++) motor_frame(diag);
    ok = ok && j_col == 2 && j_lin == 0 && j_hp == 500;
    motor_frame(vazio);
    motor_frame(diag);
    conferir(ok && j_col == 2 && j_lin == 2 && j_hp == 530 &&
             chip_tem(12) && itens_ativos_t() == 0,
             "gelo expira em cooldown, segurado perde e reaperta");
  }

  /* Custom aberto com espera fora: quadros dentro do
     Custom nao mexem na espera nem nos itens; confirmar
     sem selecionar zera a fila e a cadeia coleta */
  for (int alvo = 0; alvo < 3; alvo++) {
    int chip_alvo = alvo == 0 ? -1 : alvo == 1 ? 12 : 0;
    int ok = montar_espera_t(chip_alvo);
    int ec = itens[espera_slot_t].col, el = itens[espera_slot_t].lin;
    Entrada x = {0}, start = {0};
    x.x = 1; start.start = 1;
    motor_frame(x);
    ok = ok && estado == T_CUSTOM && itens_ativos_t() == 6;
    for (int i = 0; i < 10; i++) motor_frame(vazio);
    ok = ok && estado == T_CUSTOM &&
         itens[espera_slot_t].col == ec &&
         itens[espera_slot_t].lin == el && itens_ativos_t() == 6 &&
         j_hp == 500 && fila_n == 5;
    motor_frame(start);
    ok = ok && estado == T_LUTA && fila_n == 0 &&
         itens[espera_slot_t].col == ec && itens_ativos_t() == 6;
    motor_frame(vazio);
    char nome[192];
    snprintf(nome, sizeof nome,
             "Custom aberto espera fora alvo=%d nao mexe", chip_alvo);
    conferir(ok, nome);
    ok = cadeia_espera_t();
    snprintf(nome, sizeof nome,
             "Custom espera fora alvo=%d coleta depois", chip_alvo);
    conferir(ok && (alvo == 1 ? chip_tem(12) && j_hp == 500
                     : alvo == 0 ? j_hp == 530
                                 : fila_n == 3), nome);
  }

  /* Custom selecionando 1 chip com espera fora: fila vira
     o selecionado, espera segue fora e coleta depois */
  {
    int ok = montar_espera_t(-1);
    int ec = itens[espera_slot_t].col;
    Entrada x = {0}, start = {0};
    x.x = 1; start.start = 1;
    motor_frame(x);
    mao_chip[0] = 4; mao_codigo[0] = CHIPS[4].codigo;
    mao_cursor = 0;
    apertar_a_t(); /* marca o chip da mao */
    motor_frame(vazio);
    motor_frame(start);
    ok = ok && estado == T_LUTA && fila_n == 1 &&
         fila_chips[0] == 4 && itens[espera_slot_t].col == ec &&
         itens_ativos_t() == 6;
    motor_frame(vazio);
    conferir(ok && cadeia_espera_t() && j_hp == 530,
             "Custom seleciona com espera fora e coleta depois");
  }

  /* direcional segurado dentro do Custom e ao fechar nao
     anda na luta; soltar e reapertar coleta o outro */
  {
    int ok = montar_espera_t(-1);
    Entrada x = {0}, dir = {0}, dir_start = {0};
    x.x = 1; dir.dir = 1; dir_start.dir = 1; dir_start.start = 1;
    motor_frame(x);
    motor_frame(dir); /* cursor anda, jogador nao */
    ok = ok && estado == T_CUSTOM && j_col == 1 && j_lin == 1;
    motor_frame(dir_start);
    ok = ok && estado == T_LUTA && j_col == 1 && fila_n == 0;
    motor_frame(dir); /* segurado continua perdido */
    ok = ok && j_col == 1 && j_lin == 1 && itens_ativos_t() == 6;
    motor_frame(vazio);
    conferir(ok && cadeia_espera_t() && j_hp == 530,
             "Custom direcional segurado nao anda, reapertar sim");
  }

  /* area re-roubada com timer baixo e Custom aberto: o
     timer congela dentro do Custom, espera segue na
     coluna roubada; fechar e expirar volta a esperar */
  {
    int ok = montar_espera_t(-1);
    fila_chips[0] = 8; fila_n = 5;
    apertar_a_t();
    motor_frame(vazio); /* resgate com a area nova */
    ok = ok && area_extra == 1;
    itens[espera_slot_t].col = 3; itens[espera_slot_t].lin = 1;
    area_timer = 3; custom_medidor = 720;
    Entrada x = {0}, start = {0};
    x.x = 1; start.start = 1;
    motor_frame(x);
    for (int i = 0; i < 10; i++) motor_frame(vazio);
    ok = ok && estado == T_CUSTOM && area_extra == 1 &&
         area_timer == 2 && itens[espera_slot_t].col == 3 &&
         itens_ativos_t() == 6 && j_hp == 500;
    motor_frame(start);
    motor_frame(vazio);
    ok = ok && estado == T_LUTA && area_extra == 1 &&
         fila_n == 0 && itens[espera_slot_t].col == 3;
    conferir(ok, "Custom congela area re-roubada com espera");
    area_timer = 1;
    motor_frame(vazio); /* expira: espera volta a esperar */
    ok = area_extra == 0 && itens[espera_slot_t].col == 3 &&
         itens_ativos_t() == 6 && j_hp == 500;
    conferir(ok && cadeia_espera_t() && j_hp == 530,
             "Custom fecha, area expira e espera coleta depois");
  }

  /* ultimo recurso com mina esperando na coluna roubada e
     curandeiro/fantasma no painel de volta saindo depois
     da volta: curandeiro cura o aliado e so sai pelo
     furacao pra cima da mina; fantasma sai sozinho pra
     cima da mina; mina explode no quadro seguinte, drop
     perde pro teto sem coleta e nada some */
  for (int variante = 0; variante < 4; variante++) {
    int curandeiro = variante % 2 == 0;
    int hp_alto = variante >= 2;
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 0; paineis[3][0] = P_GELO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[2][0] = P_NORMAL;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 0;
    itens[0].chip = -1;
    const int pos[5][2] = {{3,2},{4,0},{4,2},{5,0},{5,2}};
    for (int k = 0; k < 5; k++) {
      itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
      itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(1, E_CANHAO, 5, 1, 1000);
    inimigos[1].hp = 500;
    por_inimigo_longo_t(2, curandeiro ? E_CURANDEIRO : E_FANTASMA,
                2, 0, hp_alto ? 1000 : curandeiro ? 150 : 50);
    inimigos[2].timer = 2;
    minas[0].ativo = 1; minas[0].col = 3; minas[0].lin = 0;
    minas[0].timer = 420; minas[0].dano = 90; minas[0].ordem = 1;
    j_invuln = 1000; rng_estado = 79;
    motor_frame(vazio); /* volta de ultimo recurso */
    int ok = area_extra == 0 && j_col == 2 && j_lin == 0 &&
             j_hp == 500 && itens_ativos_t() == 6 &&
             itens[0].ativo && minas[0].ativo &&
             minas[0].col == 3 && minas[0].lin == 0 &&
             inimigos[2].col == 2 && inimigos[2].lin == 0 &&
             paineis[3][0] == P_GELO;
    char nome[192];
    snprintf(nome, sizeof nome,
             "ultimo recurso mina espera %s variante=%d volta",
             curandeiro ? "curandeiro" : "fantasma", variante);
    conferir(ok, nome);
    if (curandeiro) {
      motor_frame(vazio); /* cura o aliado depois da volta */
      ok = inimigos[1].hp == 540 && inimigos[2].col == 2 &&
           minas[0].ativo && itens_ativos_t() == 6;
      printf("curandeiro cura aliado=%d pos=%d,%d mina=%d ok=%d\n",
             inimigos[1].hp, inimigos[2].col, inimigos[2].lin,
             minas[0].ativo, ok);
      fila_chips[0] = 33; /* furacao puxa pra frente */
      apertar_a_t();
      printf("curandeiro furacao pos=%d,%d hp=%d ativo=%d mina=%d itens=%d canhao=%d,%d\n",
             inimigos[2].col, inimigos[2].lin, inimigos[2].hp,
             inimigos[2].ativo, minas[0].ativo, itens_ativos_t(),
             inimigos[1].col, inimigos[1].lin);
      ok = ok && inimigos[2].col == 3 && inimigos[2].lin == 0 &&
           minas[0].ativo && itens_ativos_t() == 6;
      motor_frame(vazio); /* mina explode nele */
      printf("ultimo curandeiro variante=%d hp=%d moedas=%d "
             "itens=%d aliado=%d ok=%d\n", variante,
             inimigos[2].hp, moedas, itens_ativos_t(),
             inimigos[1].hp, ok);
      snprintf(nome, sizeof nome,
               "mina esperando explode no curandeiro variante=%d",
               variante);
      conferir(ok && !minas[0].ativo && itens_ativos_t() == 6 &&
               (hp_alto ? inimigos[2].ativo &&
                          inimigos[2].hp == 1000 - 80 - 90 &&
                          moedas == 100
                        : !inimigos[2].ativo && moedas == 140),
               nome);
    } else {
      int saiu = 0;
      for (int i = 0; i < 80 && !saiu; i++) {
        inimigos[2].timer = 1;
        motor_frame(vazio);
        saiu = inimigos[2].col == 3 && inimigos[2].lin == 0;
      }
      ok = saiu && minas[0].ativo && itens_ativos_t() == 6 &&
           j_hp == 500;
      motor_frame(vazio); /* mina explode nele */
      printf("ultimo fantasma variante=%d hp=%d moedas=%d "
             "itens=%d ok=%d\n", variante, inimigos[2].hp,
             moedas, itens_ativos_t(), ok);
      snprintf(nome, sizeof nome,
               "mina esperando explode no fantasma variante=%d",
               variante);
      conferir(ok && !minas[0].ativo && itens_ativos_t() == 6 &&
               (hp_alto ? inimigos[2].ativo &&
                          inimigos[2].hp == 910 && moedas == 100
                        : !inimigos[2].ativo && moedas == 112),
               nome);
    }
    /* buraco se recupera, sai e volta coletando o
       fragmento que esperava sob o jogador */
    painel_timer[2][1] = 481;
    motor_frame(vazio);
    ok = paineis[2][1] == P_NORMAL && j_hp == 500;
    passo_t(0, 1);
    esperar_cd_t(); passo_t(0, -1);
    snprintf(nome, sizeof nome,
             "ultimo recurso variante=%d coleta depois da mina",
             variante);
    conferir(ok && j_col == 2 && j_lin == 0 && j_hp == 530 &&
             itens_ativos_t() == (curandeiro ? 4 : 5), nome);
  }

  /* mina esperando com timer expirando depois da volta:
     cruz acerta o curandeiro do painel de volta, ele
     cura antes e morre depois, drop perde pro teto */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 0; paineis[3][0] = P_GELO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[2][0] = P_NORMAL;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 0;
    itens[0].chip = -1;
    const int pos[5][2] = {{3,2},{4,0},{4,2},{5,0},{5,2}};
    for (int k = 0; k < 5; k++) {
      itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
      itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(1, E_CANHAO, 5, 1, 1000);
    inimigos[1].hp = 500;
    por_inimigo_longo_t(2, E_CURANDEIRO, 2, 0, 50);
    inimigos[2].timer = 2;
    minas[0].ativo = 1; minas[0].col = 3; minas[0].lin = 0;
    minas[0].timer = 3; minas[0].dano = 90; minas[0].ordem = 1;
    j_invuln = 1000; rng_estado = 79;
    motor_frame(vazio); /* volta, mina timer 3->2 */
    int ok = j_col == 2 && j_lin == 0 && minas[0].ativo &&
             inimigos[2].ativo;
    motor_frame(vazio); /* cura, mina timer 2->1 */
    ok = ok && inimigos[1].hp == 540 && minas[0].ativo;
    motor_frame(vazio); /* mina expira e cruz mata */
    conferir(ok && !minas[0].ativo && !inimigos[2].ativo &&
             moedas == 140 && itens_ativos_t() == 6 &&
             j_hp == 500,
             "mina esperando expira depois da volta e mata");
    painel_timer[2][1] = 481;
    motor_frame(vazio);
    passo_t(0, 1); esperar_cd_t(); passo_t(0, -1);
    conferir(j_col == 2 && j_lin == 0 && j_hp == 530 &&
             itens_ativos_t() == 5,
             "mina expirada depois da volta coleta depois");
  }

  /* fantasma sai do painel de volta pra painel sem mina:
     mina segue esperando, passo pro painel liberado com
     fila cheia nao coleta o conhecido, libera e coleta */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    j_col = 3; j_lin = 1; paineis[3][1] = P_RACHADO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    paineis[2][0] = P_NORMAL; paineis[2][1] = P_NORMAL;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 0;
    itens[0].chip = 0;
    const int pos[5][2] = {{3,2},{4,0},{4,2},{5,0},{5,2}};
    for (int k = 0; k < 5; k++) {
      itens[k + 1].ativo = 1; itens[k + 1].col = pos[k][0];
      itens[k + 1].lin = pos[k][1]; itens[k + 1].chip = 0;
    }
    fila_cheia_t();
    por_inimigo_longo_t(1, E_CANHAO, 5, 1, 1000);
    por_inimigo_longo_t(2, E_FANTASMA, 2, 0, 1000);
    inimigos[2].timer = 100000;
    minas[0].ativo = 1; minas[0].col = 4; minas[0].lin = 1;
    minas[0].timer = 420; minas[0].dano = 90; minas[0].ordem = 1;
    j_invuln = 1000; rng_estado = 79;
    motor_frame(vazio); /* volta pro (2,1) livre */
    int ok = j_col == 2 && j_lin == 1 && minas[0].ativo &&
             inimigos[2].col == 2 && inimigos[2].lin == 0;
    passo_t(0, -1); /* fantasma bloqueia o painel conhecido */
    ok = ok && j_col == 2 && j_lin == 1 && itens[0].ativo;
    motor_frame(vazio);
    inimigos[2].col = 5; inimigos[2].lin = 2; /* ele sai */
    motor_frame(vazio);
    ok = ok && minas[0].ativo && minas[0].col == 4;
    esperar_cd_t(); passo_t(0, -1);
    ok = ok && j_col == 2 && j_lin == 0 && itens[0].ativo &&
         fila_n == 5;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 580 && fila_n == 4 && itens[0].ativo;
    esperar_cd_t(); passo_t(0, 1);
    esperar_cd_t(); passo_t(0, -1);
    conferir(ok && j_col == 2 && j_lin == 0 &&
             itens_ativos_t() == 5 && fila_n == 5 &&
             fila_chips[4] == 0 && minas[0].ativo,
             "fantasma sai, mina espera e conhecido coleta");
  }

  /* espera reexpirando com drop adiado no mesmo quadro:
     mina mata antes, area reexpira e a espera volta a
     esperar, passo coleta outro liberando slot e o drop
     adiado nasce sob o jogador; cadeia coleta os dois */
  for (int alvo = 0; alvo < 2; alvo++)
    for (int dupla = 0; dupla < 2; dupla++) {
      int chip_alvo = alvo ? 12 : -1;
      int ok = montar_espera_t(chip_alvo);
      fila_chips[0] = dupla ? 27 : 8; fila_n = 5;
      apertar_a_t();
      motor_frame(vazio);
      ok = ok && area_extra == (dupla ? 2 : 1);
      inimigos[0].hp = 10; /* canhao da montar_espera */
      minas[0].ativo = 1; minas[0].col = 5; minas[0].lin = 1;
      minas[0].timer = 420; minas[0].dano = 90;
      minas[0].ordem = 1;
      j_invuln = 1000; rng_estado = 79;
      area_timer = 1;
      passo_t(1, 0); /* mina, reexpira, passo coleta outro */
      int drop = -1;
      for (int k = 0; k < 6; k++)
        if (itens[k].ativo && itens[k].chip == -1 &&
            k != espera_slot_t) drop = k;
      printf("espera drop alvo=%d dupla=%d pos=%d,%d hp=%d "
             "itens=%d espera=%d,%d drop=%d,%d moedas=%d ok=%d\n",
             chip_alvo, dupla, j_col, j_lin, j_hp,
             itens_ativos_t(), itens[espera_slot_t].col,
             itens[espera_slot_t].lin,
             drop >= 0 ? itens[drop].col : -1,
             drop >= 0 ? itens[drop].lin : -1, moedas, ok);
      ok = ok && area_extra == 0 && j_col == 2 && j_lin == 1 &&
           moedas == 125 && !minas[0].ativo &&
           itens[espera_slot_t].ativo &&
           itens[espera_slot_t].col > 2 && drop >= 0 &&
           itens[drop].col == 2 && itens[drop].lin == 1 &&
           itens_ativos_t() == 6 && drops_adiados_n == 0;
      char nome[192];
      snprintf(nome, sizeof nome,
               "espera reexpira drop adiado alvo=%d dupla=%d nasce",
               chip_alvo, dupla);
      conferir(ok, nome);
      esperar_cd_t(); passo_t(-1, 0); /* sai, drop fica sob ele */
      ok = j_col == 1 && j_lin == 1 && itens[drop].ativo;
      esperar_cd_t(); passo_t(1, 0); /* volta coletando o drop */
      ok = ok && j_col == 2 && j_lin == 1 && j_hp == 530 &&
           !itens[drop].ativo;
      esperar_cd_t(); passo_t(-1, 0);
      esperar_cd_t(); /* resgate traz a espera pra (2,1) */
      ok = ok && itens[espera_slot_t].col == 2 &&
           itens[espera_slot_t].lin == 1;
      passo_t(1, 0);
      snprintf(nome, sizeof nome,
               "espera reexpira drop alvo=%d dupla=%d coleta os dois",
               chip_alvo, dupla);
      conferir(ok && j_col == 2 && itens_ativos_t() == 4 &&
               (alvo ? chip_tem(12) && j_hp == 530
                     : j_hp == 560), nome);
    }

  /* mina presa com espada saindo do painel inimigo: com a
     DUPLA ainda ativa o resgate traz a mina pro painel
     liberado, espada golpeia e reposiciona pra cima dela;
     no quadro seguinte a mina explode, a area reexpira e
     a espera volta a esperar, passo coleta outro e o
     drop adiado nasce sob o jogador */
  for (int hp_alto = 0; hp_alto < 2; hp_alto++) {
    int ok = montar_espera_t(-1);
    fila_chips[0] = 27; fila_n = 5;
    apertar_a_t();
    motor_frame(vazio); /* DUPLA, resgate da espera */
    ok = ok && area_extra == 2;
    for (int l = 0; l < 3; l++) paineis[4][l] = P_BURACO;
    paineis[5][2] = P_BURACO;
    inimigos[0].ativo = 0; paineis[5][0] = P_BURACO;
    por_inimigo_longo_t(1, E_ESPADA, 5, 1, hp_alto ? 1000 : 50);
    inimigos[1].timer = 1; inimigos[1].estado = 0;
    minas[0].ativo = 1; minas[0].col = 5; minas[0].lin = 2;
    minas[0].timer = 420; minas[0].dano = 90; minas[0].ordem = 1;
    j_invuln = 1000; rng_estado = 79;
    motor_frame(vazio); /* espada teleporta pra frente */
    ok = ok && inimigos[1].col == 2 && inimigos[1].lin == 1 &&
         minas[0].ativo && minas[0].col == 5 &&
         minas[0].lin == 2 && itens_ativos_t() == 6;
    inimigos[1].timer = 1; /* golpeia e reposiciona depois */
    motor_frame(vazio); /* resgate mina pro painel livre */
    printf("mina resgate hp_alto=%d mina=%d,%d espada=%d,%d "
           "espera=%d,%d itens=%d ok=%d\n", hp_alto,
           minas[0].col, minas[0].lin, inimigos[1].col,
           inimigos[1].lin, itens[espera_slot_t].col,
           itens[espera_slot_t].lin, itens_ativos_t(), ok);
    ok = ok && area_extra == 2 && minas[0].ativo &&
         minas[0].col == 5 && minas[0].lin == 1 &&
         inimigos[1].col == 5 && inimigos[1].lin == 1 &&
         itens_ativos_t() == 6;
    char nome[192];
    snprintf(nome, sizeof nome,
             "mina resgate painel liberado hp_alto=%d", hp_alto);
    conferir(ok, nome);
    area_timer = 1; rng_estado = 79;
    passo_t(0, -1); /* mina, reexpira, passo coleta outro */
    int drop = -1;
    for (int k = 0; k < 6; k++)
      if (itens[k].ativo && itens[k].chip == -1 &&
          k != espera_slot_t) drop = k;
    printf("mina explode reexpira hp_alto=%d pos=%d,%d hp=%d "
           "moedas=%d itens=%d espera=%d,%d drop=%d,%d\n",
           hp_alto, j_col, j_lin, j_hp, moedas,
           itens_ativos_t(), itens[espera_slot_t].col,
           itens[espera_slot_t].lin,
           drop >= 0 ? itens[drop].col : -1,
           drop >= 0 ? itens[drop].lin : -1);
    ok = area_extra == 0 && j_col == 1 && j_lin == 0 &&
         !minas[0].ativo && itens[espera_slot_t].ativo &&
         itens[espera_slot_t].col > 2 &&
         (hp_alto ? inimigos[1].ativo &&
                    inimigos[1].hp == 910 && moedas == 100 &&
                    itens_ativos_t() == 5
                  : !inimigos[1].ativo && moedas == 135 &&
                    drop >= 0 && itens[drop].col == 1 &&
                    itens[drop].lin == 0 &&
                    itens_ativos_t() == 6);
    snprintf(nome, sizeof nome,
             "mina painel liberado explode e reexpira hp_alto=%d",
             hp_alto);
    conferir(ok, nome);
    esperar_cd_t(); passo_t(0, 1); /* sob conhecido fila cheia */
    ok = j_col == 1 && j_lin == 1;
    if (!hp_alto) {
      esperar_cd_t(); passo_t(0, -1); /* volta coletando o drop */
      ok = ok && j_col == 1 && j_lin == 0 && j_hp == 530 &&
           !itens[drop].ativo;
      esperar_cd_t(); passo_t(0, 1);
      ok = ok && j_col == 1 && j_lin == 1;
    }
    fila_chips[0] = 4; /* cura libera vaga pra cadeia */
    apertar_a_t(); motor_frame(vazio);
    ok = ok && fila_n == 4;
    esperar_cd_t(); passo_t(1, 0); /* coleta conhecido (2,1) */
    ok = ok && j_col == 2 && j_lin == 1;
    esperar_cd_t(); passo_t(-1, 0);
    esperar_cd_t(); /* resgate traz a espera pra painel livre */
    ok = ok && itens[espera_slot_t].col <= 2 &&
         itens[espera_slot_t].ativo;
    passo_t(itens[espera_slot_t].col - j_col,
          itens[espera_slot_t].lin - j_lin);
    snprintf(nome, sizeof nome,
             "espera mina resgate hp_alto=%d coleta depois",
             hp_alto);
    conferir(ok && !itens[espera_slot_t].ativo &&
             j_hp == (hp_alto ? 610 : 640), nome);
  }

  /* mina presa com painel liberado disputado: espada sai
     liberando (5,1) mas o canhao queria entrar no mesmo
     quadro e nao conseguiu; resgate traz a mina pro
     painel liberado e o canhao entra nele depois, mina
     explode no quadro da re-expiracao com drop adiado */
  {
    int ok = montar_espera_t(-1);
    fila_chips[0] = 27; fila_n = 5;
    apertar_a_t();
    motor_frame(vazio); /* DUPLA */
    for (int l = 0; l < 3; l++) paineis[4][l] = P_BURACO;
    paineis[5][2] = P_BURACO;
    inimigos[0].col = 5; inimigos[0].lin = 0; /* canhao */
    inimigos[0].hp = 50; inimigos[0].timer = 1;
    por_inimigo_longo_t(1, E_ESPADA, 5, 1, 1000);
    inimigos[1].timer = 1; inimigos[1].estado = 0;
    minas[0].ativo = 1; minas[0].col = 5; minas[0].lin = 2;
    minas[0].timer = 420; minas[0].dano = 90; minas[0].ordem = 1;
    j_invuln = 1000;
    motor_frame(vazio); /* canhao bloqueado, espada sai */
    ok = ok && area_extra == 2 && minas[0].col == 5 &&
         minas[0].lin == 2 && inimigos[0].col == 5 &&
         inimigos[0].lin == 0 && inimigos[1].col == 2 &&
         inimigos[1].lin == 1;
    inimigos[0].timer = 1; inimigos[1].timer = 100000;
    motor_frame(vazio); /* resgate mina, canhao entra */
    ok = ok && minas[0].col == 5 && minas[0].lin == 1 &&
         inimigos[0].col == 5 && inimigos[0].lin == 1 &&
         itens_ativos_t() == 6;
    conferir(ok, "mina resgate painel liberado canhao entra");
    area_timer = 1; rng_estado = 79;
    passo_t(0, -1); /* mina, reexpira, passo coleta outro */
    int drop = -1;
    for (int k = 0; k < 6; k++)
      if (itens[k].ativo && itens[k].chip == -1 &&
          k != espera_slot_t) drop = k;
    ok = area_extra == 0 && j_col == 1 && j_lin == 0 &&
         !minas[0].ativo && !inimigos[0].ativo &&
         moedas == 125 && itens[espera_slot_t].col > 2 &&
         drop >= 0 && itens[drop].col == 1 &&
         itens[drop].lin == 0 && itens_ativos_t() == 6;
    conferir(ok, "mina painel disputado explode e reexpira");
    esperar_cd_t(); passo_t(0, 1);
    esperar_cd_t(); passo_t(0, -1); /* coleta o drop voltando */
    ok = j_col == 1 && j_lin == 0 && j_hp == 530 &&
         !itens[drop].ativo;
    esperar_cd_t(); passo_t(0, 1);
    fila_chips[0] = 4;
    apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 610 && fila_n == 4;
    inimigos[1].timer = 1; /* espada golpeia e sai da frente */
    motor_frame(vazio);
    ok = ok && inimigos[1].col >= 4;
    esperar_cd_t(); passo_t(1, 0); /* coleta conhecido (2,1) */
    ok = ok && j_col == 2 && j_lin == 1;
    esperar_cd_t(); passo_t(-1, 0);
    esperar_cd_t(); /* resgate traz a espera pra (2,1) */
    ok = ok && itens[espera_slot_t].col == 2 &&
         itens[espera_slot_t].lin == 1;
    passo_t(1, 0);
    conferir(ok && j_col == 2 && !itens[espera_slot_t].ativo &&
             j_hp == 640,
             "espera mina painel disputado coleta depois");
  }

  /* diagonal no gelo com fim rachado e espada teleportando
     pra frente do fim no mesmo quadro: gelo coleta, fim
     conhecido/fragmento/chip novo conforme a fila, sair
     quebra o rachado sob o conhecido e o resgate traz */
  for (int variante = 0; variante < 3; variante++) {
    base_borda(); vitoria = 0;
    paineis[1][1] = P_GELO; paineis[2][2] = P_RACHADO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      if (!((c == 0 && l == 0) || (c == 1 && l == 1) ||
            (c == 1 && l == 2) || (c == 2 && l == 2)))
        paineis[c][l] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = variante == 0 ? 0 : variante == 1 ? -1 : 12;
    itens[2].ativo = 1; itens[2].col = 0; itens[2].lin = 0;
    itens[2].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_ESPADA, 5, 0, 1000);
    inimigos[0].timer = 1; inimigos[0].estado = 0;
    por_inimigo_longo_t(1, E_CANHAO, 5, 2, 1000);
    j_col = 0; j_lin = 0; j_invuln = 1000;
    passo_t(1, 1);
    int ok = j_col == 2 && j_lin == 2 &&
             j_hp == (variante == 1 ? 560 : 530) &&
             !itens[0].ativo &&
             inimigos[0].col == 3 && inimigos[0].lin == 2 &&
             paineis[2][2] == P_RACHADO &&
             (variante == 0 ? itens[1].ativo && fila_n == 5
              : variante == 1 ? !itens[1].ativo
                              : !itens[1].ativo && chip_tem(12));
    printf("diag rachado variante=%d pos=%d,%d hp=%d espada=%d,%d "
           "itens=%d ok=%d\n", variante, j_col, j_lin, j_hp,
           inimigos[0].col, inimigos[0].lin, itens_ativos_t(), ok);
    char nome[192];
    snprintf(nome, sizeof nome,
             "diag gelo fim rachado espada teleporta variante=%d",
             variante);
    conferir(ok, nome);
    if (variante == 0) {
      esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
      ok = j_hp == 610 && fila_n == 4 && itens[1].ativo &&
           j_col == 2 && j_lin == 2;
      printf("rachado libera hp=%d fila=%d ok=%d\n", j_hp, fila_n, ok);
      inimigos[0].timer = 1; /* golpeia e reposiciona */
      esperar_cd_t(); passo_t(-1, 0); /* sai: rachado quebra */
      printf("rachado sai pos=%d,%d painel=%d item=%d,%d espada=%d,%d hp=%d\n",
             j_col, j_lin, paineis[2][2], itens[1].col, itens[1].lin,
             inimigos[0].col, inimigos[0].lin, j_hp);
      ok = ok && j_col == 1 && j_lin == 2 &&
           paineis[2][2] == P_BURACO && itens[1].ativo &&
           itens[1].col == 2 && itens[1].lin == 2;
      motor_frame(vazio); /* resgate tira do buraco */
      printf("rachado resgate item=%d,%d ok=%d\n",
             itens[1].col, itens[1].lin, ok);
      ok = ok && itens[1].col == 1 && itens[1].lin == 1;
      esperar_cd_t(); passo_t(0, -1); /* gelo para e coleta */
      printf("rachado coleta pos=%d,%d itens=%d fila=%d ultimo=%d ok=%d\n",
             j_col, j_lin, itens_ativos_t(), fila_n,
             fila_n ? fila_chips[fila_n - 1] : -9, ok);
      conferir(ok && j_col == 1 && j_lin == 1 &&
               itens_ativos_t() == 1 && fila_n == 5 &&
               fila_chips[4] == 0,
               "rachado quebra sob conhecido, resgate e coleta");
    } else {
      esperar_cd_t(); passo_t(-1, 0);
      conferir(j_col == 1 && j_lin == 2 &&
               paineis[2][2] == P_BURACO &&
               itens_ativos_t() == 1,
               variante == 1
                 ? "fim rachado fragmento quebra ao sair"
                 : "fim rachado chip novo quebra ao sair");
    }
  }

  /* espada golpeia no quadro seguinte com o jogador ainda
     no fim rachado conhecido: dano 1x, rachado intacto,
     liberar parado nao coleta, sair quebra e resgata */
  {
    base_borda(); vitoria = 0;
    paineis[1][1] = P_GELO; paineis[2][2] = P_RACHADO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      if (!((c == 0 && l == 0) || (c == 1 && l == 1) ||
            (c == 1 && l == 2) || (c == 2 && l == 2)))
        paineis[c][l] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = 0;
    itens[2].ativo = 1; itens[2].col = 0; itens[2].lin = 0;
    itens[2].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_ESPADA, 5, 0, 1000);
    inimigos[0].timer = 1; inimigos[0].estado = 0;
    j_col = 0; j_lin = 0;
    passo_t(1, 1);
    int ok = j_col == 2 && j_lin == 2 && j_hp == 530 &&
             inimigos[0].col == 3 && inimigos[0].lin == 2;
    inimigos[0].timer = 1;
    motor_frame(vazio); /* golpe da espada */
    ok = ok && j_hp == 500 && paineis[2][2] == P_RACHADO &&
         itens[1].ativo && inimigos[0].col >= 4;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 580 && fila_n == 4 && itens[1].ativo;
    esperar_cd_t(); passo_t(-1, 0);
    ok = ok && j_col == 1 && paineis[2][2] == P_BURACO &&
         itens[1].ativo;
    motor_frame(vazio);
    ok = ok && itens[1].col == 1 && itens[1].lin == 1;
    esperar_cd_t(); passo_t(0, -1);
    conferir(ok && j_col == 1 && j_lin == 1 &&
             itens_ativos_t() == 1 && fila_n == 5,
             "espada golpeia no rachado conhecido e resgate coleta");
  }

  /* diagonal na expiracao caindo no gelo com fim rachado
     conhecido e espada teleportando pra frente do fim */
  {
    base_borda(); vitoria = 0;
    area_extra = 1; area_timer = 1;
    paineis[3][0] = P_RACHADO; paineis[2][1] = P_GELO;
    paineis[2][2] = P_RACHADO;
    for (int c = 0; c < 2; c++) for (int l = 0; l < 3; l++)
      paineis[c][l] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 2; itens[0].lin = 1;
    itens[0].chip = -1;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = 0;
    itens[2].ativo = 1; itens[2].col = 2; itens[2].lin = 0;
    itens[2].chip = 0;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_ESPADA, 5, 0, 1000);
    inimigos[0].timer = 1; inimigos[0].estado = 0;
    j_col = 3; j_lin = 0; j_invuln = 1000;
    motor_frame(diag);
    int ok = area_extra == 0 && j_col == 2 && j_lin == 2 &&
             j_hp == 530 && !itens[0].ativo && itens[1].ativo &&
             inimigos[0].col == 3 && inimigos[0].lin == 2 &&
             paineis[3][0] == P_BURACO &&
             paineis[2][2] == P_RACHADO;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 610 && fila_n == 4 && itens[1].ativo;
    esperar_cd_t(); passo_t(0, -1); /* sai pelo gelo, quebra */
    ok = ok && j_col == 2 && j_lin == 0 &&
         paineis[2][2] == P_BURACO && itens[1].ativo;
    motor_frame(vazio); /* resgate: so (2,1) gelo livre */
    ok = ok && itens[1].col == 2 && itens[1].lin == 1;
    esperar_cd_t(); passo_t(0, 1);
    conferir(ok && j_col == 2 && j_lin == 1 &&
             itens_ativos_t() == 1 && fila_n == 5 &&
             fila_chips[4] == 0,
             "diag expira gelo fim rachado espada e resgate");
  }

  /* gelo conhecido e fim rachado conhecido, fila cheia,
     espada teleporta pra frente do fim: os dois ficam,
     liberar um coleta o do gelo na volta, sair quebra o
     rachado sob o outro e o resgate coleta */
  {
    base_borda(); vitoria = 0;
    paineis[1][1] = P_GELO; paineis[2][2] = P_RACHADO;
    for (int c = 0; c < 3; c++) for (int l = 0; l < 3; l++)
      if (!((c == 0 && l == 0) || (c == 1 && l == 1) ||
            (c == 1 && l == 2) || (c == 2 && l == 2)))
        paineis[c][l] = P_BURACO;
    itens[0].ativo = 1; itens[0].col = 1; itens[0].lin = 1;
    itens[0].chip = 0;
    itens[1].ativo = 1; itens[1].col = 2; itens[1].lin = 2;
    itens[1].chip = 1;
    itens[2].ativo = 1; itens[2].col = 0; itens[2].lin = 0;
    itens[2].chip = 0;
    paineis[1][2] = P_BURACO;
    fila_cheia_t();
    por_inimigo_longo_t(0, E_ESPADA, 5, 0, 1000);
    inimigos[0].timer = 1; inimigos[0].estado = 0;
    j_col = 0; j_lin = 0; j_invuln = 1000;
    passo_t(1, 1);
    int ok = j_col == 2 && j_lin == 2 && j_hp == 500 &&
             itens_ativos_t() == 3 && fila_n == 5 &&
             inimigos[0].col == 3 && inimigos[0].lin == 2;
    esperar_cd_t(); apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 580 && fila_n == 4 &&
         itens_ativos_t() == 3;
    esperar_cd_t(); passo_t(-1, -1); /* volta pelo gelo */
    ok = ok && j_col == 0 && j_lin == 0 && !itens[0].ativo &&
         itens[1].ativo && paineis[2][2] == P_BURACO &&
         fila_n == 5 && fila_chips[4] == 0;
    motor_frame(vazio); /* resgate do fim rachado */
    ok = ok && itens[1].col == 1 && itens[1].lin == 1;
    fila_chips[0] = 4;
    apertar_a_t(); motor_frame(vazio);
    ok = ok && j_hp == 660 && fila_n == 4 && itens[1].ativo;
    esperar_cd_t(); passo_t(1, 1);
    conferir(ok && j_col == 1 && j_lin == 1 &&
             itens_ativos_t() == 1 && fila_n == 5 &&
             fila_chips[4] == 1,
             "gelo e fim rachado conhecidos espada coleta um por vez");
  }

#undef conferir
    conferir(esp_ok,
             "conhecido gelo expira Custom, ultimo mina espera "
             "e espera drop diag rachado espada");
  }

  /* inimigos novos: nascem e agem sem travar */
  {
    const int novos[4] = {E_ARANHA, E_EXPLOSIVO, E_LADRAO, E_INVOCADOR};
    const char *nomes[4] = {"aranha de dados", "bomba viva",
                            "ladrao de moedas", "invocador sombrio"};
    for (int k = 0; k < 4; k++) {
      luta_limpa(6);
      etapa = 1;
      nascer_tipo(novos[k]);
      conferir(inimigos_vivos() == 1, nomes[k]);
      Entrada vazio = {0};
      for (int i = 0; i < 500; i++) atualizar_luta(vazio);
      conferir(estado == T_LUTA, "comportamento novo sem travar");
    }
    /* bomba viva explode sozinha e conta pra cota, sem recompensa */
    luta_limpa(6); etapa = 1; moedas = 0;
    nascer_tipo(E_EXPLOSIVO);
    Entrada vazio = {0};
    for (int i = 0; i < 900 && inimigos_vivos(); i++) atualizar_luta(vazio);
    conferir(abatidos_v >= 1, "bomba viva explodiu e contou pra cota");
    /* invocador chama fantasma */
    luta_limpa(6); etapa = 1;
    nascer_tipo(E_INVOCADOR);
    int chamou = 0;
    for (int i = 0; i < 1500; i++) {
      atualizar_luta(vazio);
      if (inimigos_vivos() > 1) chamou = 1;
    }
    conferir(chamou, "invocador chamou fantasma");
  }

  /* cenarios novos: fases 6, 7 e 8 com nome e desenho proprios */
  for (int f = 6; f <= 8; f++) {
    luta_limpa(f);
    conferir(cenario_atual() == f - 1, CENARIOS[f - 1].nome);
    por_inimigo(0, E_ARANHA, 4, 0, 90);
    por_inimigo(1, E_INVOCADOR, 5, 1, 130);
    desenhar_luta();
  }
  conferir(1, "cenarios 6/7/8 desenhados sem travar");

  /* fim de fase: bonus sem dano + loja entre fases + proxima fase */
  luta_limpa(1);
  moedas = 0; dano_na_fase = 0;
  etapa = 1; abatidos_v = cota_virus;
  memset(inimigos, 0, sizeof inimigos);
  Entrada vazio = {0};
  atualizar_luta(vazio);
  conferir(estado == T_LOJA, "fim da fase abre a loja");
  conferir(ultimo_bonus == 40 + 60 + 40, "bonus sem dano da fase 1 = 140");
  conferir(moedas == 140, "bonus caiu no saldo");
  conferir(loja_proxima_fase == 2, "loja sabe a proxima fase");
  /* compra na loja entre fases: chip 14 custa 250, ainda nao da */
  loja_sel = 14; ant = vazio;
  Entrada a = {0}; a.a = 1;
  atualizar_loja(a);
  conferir(!loja_confirmando && !chip_tem(14),
           "sem moedas nao confirma compra");
  moedas = 1000;
  ant = vazio; atualizar_loja(a);
  conferir(loja_confirmando == 1, "A pede confirmacao da compra");
  ant = vazio; atualizar_loja(a);
  conferir(chip_tem(14) && moedas == 750, "compra confirmada debita 250");
  ant = vazio; atualizar_loja(a); /* ja tem */
  conferir(moedas == 750, "comprar de novo nao debita");
  Entrada b = {0}; b.b = 1;
  ant = vazio; atualizar_loja(b);
  conferir(estado == T_LUTA && fase == 2, "sair da loja entra na fase 2");
  conferir(cenario_atual() == 1, "fase 2 e a Fornalha Binaria");

  /* save novo guarda moedas e pasta */
  moedas = 777; chip_dar(40); chip_dar(47); salvar();
  moedas = 0; chips_tem_lo = 0; chips_tem_hi = 0;
  carregar();
  conferir(moedas == 777 && chip_tem(40) && chip_tem(47) && chip_tem(14),
           "save guarda moedas e chips comprados");

  /* regressao 2026-12-20: valor alto legitimo nao apaga o save.
     Antes, moedas/recorde >= 10.000.000 faziam carregar() descartar
     moedas, pasta comprada, recorde e fase liberada. */
  moedas = 10000000; recorde = 500; fase_liberada = 5; salvar();
  moedas = 0; chips_tem_lo = 0; chips_tem_hi = 0; recorde = 0;
  fase_liberada = 1; carregar();
  conferir(moedas == VALOR_MAX_SAVE && chip_tem(40) && recorde == 500 &&
           fase_liberada == 5,
           "moedas no teto: pasta e recorde sobrevivem");
  moedas = 777; recorde = 10000000; fase_liberada = 8; salvar();
  moedas = 0; chips_tem_lo = 0; chips_tem_hi = 0; recorde = 0;
  fase_liberada = 1; carregar();
  conferir(moedas == 777 && chip_tem(40) &&
           recorde == VALOR_MAX_SAVE && fase_liberada == 8,
           "recorde no teto: save inteiro sobrevive");
  /* principal corrompido cai pro .bak da escrita atomica */
  moedas = 4242; chip_dar(33); recorde = 111; salvar();
  rename("/tmp/rede-fantasma-save.bin", "/tmp/rede-fantasma-save.bin.bak");
  {
    FILE *f = fopen("/tmp/rede-fantasma-save.bin", "wb");
    int lixo[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    fwrite(lixo, sizeof(int), 8, f); fclose(f);
  }
  moedas = 0; chips_tem_lo = 0; chips_tem_hi = 0; recorde = 0;
  carregar();
  conferir(moedas == 4242 && chip_tem(33) && recorde == 111,
           "save principal corrompido: usa o .bak");
  /* desistir na pausa (SELECT) guarda moedas e recorde */
  remove("/tmp/rede-fantasma-save.bin");
  remove("/tmp/rede-fantasma-save.bin.bak");
  motor_iniciar("/tmp");
  pers_sel = 0; modo_infinito = 0; iniciar_jogo();
  moedas = 999; pontuacao = 31337; recorde = 0;
  estado = T_PAUSA; memset(&ant, 0, sizeof ant);
  {
    Entrada sel = {0}; sel.select = 1; motor_frame(sel);
  }
  moedas = 0; recorde = 0; carregar();
  conferir(moedas == 999 && recorde == 31337,
           "desistir na pausa guarda moedas e recorde");

  /* Continuar (decisao do Guigo 2026-12-28): fechar a fase
     grava checkpoint da proxima (lutador, fase, pontos com
     bonus e HP ja curado); reabrir o jogo e confirmar no menu
     retoma dali, sem passar pela selecao. */
  luta_limpa(2);
  jogador = 1; pers_sel = 1; pontuacao = 5000;
  j_hp_max = 650; j_hp = 200; dano_na_fase = 1;
  etapa = 1; abatidos_v = cota_virus;
  memset(inimigos, 0, sizeof inimigos);
  atualizar_luta(vazio);
  conferir(estado == T_LOJA && cont_fase == 3 && cont_pers == 1 &&
           cont_pontos == 7000 && cont_hp == 416,
           "fechar fase grava checkpoint da proxima");
  motor_iniciar("/tmp");
  conferir(cont_fase == 3 && cont_pers == 1 && estado == T_TITULO,
           "reabrir le o checkpoint do Continuar");
  menu_sel = 0; memset(&ant, 0, sizeof ant);
  { Entrada e = {0}; e.a = 1; motor_frame(e); }
  conferir(estado == T_LUTA && fase == 3 && jogador == 1 &&
           pontuacao == 7000 && j_hp == 416,
           "Continuar retoma fase, lutador, pontos e HP");
  /* desistir na pausa nao apaga o checkpoint */
  estado = T_PAUSA; memset(&ant, 0, sizeof ant);
  { Entrada e = {0}; e.select = 1; motor_frame(e); }
  conferir(estado == T_TITULO && cont_fase == 3,
           "desistir mantem o Continuar");
  /* infinito nao sobrescreve o checkpoint da campanha */
  pers_sel = 0; modo_infinito = 1; iniciar_jogo();
  conferir(cont_fase == 3 && cont_pers == 1,
           "infinito nao apaga o Continuar da campanha");
  modo_infinito = 0;
  /* novo jogo sobrescreve o checkpoint pra fase 1 */
  pers_sel = 1; iniciar_jogo();
  conferir(cont_fase == 1 && cont_pers == 1 && cont_pontos == 0,
           "novo jogo recomeca o checkpoint");
  /* zerar limpa o Continuar */
  luta_limpa(TOTAL_FASES);
  etapa = 1; abatidos_v = cota_virus;
  rei_pendente = 0; /* Rei ja derrotado neste cenario */
  memset(inimigos, 0, sizeof inimigos);
  atualizar_luta(vazio);
  conferir(estado == T_FIM && cont_fase == 0,
           "zerar limpa o Continuar");
  /* save antigo (4 ints, sem extensao): continua da fase
     liberada escolhendo o lutador, sem quebrar */
  {
    int velho[4];
    velho[0] = 0x52465031; velho[1] = 123; velho[2] = 5;
    velho[3] = velho[0] ^ velho[1] ^ velho[2];
    FILE *f = fopen("/tmp/rede-fantasma-save.bin", "wb");
    fwrite(velho, sizeof(int), 4, f); fclose(f);
    remove("/tmp/rede-fantasma-save.bin.bak");
  }
  motor_iniciar("/tmp");
  conferir(recorde == 123 && cont_fase == 5 && cont_pers == -1,
           "save antigo vira Continuar na fase liberada");
  menu_sel = 0; memset(&ant, 0, sizeof ant);
  { Entrada e = {0}; e.a = 1; motor_frame(e); }
  conferir(estado == T_SELECAO && continuar_pendente,
           "Continuar antigo pede o lutador");
  pers_sel = 2; memset(&ant, 0, sizeof ant);
  { Entrada e = {0}; e.a = 1; motor_frame(e); }
  conferir(estado == T_LUTA && fase == 5 && jogador == 2 &&
           j_hp == j_hp_max,
           "Continuar antigo entra na fase com HP cheio");
  /* extensao corrompida nao derruba o resto do save */
  moedas = 4321; recorde = 222; fase_liberada = 3;
  cont_pers = 4; cont_fase = 3; cont_pontos = 9000; cont_hp = 500;
  salvar();
  {
    int dados[13];
    FILE *f = fopen("/tmp/rede-fantasma-save.bin", "rb");
    size_t lidos = fread(dados, sizeof(int), 13, f); fclose(f);
    conferir(lidos == 13, "save novo tem a extensao do Continuar");
    dados[10] ^= 0xFFFF; /* corrompe so a extensao */
    f = fopen("/tmp/rede-fantasma-save.bin", "wb");
    fwrite(dados, sizeof(int), 13, f); fclose(f);
    remove("/tmp/rede-fantasma-save.bin.bak");
  }
  motor_iniciar("/tmp");
  conferir(moedas == 4321 && recorde == 222 && cont_pers == -1 &&
           cont_fase == 3,
           "extensao corrompida: save sobrevive, Continuar cai pra fase");
  /* regressao 2026-12-31: extensao valida com fase 0 mas lutador
     gravado nao pode voltar com Continuar fantasma */
  cont_pers = 2; cont_fase = 0; cont_pontos = 900; cont_hp = 400;
  salvar(); motor_iniciar("/tmp");
  conferir(cont_pers == -1 && cont_fase == 0 && cont_pontos == 0 &&
           cont_hp == 0,
           "Continuar com fase 0 limpa lutador/pontos/HP");
  remove("/tmp/rede-fantasma-save.bin");
  remove("/tmp/rede-fantasma-save.bin.bak");
  motor_iniciar("/tmp");
  conferir(cont_fase == 0, "sem save nao tem Continuar");

  /* regressao 2026-12-28: modo infinito so nascia fantasma pra
     sempre (etapa 0 com cota 9999 nunca virava). Depois de 12
     fantasmas abatidos a mistura de virus tem que entrar, sem rei. */
  motor_iniciar("/tmp");
  pers_sel = 0; modo_infinito = 1; iniciar_jogo();
  rng_estado = 987654321u;
  {
    int so_fantasma = 1, virus = 0, rei = 0, tipos_vistos = 0;
    for (int i = 0; i < 60; i++) {
      memset(inimigos, 0, sizeof inimigos);
      nascer_inimigo();
      for (int k = 0; k < 8; k++) if (inimigos[k].ativo) {
        if (inimigos[k].tipo != E_FANTASMA) so_fantasma = 0;
        tipos_vistos |= 1 << inimigos[k].tipo;
      }
    }
    conferir(so_fantasma, "infinito comeca so com fantasmas");
    abatidos_f = 12;
    for (int i = 0; i < 300; i++) {
      memset(inimigos, 0, sizeof inimigos);
      nascer_inimigo();
      for (int k = 0; k < 8; k++) if (inimigos[k].ativo) {
        if (inimigos[k].tipo != E_FANTASMA &&
            inimigos[k].tipo != E_SOMBRA) virus++;
        if (inimigos[k].tipo == E_REI) rei++;
        tipos_vistos |= 1 << inimigos[k].tipo;
      }
    }
    conferir(virus > 100 && !rei,
             "infinito mistura virus depois dos fantasmas, sem rei");
    conferir(tipos_vistos == (1 << 11) - 1,
             "infinito alcanca os 11 tipos menos o rei");
  }
  modo_infinito = 0;

  /* rodada 2026-12-29 06:04: BOMBA/BOMBA GRANDE explodem em
     cruz tambem no acerto direto (antes so explodiam caindo
     no chao; acertar o inimigo de frente apagava a cruz) */
  {
    int bomba_ok = 1;
    for (int volta = 0; volta < 2; volta++) {
      luta_limpa(1); etapa = 1; abatidos_v = 0; spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(itens, 0, sizeof itens);
      memset(minas, 0, sizeof minas);
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
        paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
      }
      j_col = 2; j_lin = 1; j_x = centro_x(2); j_y = centro_y(1);
      por_inimigo(0, E_CANHAO, 4, 1, 100000);
      por_inimigo(1, E_CANHAO, 4, 0, 100000);
      por_inimigo(2, E_CANHAO, 4, 2, 100000);
      por_inimigo(3, E_CANHAO, 5, 1, 100000);
      por_inimigo(4, E_CANHAO, 5, 0, 100000);
      for (int k = 0; k < 5; k++) inimigos[k].timer = 100000;
      usar_chip(volta ? 17 : 3);
      Entrada vazio = {0};
      for (int i = 0; i < 160; i++) { quadro++; atualizar_luta(vazio); }
      int dano = volta ? 100 : 60;
      if (inimigos[0].hp != 100000 - dano ||
          inimigos[1].hp != 100000 - dano ||
          inimigos[2].hp != 100000 - dano ||
          inimigos[3].hp != 100000 - dano)
        bomba_ok = 0;
      /* diagonal: fora da cruz raio 1, dentro do raio 2 */
      if (inimigos[4].hp != (volta ? 100000 - dano : 100000))
        bomba_ok = 0;
    }
    conferir(bomba_ok,
             "bomba explode em cruz no acerto direto, grande maior");
  }

  /* rodada 2026-12-29 08:04: MISSIL TRIPLO distribui um
     missil em cada inimigo (antes dois iam no mais fraco e
     o do meio era ignorado com 3 vivos); com menos inimigos
     que misseis, repete o alvo */
  {
    int triplo_ok = 1;
    luta_limpa(1); etapa = 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    por_inimigo(0, E_CANHAO, 5, 0, 300);
    por_inimigo(1, E_CANHAO, 5, 1, 200);
    por_inimigo(2, E_CANHAO, 5, 2, 100);
    usar_chip(30);
    int por_alvo[3] = {0, 0, 0}, total = 0;
    for (int k = 0; k < 32; k++)
      if (tiros[k].ativo && tiros[k].tipo == 6) {
        total++;
        if (tiros[k].alvo >= 0 && tiros[k].alvo < 3)
          por_alvo[tiros[k].alvo]++;
      }
    if (total != 3 || por_alvo[0] != 1 || por_alvo[1] != 1 ||
        por_alvo[2] != 1)
      triplo_ok = 0;
    luta_limpa(1); etapa = 1; spawn_timer = 100000;
    memset(inimigos, 0, sizeof inimigos);
    memset(tiros, 0, sizeof tiros);
    por_inimigo(0, E_CANHAO, 5, 1, 300);
    usar_chip(30);
    total = 0;
    for (int k = 0; k < 32; k++)
      if (tiros[k].ativo && tiros[k].tipo == 6 &&
          tiros[k].alvo == 0)
        total++;
    if (total != 3) triplo_ok = 0;
    conferir(triplo_ok,
             "missil triplo mira um em cada inimigo, repete se faltar");
  }

  /* rodada 2026-12-29 09:04: o Rei da fase final nao pode
     ser pulado -- antes so nascia com o campo limpo
     exatamente em cota-1; matar os ultimos virus com
     companhia viva (ou dano em todos saltando a cota)
     zerava o jogo sem chefao. Agora nasce em cota-1 mesmo
     com vivos, a fase so fecha depois dele (e dos lacaios
     que ele chamar) e nao nasce um segundo */
  {
    int rei_ok = 1;
    for (int volta = 0; volta < 2; volta++) {
      luta_limpa(TOTAL_FASES); etapa = 1;
      abatidos_v = cota_virus - 2; spawn_timer = 1;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(itens, 0, sizeof itens);
      memset(minas, 0, sizeof minas);
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
        paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
      }
      por_inimigo(0, E_CANHAO, 4, 0, 10);
      por_inimigo(1, E_CANHAO, 4, 2, 10);
      inimigos[0].timer = inimigos[1].timer = 100000;
      Entrada vazio = {0};
      if (volta == 0) {
        dano_inimigo(0, 999, 1); /* cota-1, ainda 1 vivo */
        for (int i = 0; i < 200; i++) { quadro++; atualizar_luta(vazio); }
        dano_inimigo(1, 999, 1); /* cota, Rei ainda vivo */
      } else {
        dano_todos(999, 1); /* salta a cota de uma vez */
        for (int i = 0; i < 200; i++) { quadro++; atualizar_luta(vazio); }
      }
      int rei = -1;
      for (int i = 0; i < 8; i++)
        if (inimigos[i].ativo && inimigos[i].tipo == E_REI) rei = i;
      if (rei < 0 || estado != T_LUTA) rei_ok = 0;
      for (int r = 0; r < 10 && estado == T_LUTA; r++) {
        for (int i = 0; i < 8; i++)
          if (inimigos[i].ativo) dano_inimigo(i, 99999, 1);
        for (int i = 0; i < 5; i++) { quadro++; atualizar_luta(vazio); }
        for (int i = 0; i < 8; i++)
          if (inimigos[i].ativo && inimigos[i].tipo == E_REI)
            rei_ok = 0; /* segundo Rei nunca */
      }
      if (estado != T_FIM || !vitoria) rei_ok = 0;
    }
    conferir(rei_ok, "Rei da fase final nao pode ser pulado");
  }

  /* rodada 2026-12-29 10:04: o curandeiro cura quem mais
     precisa (mais HP faltando), nao o ultimo ferido na
     ordem dos slots -- antes a cura de 40 ia pra quem
     faltava 1 HP e era desperdicada no teto enquanto o
     aliado quase morto ficava sem nada. Ele nao se cura */
  {
    int cura_ok = 1;
    for (int volta = 0; volta < 3; volta++) {
      luta_limpa(1); etapa = 1; spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(itens, 0, sizeof itens);
      memset(minas, 0, sizeof minas);
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
        paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
      }
      por_inimigo(0, E_CURANDEIRO, 5, 0, 80);
      inimigos[0].timer = 1;
      Entrada vazio = {0};
      if (volta == 0) {
        por_inimigo(1, E_CANHAO, 4, 1, 200); inimigos[1].hp = 10;
        por_inimigo(2, E_CANHAO, 4, 2, 200); inimigos[2].hp = 199;
        inimigos[1].timer = inimigos[2].timer = 100000;
        quadro++; atualizar_luta(vazio);
        if (inimigos[1].hp != 50 || inimigos[2].hp != 199)
          cura_ok = 0;
      } else if (volta == 1) {
        por_inimigo(2, E_CANHAO, 4, 2, 200); inimigos[2].hp = 150;
        inimigos[2].timer = 100000;
        quadro++; atualizar_luta(vazio);
        if (inimigos[2].hp != 190) cura_ok = 0;
      } else {
        inimigos[0].hp = 5; /* curandeiro quase morto */
        por_inimigo(1, E_CANHAO, 4, 1, 200); inimigos[1].hp = 190;
        inimigos[1].timer = 100000;
        quadro++; atualizar_luta(vazio);
        if (inimigos[0].hp != 5 || inimigos[1].hp != 200)
          cura_ok = 0;
      }
    }
    conferir(cura_ok,
             "curandeiro cura quem mais precisa, nao se cura");
  }

  /* rodada 2026-12-29 11:04: teia e roubo do ladrao nao
     pegam quando a barreira absorve o golpe inteiro (igual
     escudo/invulnerabilidade); barreira parcial deixa o
     golpe chegar no HP e o efeito pega */
  {
    int barr_ok = 1;
    Entrada vazio = {0};
    /* volta: 0 roubo/barreira cheia, 1 teia/barreira cheia,
       2 roubo sem barreira, 3 roubo/barreira parcial,
       4 teia sem barreira */
    for (int volta = 0; volta < 5; volta++) {
      luta_limpa(1); etapa = 1; spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(itens, 0, sizeof itens);
      memset(minas, 0, sizeof minas);
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
        paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
      }
      j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
      j_hp = 500; j_hp_max = 1000;
      j_invuln = 0; escudo_timer = 0; reflexo_timer = 0;
      barreira_hp = volta < 2 ? 120 : volta == 3 ? 10 : 0;
      j_lento = 0; moedas = 100;
      aliado_tipo = 0; aliado_timer = 0;
      int tipo = volta == 1 || volta == 4 ? 12 : 13;
      int dano = tipo == 12 ? 10 : 15;
      atirar(1, 3, 1, dano, tipo, -1);
      tiros[0].x = j_x + 10; tiros[0].y = j_y - 20;
      tiros[0].vx = -4.2f; tiros[0].vy = 0;
      quadro++; atualizar_luta(vazio);
      if (volta == 0 && (moedas != 100 || barreira_hp != 105 ||
                         j_hp != 500)) barr_ok = 0;
      if (volta == 1 && (j_lento != 0 || barreira_hp != 110 ||
                         j_hp != 500)) barr_ok = 0;
      if (volta == 2 && (moedas != 75 || j_hp != 485))
        barr_ok = 0;
      if (volta == 3 && (moedas != 75 || barreira_hp != 0 ||
                         j_hp != 495)) barr_ok = 0;
      if (volta == 4 && (j_lento != 300 || j_hp != 490))
        barr_ok = 0;
    }
    conferir(barr_ok,
             "barreira cheia segura teia e roubo, parcial nao");
  }

  /* rodada 2026-12-29 12:04: aranha de dados anda na
     diagonal de verdade (aproxima e alinha na mesma acao,
     como o comentario do case e o README prometem); antes
     so andava num eixo por vez. Diagonal bloqueada tenta
     um eixo de cada vez, igual a bomba viva */
  {
    int aranha_ok = 1;
    Entrada vazio = {0};
    /* volta: 0 diagonal descendo, 1 diagonal subindo,
       2 diagonal+vertical em buraco (tenta horizontal, sem
       teia), 3 mesma linha aproxima, 4 coluna da frente so
       alinha, 5 diagonal em buraco (cai pro vertical) */
    const int ini_col[6] = {5, 5, 5, 5, 3, 5};
    const int ini_lin[6] = {0, 2, 0, 1, 0, 0};
    const int fim_col[6] = {4, 4, 4, 4, 3, 5};
    const int fim_lin[6] = {1, 1, 0, 1, 1, 1};
    for (int volta = 0; volta < 6; volta++) {
      luta_limpa(1); etapa = 1; spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(itens, 0, sizeof itens);
      memset(minas, 0, sizeof minas);
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
        paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
      }
      if (volta == 2 || volta == 5) paineis[4][1] = P_BURACO;
      if (volta == 2) paineis[5][1] = P_BURACO;
      j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
      j_hp = 500; j_hp_max = 1000;
      aliado_tipo = 0; aliado_timer = 0;
      por_inimigo(0, E_ARANHA, ini_col[volta], ini_lin[volta],
                  100000);
      inimigos[0].timer = 1;
      quadro++; atualizar_luta(vazio);
      int teias = 0;
      for (int k = 0; k < 32; k++)
        if (tiros[k].ativo && tiros[k].dono == 1 &&
            tiros[k].tipo == 12) teias++;
      if (inimigos[0].col != fim_col[volta] ||
          inimigos[0].lin != fim_lin[volta] ||
          teias != (volta == 2 ? 0 : 1))
        aranha_ok = 0;
    }
    conferir(aranha_ok,
             "aranha anda na diagonal, bloqueada tenta eixo");
  }

  /* rodada 2026-12-29 13:04: o Rei sorteia chamar virus
     1 em 3 acoes; com 4 vivos o chamado nao cabe e a acao
     era turno perdido. Sem vaga, atira o tiro mirado,
     igual a reserva do invocador. Sementes do LCG que dao
     golpe 0/1/2 no primeiro rnd_n(3): 5, 1, 2 */
  {
    int rei_ok = 1;
    Entrada vazio = {0};
    const unsigned sementes[4] = {2, 5, 1, 2};
    const int companhia[4] = {3, 3, 3, 0};
    const int tiros_esperados[4] = {1, 1, 3, 0};
    const int vivos_esperados[4] = {4, 4, 4, 2};
    for (int volta = 0; volta < 4; volta++) {
      luta_limpa(8); etapa = 1; rei_pendente = 0;
      spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(itens, 0, sizeof itens);
      memset(minas, 0, sizeof minas);
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
        paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
      }
      j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
      aliado_tipo = 0; aliado_timer = 0;
      por_inimigo(0, E_REI, 5, 1, 100000);
      inimigos[0].timer = 1;
      for (int i = 0; i < companhia[volta]; i++) {
        por_inimigo(i + 1, E_CAPACETE, 3 + i, i, 100000);
        inimigos[i + 1].timer = 100000;
      }
      rng_estado = sementes[volta];
      quadro++; atualizar_luta(vazio);
      int tiros_n = 0;
      for (int k = 0; k < 32; k++)
        if (tiros[k].ativo && tiros[k].dono == 1) tiros_n++;
      if (tiros_n != tiros_esperados[volta] ||
          inimigos_vivos() != vivos_esperados[volta])
        rei_ok = 0;
    }
    conferir(rei_ok, "rei sem vaga atira, com vaga chama virus");
  }

  /* rodada 2026-12-29 14:04: a espada teleporta pra frente
     e golpeia 34 quadros depois; com a frente ocupada ou
     em buraco ela nao teleportava, mas entrava em estado
     de golpe mesmo assim (espada levantada longe, golpe
     no ar, turno perdido). Bloqueada, espera e tenta o
     teleporte de novo; frente livre segue igual */
  {
    int espada_ok = 1;
    Entrada vazio = {0};
    /* volta: 0 frente ocupada que libera, 1 frente livre,
       2 frente em buraco */
    for (int volta = 0; volta < 3; volta++) {
      luta_limpa(1); etapa = 1; spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(itens, 0, sizeof itens);
      memset(minas, 0, sizeof minas);
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
        paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
      }
      if (volta == 2) paineis[2][1] = P_BURACO;
      j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
      j_hp = 500; j_hp_max = 1000;
      j_invuln = 0; escudo_timer = 0; reflexo_timer = 0;
      barreira_hp = 0; aliado_tipo = 0; aliado_timer = 0;
      por_inimigo(0, E_ESPADA, 5, volta == 1 ? 1 : 0, 100000);
      inimigos[0].timer = 1;
      if (volta == 0) {
        por_inimigo(1, E_CAPACETE, 2, 1, 100000);
        inimigos[1].timer = 100000;
      }
      quadro++; atualizar_luta(vazio);
      if (volta == 1) {
        if (inimigos[0].col != 2 || inimigos[0].lin != 1 ||
            inimigos[0].estado != 1)
          espada_ok = 0;
      } else if (inimigos[0].estado != 0 ||
                 inimigos[0].col != 5 ||
                 inimigos[0].lin != 0)
        espada_ok = 0;
      if (volta == 0) inimigos[1].ativo = 0; /* frente livre */
      for (int q = 0; q < 68; q++) {
        quadro++; atualizar_luta(vazio);
      }
      if (volta < 2 && j_hp != 470) espada_ok = 0;
      if (volta == 2 && j_hp != 500) espada_ok = 0;
    }
    conferir(espada_ok,
             "espada bloqueada espera e tenta de novo");
  }

  /* rodada 2026-12-29 15:04: VENTO CORTE resolve do mais
     a frente pro mais atras; em ordem de slot, dois
     inimigos em fila na linha (3 e 4) andavam ou nao
     conforme o slot de cada um (o de tras batia no da
     frente ainda nao empurrado, ou morto so depois) */
  {
    int vento_fila_ok = 1;
    /* volta: 0 tras no slot menor, 1 slots trocados,
       2 frente morre no vento, 3 fim na coluna 5,
       4 buraco no fim da fila */
    const int col0[5] = {3, 4, 3, 4, 3};
    const int col1[5] = {4, 3, 4, 5, 4};
    const int fim0[5] = {4, 5, 4, 4, 3};
    const int fim1[5] = {5, 4, -1, 5, 4};
    for (int volta = 0; volta < 5; volta++) {
      luta_limpa(1); etapa = 1; abatidos_v = 0;
      spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(itens, 0, sizeof itens);
      memset(minas, 0, sizeof minas);
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
        paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
      }
      if (volta == 4) paineis[5][1] = P_BURACO;
      j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
      aliado_tipo = 0; aliado_timer = 0;
      area_extra = 0; area_timer = 0;
      por_inimigo(0, E_CANHAO, col0[volta], 1, 100000);
      por_inimigo(1, E_CANHAO, col1[volta], 1,
                  volta == 2 ? 60 : 100000);
      usar_chip(32); /* VENTO CORTE */
      if (inimigos[0].col != fim0[volta] ||
          inimigos[0].hp != 99940)
        vento_fila_ok = 0;
      if (volta == 2) {
        if (inimigos[1].ativo) vento_fila_ok = 0;
      } else if (inimigos[1].col != fim1[volta] ||
                 inimigos[1].hp != 99940)
        vento_fila_ok = 0;
    }
    conferir(vento_fila_ok,
             "vento empurra a fila sem depender do slot");
  }

  /* rodada 2026-12-29 16:04: FURACAO resolve do mais a
     frente (menor coluna) pro mais atras; em ordem de slot,
     dois inimigos na mesma linha (4 e 5) trocavam de ordem
     relativa conforme o slot de cada um (o de tras pegava o
     painel da frente), e com o da frente morrendo no
     furacao o de tras parava uma coluna antes do painel
     liberado */
  {
    int furacao_fila_ok = 1;
    /* volta: 0 tras no slot menor, 1 slots trocados,
       2 frente morre no furacao, 3 buraco na frente,
       4 invadido na coluna 2 */
    const int col0[5] = {5, 4, 5, 5, 2};
    const int col1[5] = {4, 5, 3, 4, -1};
    const int fim0[5] = {4, 3, 3, 5, 3};
    const int fim1[5] = {3, 4, -1, 4, -1};
    for (int volta = 0; volta < 5; volta++) {
      luta_limpa(1); etapa = 1; abatidos_v = 0;
      spawn_timer = 100000;
      memset(inimigos, 0, sizeof inimigos);
      memset(tiros, 0, sizeof tiros);
      memset(itens, 0, sizeof itens);
      memset(minas, 0, sizeof minas);
      for (int c = 0; c < 6; c++) for (int l = 0; l < 3; l++) {
        paineis[c][l] = P_NORMAL; painel_timer[c][l] = 0;
      }
      if (volta == 3) paineis[3][1] = P_BURACO;
      j_col = 1; j_lin = 1; j_x = centro_x(1); j_y = centro_y(1);
      aliado_tipo = 0; aliado_timer = 0;
      area_extra = 0; area_timer = 0;
      por_inimigo(0, E_CANHAO, col0[volta], volta == 4 ? 0 : 1,
                  100000);
      if (col1[volta] >= 0)
        por_inimigo(1, E_CANHAO, col1[volta], 1,
                    volta == 2 ? 80 : 100000);
      usar_chip(33); /* FURACAO */
      if (inimigos[0].col != fim0[volta] ||
          inimigos[0].hp != 99920)
        furacao_fila_ok = 0;
      if (volta == 2) {
        if (inimigos[1].ativo) furacao_fila_ok = 0;
      } else if (col1[volta] >= 0 &&
                 (inimigos[1].col != fim1[volta] ||
                  inimigos[1].hp != 99920))
        furacao_fila_ok = 0;
    }
    conferir(furacao_fila_ok,
             "furacao puxa a fila sem depender do slot");
  }

  /* rodada 2026-12-31 23:04: glifo do "=" da tela de ajuda
     (antes saia em branco entre FASE e BONUS) */
  {
    int pixels = 0;
    memset(fb, 0, sizeof fb);
    texto(10, 10, 1, COR(255, 255, 255), "=");
    for (int i = 0; i < FB_W * FB_H; i++) if (fb[i]) pixels++;
    conferir(pixels == 6, "glifo = desenhado (ajuda sem dano)");
  }

  /* rodada 2027-01-01 00:04: larguras de texto nas telas.
     Cartao Custom tem 52px (nome quebrado no espaco ou no "+",
     ex. RECUPERA+ vazava com 53px); descricao da loja cabe no
     painel de 144px; faixa de cenario em esc 3 cabe nos 400px. */
  {
    int ok = 1;
    for (int i = 0; i < TOTAL_CHIPS; i++) {
      char nome[24]; snprintf(nome, sizeof nome, "%s", CHIPS[i].nome);
      char *corte = strchr(nome, ' ');
      if (!corte && largura_texto(nome, 1) > 50) corte = strchr(nome, '+');
      if (corte) {
        char *resto = corte + (corte[0] == ' ' ? 1 : 0);
        *corte = 0;
        if (largura_texto(nome, 1) > 50) ok = 0;
        if (largura_texto(resto, 1) > 50) ok = 0;
      } else if (largura_texto(nome, 1) > 50) ok = 0;
      char desc[64]; snprintf(desc, sizeof desc, "%s", CHIPS[i].desc);
      char *nl = strchr(desc, '\n');
      if (nl) *nl = 0;
      if (largura_texto(desc, 1) > 140) ok = 0;
      if (nl && largura_texto(nl + 1, 1) > 140) ok = 0;
    }
    for (int i = 0; i < TOTAL_FASES; i++)
      if (largura_texto(CENARIOS[i].nome, 3) > FB_W) ok = 0;
    conferir(ok, "textos cabem: cartao Custom, descricao loja, faixa");
  }

  /* rodada 2027-01-01 01:04: teto da pontuacao. Moedas/recorde
     ja paravam em VALOR_MAX_SAVE, mas os pontos em memoria nao:
     farm no infinito passava do que o save guarda, invadia o
     icone das moedas no HUD com 9 digitos e podia estourar o int.
     Vale pros dois ganhos (abate e bonus de fase) e pra entrada
     da partida (Continuar). */
  {
    int ok = 1;
    base_borda();
    pontuacao = VALOR_MAX_SAVE - 50;
    por_inimigo(0, E_FANTASMA, 4, 1, 10);
    dano_inimigo(0, 999, 1);
    if (pontuacao != VALOR_MAX_SAVE) ok = 0;
    base_borda();
    etapa = 1; abatidos_v = cota_virus;
    memset(inimigos, 0, sizeof inimigos);
    pontuacao = VALOR_MAX_SAVE - 10;
    Entrada vazia = {0};
    atualizar_luta(vazia);
    if (pontuacao != VALOR_MAX_SAVE) ok = 0;
    pers_sel = 0; modo_infinito = 1;
    iniciar_partida(1, VALOR_MAX_SAVE + 5000, 0);
    if (pontuacao != VALOR_MAX_SAVE) ok = 0;
    modo_infinito = 0;
    conferir(ok, "pontuacao para no teto do save (abate, bonus, entrada)");
  }

  /* rodada 2027-01-01 03:04: numero flutuante e aviso mostram
     o ganho real, nao o nominal cortado pelo teto (HP cheio
     exibia "+80" sem curar; carteira cheia prometia moedas) */
  {
    int ok = 1;
    base_borda();
    j_hp = 970; j_hp_max = 1000;
    memset(numeros, 0, sizeof numeros);
    usar_chip(4); /* RECUPERA 80, so cabem 30 */
    if (j_hp != 1000 || strcmp(aviso, "+30 HP")) ok = 0;
    int viu30 = 0, viu80 = 0;
    for (int i = 0; i < 24; i++) if (numeros[i].ativo) {
      if (numeros[i].valor == 30) viu30 = 1;
      if (numeros[i].valor == 80) viu80 = 1;
    }
    if (!viu30 || viu80) ok = 0;
    memset(numeros, 0, sizeof numeros);
    usar_chip(19); /* HP cheio: +0, sem numero de cura */
    if (strcmp(aviso, "+0 HP E REGENERAÇÃO")) ok = 0;
    for (int i = 0; i < 24; i++)
      if (numeros[i].ativo) ok = 0;
    moedas = VALOR_MAX_SAVE - 10;
    memset(numeros, 0, sizeof numeros);
    ganhar_moedas(50, 100, 100); /* so entram 10 */
    viu30 = 0;
    for (int i = 0; i < 24; i++) if (numeros[i].ativo) {
      if (numeros[i].valor == 10) viu30 = 1;
      if (numeros[i].valor == 50) ok = 0;
    }
    if (!viu30 || moedas != VALOR_MAX_SAVE) ok = 0;
    memset(numeros, 0, sizeof numeros);
    ganhar_moedas(50, 100, 100); /* carteira cheia: nada entra */
    for (int i = 0; i < 24; i++)
      if (numeros[i].ativo) ok = 0;
    conferir(ok, "cura/moedas mostram o ganho real no teto");
  }

  /* rodada 2027-01-01 04:04: especiais do Piu e do Batuta.
     Piu: as 3 notas iam todas no mais fraco (se ele caia na
     primeira, as outras perdiam o alvo e ignoravam o campo);
     agora uma em cada, repetindo so com menos de 3 vivos.
     Batuta: a onda rachava so os paineis da frente, mas o
     dano pegava tambem quem estava atras dele na linha. */
  {
    int ok = 1;
    base_borda();
    jogador = 3; especial_medidor = 100;
    por_inimigo(0, E_CANHAO, 4, 0, 30);
    por_inimigo(1, E_CANHAO, 4, 1, 200);
    por_inimigo(2, E_CANHAO, 5, 2, 300);
    usar_especial();
    int alvos[3] = {-1, -1, -1}, n = 0;
    for (int k = 0; k < 32; k++)
      if (tiros[k].ativo && tiros[k].dono == 0 && n < 3)
        alvos[n++] = tiros[k].alvo;
    if (n != 3 || alvos[0] != 0 || alvos[1] != 1 || alvos[2] != 2)
      ok = 0;
    base_borda();
    jogador = 3; especial_medidor = 100;
    por_inimigo(0, E_CANHAO, 4, 1, 500);
    usar_especial(); /* um so: as 3 notas nele mesmo */
    n = 0;
    for (int k = 0; k < 32; k++)
      if (tiros[k].ativo && tiros[k].dono == 0) {
        n++; if (tiros[k].alvo != 0) ok = 0;
      }
    if (n != 3) ok = 0;
    base_borda();
    jogador = 1; especial_medidor = 100;
    por_inimigo(0, E_CANHAO, 0, 1, 500); /* atras do Batuta */
    por_inimigo(1, E_CANHAO, 4, 1, 500); /* na frente, mesma linha */
    usar_especial();
    if (inimigos[0].hp != 500 || inimigos[1].hp != 370) ok = 0;
    conferir(ok, "especial Piu espalha notas, Batuta so pra frente");
  }

  /* rodada 2027-01-01 05:04: o ganho real da rodada 03:04
     valia pro numero flutuante, mas o aviso do IMA, o bonus
     anunciado na loja e o contador "(+N NA PARTIDA)" da tela
     final ainda somavam o nominal cortado pelo teto */
  {
    int ok = 1;
    base_borda();
    moedas = VALOR_MAX_SAVE - 10;
    moedas_ganhas_partida = 0;
    por_inimigo(0, E_CANHAO, 4, 1, 500);
    usar_chip(47); /* IMA: nominal 50, so cabem 10 */
    if (moedas != VALOR_MAX_SAVE || moedas_ganhas_partida != 10 ||
        strcmp(aviso, "+10 MOEDAS DE DADOS!")) ok = 0;
    base_borda();
    fase = 1; etapa = 1; abatidos_v = cota_virus;
    dano_na_fase = 1; /* bonus nominal 40 */
    moedas = VALOR_MAX_SAVE - 10;
    moedas_ganhas_partida = 0;
    Entrada vazia = {0};
    atualizar_luta(vazia); /* fecha a fase e cai na loja */
    if (moedas != VALOR_MAX_SAVE || moedas_ganhas_partida != 10 ||
        ultimo_bonus != 10 || !strstr(loja_msg, "BÔNUS +10 MOEDAS"))
      ok = 0;
    conferir(ok, "ima, bonus e contador mostram moedas que entraram");
  }

  /* rodada 2027-01-01 06:04: fechar pelo HOME no meio da
     fase (pausa/Custom/loja da pausa) perdia as moedas
     ganhas na fase e um recorde novo, porque salvar() so
     rodava ao morrer, desistir, comprar ou fechar a fase.
     motor_encerrar() guarda sem mexer no checkpoint do
     Continuar, e antes do motor_iniciar nao grava nada. */
  {
    int ok = 1;
    base_borda();
    estado = T_PAUSA;
    moedas = 4321; pontuacao = 9876; recorde = 100;
    fase_liberada = 2;
    cont_pers = 1; cont_fase = 2; cont_pontos = 500; cont_hp = 300;
    motor_encerrar();
    moedas = 0; recorde = 0;
    cont_pers = -1; cont_fase = 0; cont_pontos = 0; cont_hp = 0;
    carregar();
    if (moedas != 4321 || recorde != 9876 || cont_pers != 1 ||
        cont_fase != 2 || cont_pontos != 500 || cont_hp != 300)
      ok = 0;
    /* HOME no logo (motor ainda nao ligou): nao apaga o save */
    motor_ligado = 0; moedas = 1; recorde = 1;
    motor_encerrar();
    moedas = 0; recorde = 0; carregar();
    if (moedas != 4321 || recorde != 9876) ok = 0;
    motor_ligado = 1;
    conferir(ok, "fechar pelo HOME guarda moedas/recorde da fase");
  }

  /* rodada 2027-01-01 08:04: fragmento com HP cheio era
     gasto avisando "+0 HP" (sem efeito nenhum); agora fica
     no painel. E voltar da selecao/ajuda pro titulo desenhava
     a tela errada por um quadro (luta/ajuda) antes do titulo. */
  {
    int ok = 1;
    base_borda();
    j_hp = j_hp_max = 1000;
    itens[0].ativo = 1; itens[0].col = j_col; itens[0].lin = j_lin;
    itens[0].chip = -1;
    coletar_itens_no_painel();
    if (!itens[0].ativo || j_hp != 1000 ||
        strcmp(aviso, "HP CHEIO! FRAGMENTO FICA AÍ")) ok = 0;
    j_hp = 990; /* tomou dano: agora coleta, ganho real +10 */
    coletar_itens_no_painel();
    if (itens[0].ativo || j_hp != 1000 ||
        strcmp(aviso, "FRAGMENTO +10 HP")) ok = 0;
    static uint32_t fb_copia[FB_W * FB_H];
    Entrada voltar = {0}; voltar.select = 1;
    estado = T_SELECAO; memset(&ant, 0, sizeof ant);
    motor_frame(voltar);
    memcpy(fb_copia, fb, sizeof fb_copia);
    desenhar_titulo(); /* mesmo quadro: tem que ser identico */
    if (estado != T_TITULO || memcmp(fb_copia, fb, sizeof fb_copia))
      ok = 0;
    estado = T_AJUDA; memset(&ant, 0, sizeof ant);
    motor_frame(voltar);
    memcpy(fb_copia, fb, sizeof fb_copia);
    desenhar_titulo();
    if (estado != T_TITULO || memcmp(fb_copia, fb, sizeof fb_copia))
      ok = 0;
    conferir(ok, "fragmento espera HP e voltar nao pisca tela errada");
  }

  /* rodada 2027-01-01 09:04: rachado so quebrava quando o
     jogador saia; inimigo saindo (passo ou teleporte de
     reposicao) deixava o painel rachado pra sempre, e
     QUEBRA/onda do Batuta rachavam o alvo sem efeito.
     Ficar no mesmo painel nao quebra. */
  {
    int ok = 1;
    base_borda();
    por_inimigo(0, E_CANHAO, 4, 1, 1000);
    paineis[4][1] = P_RACHADO;
    mover_inimigo(&inimigos[0], 5, 1);
    if (paineis[4][1] != P_BURACO || painel_timer[4][1] != 0)
      ok = 0;
    base_borda();
    por_inimigo(0, E_ESPADA, 4, 1, 1000);
    paineis[4][1] = P_RACHADO;
    for (int c = 3; c < 6; c++) for (int l = 0; l < 3; l++)
      if (!(c == 5 && l == 1) && !(c == 4 && l == 1))
        paineis[c][l] = P_BURACO;
    reposicionar_inimigo(&inimigos[0], 3, 5);
    if (inimigos[0].col != 5 || paineis[4][1] != P_BURACO) ok = 0;
    base_borda();
    por_inimigo(0, E_CANHAO, 4, 1, 1000);
    paineis[4][1] = P_RACHADO;
    mover_inimigo(&inimigos[0], 4, 1);
    if (paineis[4][1] != P_RACHADO) ok = 0;
    conferir(ok, "rachado quebra quando inimigo sai do painel");
  }

  /* rodada 2027-01-01 10:04: MINA OCULTA com o campo cheio
     (6 minas) avisava "MINA PLANTADA!" sem plantar nada: o
     chip saia da fila e nenhuma mina nascia (alcancavel com
     RELOGIO PARADO + Custom seguinte, ou minas que
     atravessaram de fase). Agora a nova substitui a mais
     velha; com vaga, planta no slot livre sem mexer em
     ninguem. */
  {
    int ok = 1;
    const int pos[6][2] = {{3,0},{3,2},{4,0},{4,2},{5,0},{5,2}};
    base_borda();
    por_inimigo(0, E_CANHAO, 4, 1, 1000);
    for (int k = 0; k < 6; k++) {
      minas[k].ativo = 1; minas[k].col = pos[k][0];
      minas[k].lin = pos[k][1]; minas[k].timer = 420 - k * 10;
      minas[k].dano = 90; minas[k].ordem = (unsigned)(k + 1);
    }
    mina_ordem = 6;
    usar_chip(18);
    int ativas = 0, nova = -1, velha = 0;
    for (int k = 0; k < 6; k++) if (minas[k].ativo) {
      ativas++;
      if (minas[k].col == 4 && minas[k].lin == 1) nova = k;
      if (minas[k].col == 3 && minas[k].lin == 0) velha = 1;
    }
    if (ativas != 6 || nova < 0 || velha ||
        minas[nova].timer != 420 || minas[nova].dano != 90 ||
        strcmp(aviso, "MINA PLANTADA!")) ok = 0;
    for (int k = 1; k < 6; k++) {
      int achou = 0;
      for (int m = 0; m < 6; m++)
        if (minas[m].ativo && minas[m].col == pos[k][0] &&
            minas[m].lin == pos[k][1]) achou = 1;
      if (!achou) ok = 0;
    }
    base_borda();
    por_inimigo(0, E_CANHAO, 4, 1, 1000);
    minas[0].ativo = 1; minas[0].col = 3; minas[0].lin = 0;
    minas[0].timer = 300; minas[0].dano = 90; minas[0].ordem = 1;
    mina_ordem = 1;
    usar_chip(18);
    ativas = 0; nova = -1;
    for (int k = 0; k < 6; k++) if (minas[k].ativo) {
      ativas++;
      if (minas[k].col == 4 && minas[k].lin == 1) nova = k;
    }
    if (ativas != 2 || nova < 0 || minas[0].timer != 300 ||
        minas[0].col != 3 || minas[0].lin != 0) ok = 0;
    conferir(ok, "mina com campo cheio substitui a mais velha");
  }

  /* rodada 2027-01-01 11:04: ESPELHO + BARREIRA: o espelho
     devolvia o dano inteiro mesmo com a barreira absorvendo
     tudo (HP intacto) e tambem a parte segurada na barreira
     parcial. Agora devolve so o que passa da barreira; sem
     barreira, inteiro; fechando a cota na devolucao,
     barreira/HP nao gastam. */
  {
    int ok = 1;
    base_borda(); por_inimigo(0, E_CANHAO, 4, 1, 1000);
    reflexo_timer = 480; barreira_hp = 120;
    dano_jogador(30);
    if (inimigos[0].hp != 1000 || j_hp != 500 ||
        barreira_hp != 90) ok = 0;
    base_borda(); por_inimigo(0, E_CANHAO, 4, 1, 1000);
    reflexo_timer = 480; barreira_hp = 10;
    dano_jogador(30);
    if (inimigos[0].hp != 980 || j_hp != 480 ||
        barreira_hp != 0) ok = 0;
    base_borda(); por_inimigo(0, E_CANHAO, 4, 1, 1000);
    reflexo_timer = 480; barreira_hp = 0;
    dano_jogador(30);
    if (inimigos[0].hp != 970 || j_hp != 470) ok = 0;
    base_borda(); por_inimigo(0, E_CANHAO, 4, 1, 1000);
    reflexo_timer = 480; barreira_hp = 10;
    inimigos[0].hp = 15; abatidos_v = cota_virus - 1;
    dano_jogador(30);
    if (inimigos[0].ativo || j_hp != 500 ||
        barreira_hp != 10) ok = 0;
    conferir(ok, "espelho devolve so o dano que passa da barreira");
  }

  /* rodada 2027-01-01 12:04: BOMBA/BOMBA GRANDE da coluna
     da frente (area dupla) na linha de cima saiam pela
     direita ainda no alto do arco e sumiam sem explodir em
     cruz. Agora sair pelo lado explode na coluna da borda;
     o pouso normal recuado nao muda. */
  {
    int ok = 1;
    Entrada vazio_bomba = {0};
    for (int caso = 0; caso < 3; caso++) {
      base_borda();
      if (caso < 2) {
        area_extra = 2; area_timer = 600;
        j_col = 4; j_lin = 0; j_x = centro_x(4); j_y = centro_y(0);
        por_inimigo(0, E_CANHAO, 5, 1, 1000);
      } else {
        por_inimigo(0, E_CANHAO, 4, 0, 1000);
      }
      inimigos[0].timer = 100000;
      usar_chip(caso == 1 ? 17 : 3);
      for (int q = 0; q < 200; q++) {
        motor_frame(vazio_bomba);
        int algum = 0;
        for (int i = 0; i < 32; i++) if (tiros[i].ativo) algum = 1;
        if (!algum) break;
      }
      int esperado = caso == 1 ? 900 : 940;
      if (inimigos[0].hp != esperado) ok = 0;
    }
    conferir(ok, "bomba da frente na linha de cima explode na borda");
  }

  /* rodada 2027-01-01 13:04: com AREA DUPLA o jogador
     avanca pra coluna 4 e o inimigo de tiro que ficou na 3
     (canhao, aranha, bomba, capacete) atirava pra esquerda,
     pra longe dele, e nunca acertava. Agora o tiro de
     inimigo atras vai pra direita; na frente, esquerda de
     sempre (controle). */
  {
    int ok = 1;
    Entrada vazio_tiro = {0};
    const int tipos[4] = {E_CANHAO, E_ARANHA, E_BOMBA, E_CAPACETE};
    const int esperado[4] = {480, 490, 474, 478};
    for (int caso = 0; caso < 5; caso++) {
      base_borda();
      area_extra = 2; area_timer = 600;
      j_col = caso < 4 ? 4 : 1; j_lin = 1;
      j_x = centro_x(j_col); j_y = centro_y(1);
      por_inimigo(0, caso < 4 ? tipos[caso] : E_CANHAO,
                  caso < 4 ? 3 : 5, 1, 1000);
      inimigos[0].timer = 1;
      if (caso == 3) inimigos[0].estado = 1; /* capacete aberto */
      for (int q = 0; q < 80; q++) motor_frame(vazio_tiro);
      if (j_hp != (caso < 4 ? esperado[caso] : 480)) ok = 0;
      if (caso == 1 && j_lento <= 0) ok = 0;
    }
    conferir(ok, "tiro de inimigo atras do jogador vai pra direita");
  }

  /* rodada 2027-01-01 14:04: congelar o capacete FECHADO
     so ajudava ele (dano bloqueado e timer de abrir pausado,
     invulneravel por mais tempo). Agora o efeito bloqueado
     nao pega no fechado -- chips de gelo, especial do
     Nuscas e ESTACA --, aberto congela normal e os outros
     inimigos tambem (controles). */
  {
    int ok = 1;
    Entrada vazio_gelo = {0};
    const int chips_gelo[5] = {7, 21, 26, 37, 44};
    for (int k = 0; k < 5; k++) {
      base_borda();
      por_inimigo(0, E_CAPACETE, 4, 1, 1000);
      inimigos[0].timer = 10; /* fechado (estado 0) */
      por_inimigo(1, E_CANHAO, 5, 1, 1000);
      inimigos[1].timer = 100000;
      usar_chip(chips_gelo[k]);
      if (inimigos[0].congela != 0 || inimigos[0].hp != 1000 ||
          inimigos[1].congela <= 0) ok = 0;
    }
    /* fechado abre no tempo normal depois da NEVASCA */
    base_borda();
    por_inimigo(0, E_CAPACETE, 4, 1, 1000);
    inimigos[0].timer = 10;
    usar_chip(26);
    for (int q = 0; q < 30; q++) motor_frame(vazio_gelo);
    if (inimigos[0].estado != 1) ok = 0;
    /* aberto congela e leva o dano (controle) */
    base_borda();
    por_inimigo(0, E_CAPACETE, 4, 1, 1000);
    inimigos[0].estado = 1;
    usar_chip(26);
    if (inimigos[0].congela != 230 || inimigos[0].hp != 930) ok = 0;
    /* especial do Nuscas no fechado */
    base_borda();
    jogador = 2; especial_medidor = 100;
    por_inimigo(0, E_CAPACETE, 4, 1, 1000);
    usar_especial();
    if (inimigos[0].congela != 0 || inimigos[0].hp != 1000) ok = 0;
    /* ESTACA DE GELO (tiro) no fechado da linha */
    base_borda();
    por_inimigo(0, E_CAPACETE, 4, 1, 1000);
    inimigos[0].timer = 100000;
    usar_chip(25);
    for (int q = 0; q < 60; q++) motor_frame(vazio_gelo);
    if (inimigos[0].congela != 0 || inimigos[0].hp != 1000) ok = 0;
    conferir(ok, "gelo nao congela capacete fechado, aberto sim");
  }

  /* rodada 2027-01-01 15:04: a NUVEM TOXICA envenenava a
     SOMBRA e o capacete FECHADO e o tick do veneno ignorava
     as duas defesas, embora o dano direto do mesmo chip
     respeite (sombra so cai pra espada/garra; so QUEBRA
     TOTAL anuncia ignorar capacete). Agora veneno bloqueado
     nao pega; envenenado aberto que fecha nao leva tick
     enquanto fechado e volta a levar ao abrir; canhao
     envenena normal (controle). */
  {
    int ok = 1;
    Entrada vazio_veneno = {0};
    const int bloqueados[2] = {E_SOMBRA, E_CAPACETE};
    for (int k = 0; k < 2; k++) {
      base_borda();
      por_inimigo(0, bloqueados[k], 4, 1, 1000);
      inimigos[0].timer = 100000; /* fechado (estado 0) */
      usar_chip(34);
      if (inimigos[0].veneno != 0 || inimigos[0].hp != 1000)
        ok = 0;
      for (int q = 0; q < 400; q++) motor_frame(vazio_veneno);
      if (inimigos[0].hp != 1000) ok = 0;
    }
    /* controle: canhao leva direto 30 + tick 8 */
    base_borda();
    por_inimigo(0, E_CANHAO, 4, 1, 1000);
    inimigos[0].timer = 100000;
    usar_chip(34);
    for (int q = 0; q < 50; q++) motor_frame(vazio_veneno);
    if (inimigos[0].veneno <= 0 || inimigos[0].hp != 962) ok = 0;
    /* aberto envenena; fechando, tick nao passa; abrindo, volta */
    base_borda();
    por_inimigo(0, E_CAPACETE, 4, 1, 1000);
    inimigos[0].timer = 100000; inimigos[0].estado = 1;
    usar_chip(34);
    if (inimigos[0].veneno != 360 || inimigos[0].hp != 970) ok = 0;
    inimigos[0].estado = 0;
    for (int q = 0; q < 100; q++) motor_frame(vazio_veneno);
    if (inimigos[0].hp != 970) ok = 0;
    inimigos[0].estado = 1;
    for (int q = 0; q < 50; q++) motor_frame(vazio_veneno);
    if (inimigos[0].hp >= 970) ok = 0;
    conferir(ok, "veneno nao pega em sombra/capacete fechado");
  }

  /* rodada 2027-01-01 16:04: os chips de gelo a distancia
     congelavam a SOMBRA mesmo com o dano bloqueado (sombra
     so cai pra espada/garra; veneno ja corrigido igual).
     Agora gelo nao pega na sombra -- chips, especial do
     Nuscas e ESTACA --, o timer dela corre normal e canhao
     e capacete aberto congelam normal (controles). */
  {
    int ok = 1;
    Entrada vazio_gelo_sombra = {0};
    const int chips_gelo_sombra[5] = {7, 21, 26, 37, 44};
    for (int k = 0; k < 5; k++) {
      base_borda();
      por_inimigo(0, E_SOMBRA, 4, 1, 1000);
      inimigos[0].timer = 100000;
      por_inimigo(1, E_CANHAO, 5, 1, 1000);
      inimigos[1].timer = 100000;
      usar_chip(chips_gelo_sombra[k]);
      if (inimigos[0].congela != 0 || inimigos[0].hp != 1000 ||
          inimigos[1].congela <= 0) ok = 0;
    }
    /* timer da sombra corre normal depois da NEVASCA */
    base_borda();
    por_inimigo(0, E_SOMBRA, 4, 1, 1000);
    inimigos[0].timer = 10;
    usar_chip(26);
    for (int q = 0; q < 30; q++) motor_frame(vazio_gelo_sombra);
    if (inimigos[0].timer == 10) ok = 0;
    /* especial do Nuscas na sombra */
    base_borda();
    jogador = 2; especial_medidor = 100;
    por_inimigo(0, E_SOMBRA, 4, 1, 1000);
    usar_especial();
    if (inimigos[0].congela != 0 || inimigos[0].hp != 1000) ok = 0;
    /* ESTACA DE GELO (tiro) na sombra da linha */
    base_borda();
    por_inimigo(0, E_SOMBRA, 4, 1, 1000);
    inimigos[0].timer = 100000;
    usar_chip(25);
    for (int q = 0; q < 60; q++) motor_frame(vazio_gelo_sombra);
    if (inimigos[0].congela != 0 || inimigos[0].hp != 1000) ok = 0;
    /* controle: capacete aberto congela e leva o dano */
    base_borda();
    por_inimigo(0, E_CAPACETE, 4, 1, 1000);
    inimigos[0].estado = 1;
    usar_chip(26);
    if (inimigos[0].congela != 230 || inimigos[0].hp != 930) ok = 0;
    conferir(ok, "gelo nao congela a sombra, outros sim");
  }

  /* rodada 2027-01-01 17:04: VENTO CORTE e FURACAO sao a
     distancia: o dano era bloqueado na SOMBRA e no capacete
     FECHADO, mas o empurrao/puxao acontecia mesmo assim.
     Agora quem bloqueou nao se move; canhao e capacete
     aberto movem e levam o dano (controles). */
  {
    int ok = 1;
    base_borda();
    por_inimigo(0, E_SOMBRA, 3, 1, 1000);
    usar_chip(32);
    if (inimigos[0].col != 3 || inimigos[0].hp != 1000) ok = 0;
    base_borda();
    por_inimigo(0, E_CAPACETE, 3, 1, 1000); /* estado 0: fechado */
    usar_chip(32);
    if (inimigos[0].col != 3 || inimigos[0].hp != 1000) ok = 0;
    base_borda();
    por_inimigo(0, E_CANHAO, 3, 1, 1000);
    usar_chip(32);
    if (inimigos[0].col != 4 || inimigos[0].hp != 940) ok = 0;
    base_borda();
    por_inimigo(0, E_SOMBRA, 5, 1, 1000);
    usar_chip(33);
    if (inimigos[0].col != 5 || inimigos[0].hp != 1000) ok = 0;
    base_borda();
    por_inimigo(0, E_CAPACETE, 5, 1, 1000);
    usar_chip(33);
    if (inimigos[0].col != 5 || inimigos[0].hp != 1000) ok = 0;
    base_borda();
    por_inimigo(0, E_CAPACETE, 5, 1, 1000);
    inimigos[0].estado = 1; /* aberto */
    usar_chip(33);
    if (inimigos[0].col >= 5 || inimigos[0].hp != 920) ok = 0;
    conferir(ok, "vento/furacao nao movem quem bloqueou o dano");
  }

  /* rodada 2027-01-01 18:04: especial do Mushi arremessava
     o capacete FECHADO pra frente do jogador mesmo com o
     dano bloqueado. Agora quem bloqueou nao se move;
     capacete aberto, sombra (corpo a corpo) e canhao
     arremessam e levam os 150 (controles). */
  {
    int ok = 1;
    base_borda(); jogador = 4; especial_medidor = 100;
    por_inimigo(0, E_CAPACETE, 4, 1, 1000); /* fechado */
    usar_especial();
    if (inimigos[0].col != 4 || inimigos[0].hp != 1000) ok = 0;
    base_borda(); jogador = 4; especial_medidor = 100;
    por_inimigo(0, E_CAPACETE, 4, 1, 1000);
    inimigos[0].estado = 1; /* aberto */
    usar_especial();
    if (inimigos[0].col != 2 || inimigos[0].hp != 850) ok = 0;
    base_borda(); jogador = 4; especial_medidor = 100;
    por_inimigo(0, E_SOMBRA, 4, 1, 1000);
    usar_especial();
    if (inimigos[0].col != 2 || inimigos[0].hp != 850) ok = 0;
    base_borda(); jogador = 4; especial_medidor = 100;
    por_inimigo(0, E_CANHAO, 4, 1, 1000);
    usar_especial();
    if (inimigos[0].col != 2 || inimigos[0].hp != 850) ok = 0;
    conferir(ok, "mushi nao arremessa quem bloqueou o dano");
  }

  /* rodada 2027-01-01 19:04: a Tela de Chips nao tinha
     volta -- abrir sem querer obrigava a confirmar e trocar
     a fila que ja tinha, sem aviso. Agora B/SELECT volta
     mantendo fila e barra, o X reabre a mesma mao guardada
     (sem sortear de novo), voltar vence A/START simultaneo
     e confirmar continua trocando a fila (controle). */
  {
    int ok = 1;
    Entrada a_c = {0}, b_c = {0}, x_c = {0}, ba_c = {0};
    Entrada dir_c = {0}, vazio_c = {0};
    a_c.a = 1; b_c.b = 1; x_c.x = 1; ba_c.b = 1; ba_c.a = 1;
    dir_c.dir = 1;
    base_borda(); fila_n = 2; custom_medidor = 720;
    memset(&ant, 0, sizeof ant);
    motor_frame(x_c); motor_frame(vazio_c);
    int mao_guardada[5];
    for (int i = 0; i < 5; i++) mao_guardada[i] = mao_chip[i];
    motor_frame(a_c); motor_frame(vazio_c); /* marca o 1o */
    motor_frame(dir_c); motor_frame(vazio_c); /* cursor 1 */
    motor_frame(b_c); motor_frame(vazio_c); /* volta */
    if (estado != T_LUTA || fila_n != 2 || fila_chips[0] != 4 ||
        fila_chips[1] != 1 || custom_medidor != 720) ok = 0;
    motor_frame(x_c); motor_frame(vazio_c); /* reabre igual */
    if (estado != T_CUSTOM || !mao_sel[0] || mao_cursor != 1)
      ok = 0;
    for (int i = 0; i < 5; i++)
      if (mao_chip[i] != mao_guardada[i]) ok = 0;
    memset(&ant, 0, sizeof ant);
    motor_frame(ba_c); motor_frame(vazio_c); /* voltar vence */
    if (estado != T_LUTA || !mao_sel[0] || fila_n != 2) ok = 0;
    base_borda(); fila_n = 2;
    mao_chip[0] = 5; mao_sel[0] = 1;
    mao_sel[1] = mao_sel[2] = mao_sel[3] = mao_sel[4] = 0;
    estado = T_CUSTOM; confirmar_custom(); /* controle */
    if (estado != T_LUTA || fila_n != 1 || fila_chips[0] != 5 ||
        custom_medidor != 0) ok = 0;
    custom_medidor = 720; memset(&ant, 0, sizeof ant);
    motor_frame(x_c); motor_frame(vazio_c); /* mao nova */
    if (estado != T_CUSTOM || mao_sel[0] || mao_cursor != 0)
      ok = 0;
    conferir(ok, "custom volta com B e reabre a mesma mao");
  }

  /* rodada 2027-01-01 20:04: o FANTASMA ALIADO era o unico
     chip de dano em todos com a flag de lamina, entao o dano
     inicial acertava a SOMBRA a distancia (ele atira por
     voce; os tiros guiados dele respeitam a defesa).
     Sombra e capacete fechado intactos, fantasma normal
     leva os 60, aliado invocado; espada acerta (controle). */
  {
    int ok = 1;
    base_borda();
    por_inimigo(0, E_SOMBRA, 5, 1, 1000);
    por_inimigo(1, E_FANTASMA, 4, 0, 1000);
    por_inimigo(2, E_CAPACETE, 4, 2, 1000); /* fechado */
    usar_chip(39);
    if (inimigos[0].hp != 1000 || inimigos[1].hp != 940 ||
        inimigos[2].hp != 1000 || aliado_tipo != 1 ||
        aliado_timer != 600) ok = 0;
    base_borda();
    por_inimigo(0, E_SOMBRA, 2, 1, 1000);
    usar_chip(1); /* ESPADA LARGA: controle */
    if (inimigos[0].hp != 920) ok = 0;
    conferir(ok, "fantasma aliado nao acerta a sombra a distancia");
  }

  printf(falhas ? "TESTE INTERNO: %d FALHAS\n" : "TESTE INTERNO OK\n", falhas);
  return falhas ? 1 : 0;
}
