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
  por_inimigo(0, E_CANHAO, 5, 1, 400);
  usar_chip(34);
  conferir(inimigos[0].veneno > 0, "nuvem toxica envenena");
  int moedas_antes = moedas;
  usar_chip(47);
  conferir(moedas == moedas_antes + 50, "ima atrai 50 moedas");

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

  printf(falhas ? "TESTE INTERNO: %d FALHAS\n" : "TESTE INTERNO OK\n", falhas);
  return falhas ? 1 : 0;
}
