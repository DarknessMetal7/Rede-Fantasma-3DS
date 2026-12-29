/* Rede Fantasma - Caçador de Virus: log persistente legivel
 * (2026-12-23, mesmo padrao do Aquela Galera): abertura,
 * versao, aparelho generico, tela, erros e encerramento
 * ficam gravados em sdmc:/rede-fantasma.log pra Darkness
 * saber o que consertar se fechar/bugar no aparelho.
 * Sem dado pessoal: nada de nome de usuario, IP, texto
 * digitado ou conteudo do save; so eventos do jogo,
 * modelo generico, tela e memoria.
 * Log quebrado NUNCA fecha o jogo: toda falha aqui e
 * engolida e o jogo segue. */
#ifndef REDE_FANTASMA_LOG_JOGO_H
#define REDE_FANTASMA_LOG_JOGO_H

/* pasta=NULL: 3DS grava em sdmc:/rede-fantasma.log (raiz
 * do SD, facil de achar e mandar, do lado do save).
 * REDE_FANTASMA_LOG no ambiente sobrescreve o caminho
 * inteiro (teste no host). Chamar uma vez, o mais cedo
 * possivel na abertura; chamar de novo nao duplica. */
void logJogoIniciar(const char *pasta, const char *versao);

/* Uma linha: data | sessao | nivel | evento | detalhe |
 * tela=atual. Nivel: INFO, AVISO ou ERRO. Detalhe com
 * quebra de linha vira espaco e tem teto de tamanho.
 * Evento+detalhe repetidos em sequencia sao cortados
 * depois de 3 (erro em loop nao enche o cartao). */
void logJogo(const char *nivel, const char *evento,
             const char *fmt, ...);

/* Troca de tela (migalha pra saber onde estava se
 * fechar/crashar). Repetida e ignorada. */
void logJogoTela(const char *nome);

/* Encerramento limpo: na proxima abertura, a ausencia
 * desta linha vira sessao_anterior_sem_encerramento.
 * Chamar de novo nao duplica. */
void logJogoEncerrar(const char *motivo);

/* Caminho do arquivo (pra mostrar se precisar mandar). */
const char *logJogoCaminho(void);

#endif
