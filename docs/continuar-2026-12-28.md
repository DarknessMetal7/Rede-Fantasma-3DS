# Continuar — 2026-12-28

Decisão do Guigo: colocar Continuar (não seleção de fase).

## O que foi feito (local, sem subir, sem CI)

- Checkpoint da campanha gravado no início de cada fase e ao
  fechar uma fase (próxima fase, lutador, pontos com bônus e HP
  já curado), mesmo fechando o jogo na loja entre fases.
- Menu do título ganha **CONTINUAR - FASE N** como primeira
  opção só quando há checkpoint; sem checkpoint o menu é o de
  sempre. Confirmar retoma direto na luta, sem seleção.
- Morrer ou desistir na pausa mantém o checkpoint (retoma no
  início da fase); zerar limpa; modo infinito não sobrescreve;
  Novo Jogo recomeça o checkpoint na fase 1.
- Save estendido de 8 para 13 inteiros com checksum próprio da
  extensão: versão antiga lê os 8 primeiros e ignora o resto.
  Save antigo sem extensão continua da fase liberada escolhendo
  o lutador. Extensão corrompida some sem derrubar recorde,
  moedas e pasta (cai pra fase liberada). Escrita atômica e
  `.bak` de sempre intactos.
- Versão interna: `dev-2026-12-28` (`source/main.c`).

## Provas (host, não é aparelho)

- `tools/teste_interno.c`: **108 checagens OK**, incluindo 16
  novas do Continuar (checkpoint, reabrir e retomar, desistir,
  infinito, novo jogo, zerar, save antigo de 4 ints, extensão
  corrompida, sem save). Também verde com ASan/UBSan.
- `tools/teste_host.c`: **39 checagens OK**.
- `sh tools/check_sintaxe.sh`: OK.

## Só o aparelho prova

- Menu com 5 opções legível no 3DS real, save no SD de verdade
  e retomar depois de fechar/abrir o jogo no console.
  Desinstalar o `.cia` antigo e instalar o novo quando subir.
