/* Rede Fantasma - Caçador de Virus: log persistente
 * (ver log_jogo.h), mesmo formato do Aquela Galera:
 *   2026-12-23 06:10:01 | 20261223-061001 | INFO |
 *   app_iniciou | versao=... aparelho=... | tela=TITULO
 * Teto de 512 KiB com rotacao pra rede-fantasma.log.1,
 * abre/grava/fecha a cada evento (evento e raro: tela,
 * erro, abertura; nunca por quadro/botao), entao crash
 * ou desligar nao perde o que ja foi gravado. */
#define _POSIX_C_SOURCE 200809L
#include "log_jogo.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#if defined(__3DS__)
#include <3ds.h>
#include <malloc.h> /* linearSpaceFree */
#endif

#define LOG_TETO_BYTES (512L * 1024L)
#define LOG_DETALHE_MAX 600

static int logIniciado;
static char logCaminho[640];
static char logSessao[64] = "sem-sessao";
static char logTelaAtual[40] = "-";
static char logUltimoEvento[64];
static char logUltimoDetalhe[LOG_DETALHE_MAX + 1];
static int logRepetidos;

const char *logJogoCaminho(void) { return logCaminho; }

static void logLimpar(char *s) {
    for (; *s; s++)
        if (*s == '\n' || *s == '\r' || *s == '\t') *s = ' ';
}

static void logAgora(char *buf, size_t tam, const char *fmt) {
    time_t t = time(NULL);
    struct tm tmv;
    if (t != (time_t)-1 && localtime_r(&t, &tmv) &&
        strftime(buf, tam, fmt, &tmv))
        return;
    snprintf(buf, tam, "0000-00-00 00:00:00");
}

/* Grava uma linha ja montada, com rotacao. Nunca falha
 * pra fora: SD cheio/ausente/so-leitura = segue o jogo. */
static void logGravarLinha(const char *linha) {
    FILE *f;
    long tam;
    if (!logIniciado || !logCaminho[0]) return;
    f = fopen(logCaminho, "ab");
    if (!f) return;
    if (fseek(f, 0, SEEK_END) == 0 && (tam = ftell(f)) > LOG_TETO_BYTES) {
        char velho[680];
        fclose(f);
        snprintf(velho, sizeof velho, "%s.1", logCaminho);
        remove(velho);
        rename(logCaminho, velho);
        f = fopen(logCaminho, "ab");
        if (!f) return;
    }
    fputs(linha, f);
    fflush(f);
    fclose(f);
}

static void logMontar(char *linha, size_t tam, const char *nivel,
                      const char *evento, const char *detalhe) {
    char agora[32];
    logAgora(agora, sizeof agora, "%Y-%m-%d %H:%M:%S");
    snprintf(linha, tam, "%s | %s | %s | %s | %s | tela=%s\n",
             agora, logSessao, nivel, evento, detalhe, logTelaAtual);
}

void logJogo(const char *nivel, const char *evento,
             const char *fmt, ...) {
    char detalhe[LOG_DETALHE_MAX + 1];
    char linha[1024];
    va_list ap;
    if (!logIniciado) return;
    if (!nivel) nivel = "INFO";
    if (!evento) evento = "evento";
    detalhe[0] = 0;
    if (fmt && fmt[0]) {
        va_start(ap, fmt);
        vsnprintf(detalhe, sizeof detalhe, fmt, ap);
        va_end(ap);
    }
    logLimpar(detalhe);
    /* Erro repetido em loop (atlas que nao carrega, por
     * exemplo) nao pode encher o cartao nem travar o
     * quadro gravando sem parar: 3 iguais seguidas e o
     * resto e cortado ate mudar o evento/detalhe. */
    if (!strcmp(evento, logUltimoEvento) &&
        !strcmp(detalhe, logUltimoDetalhe)) {
        if (++logRepetidos > 3) return;
    } else {
        logRepetidos = 1;
        snprintf(logUltimoEvento, sizeof logUltimoEvento, "%s", evento);
        snprintf(logUltimoDetalhe, sizeof logUltimoDetalhe, "%s", detalhe);
    }
    logMontar(linha, sizeof linha, nivel, evento, detalhe);
    logGravarLinha(linha);
}

void logJogoTela(const char *nome) {
    char antiga[sizeof logTelaAtual];
    if (!logIniciado || !nome || !nome[0]) return;
    if (!strcmp(nome, logTelaAtual)) return;
    snprintf(antiga, sizeof antiga, "%s", logTelaAtual);
    snprintf(logTelaAtual, sizeof logTelaAtual, "%s", nome);
    logJogo("INFO", "tela", "%s -> %s", antiga, nome);
}

void logJogoEncerrar(const char *motivo) {
    if (!logIniciado) return;
    logJogo("INFO", "encerramento_limpo", "motivo=%s",
            motivo && motivo[0] ? motivo : "saiu");
    logIniciado = 0;
}


/* Sessao anterior terminou sem encerramento_limpo?
 * Entao fechou no meio: crash, bateria, desligou ou
 * HOME forcado. Devolve a ultima linha dela. */
static int logSessaoAnteriorAberta(char *ultima, size_t tam) {
    static char rabo[16384];
    FILE *f = fopen(logCaminho, "rb");
    long tamanho, ler;
    size_t lido;
    const char *inicio, *p, *ultimoInicio = NULL;
    const char *ultimoFim = NULL, *ultimaLinha = NULL;
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END) != 0 || (tamanho = ftell(f)) <= 0) {
        fclose(f);
        return 0;
    }
    ler = tamanho < (long)sizeof rabo - 1 ? tamanho
                                          : (long)sizeof rabo - 1;
    if (fseek(f, tamanho - ler, SEEK_SET) != 0) {
        fclose(f);
        return 0;
    }
    lido = fread(rabo, 1, (size_t)ler, f);
    fclose(f);
    rabo[lido] = 0;
    for (p = rabo; *p; p++) {
        if (p == rabo || p[-1] == '\n') {
            ultimaLinha = p;
            if (strstr(p, "| app_iniciou |") &&
                (!strchr(p, '\n') ||
                 strstr(p, "| app_iniciou |") < strchr(p, '\n')))
                ultimoInicio = p;
            if (strstr(p, "| encerramento_limpo |") &&
                (!strchr(p, '\n') ||
                 strstr(p, "| encerramento_limpo |") <
                     strchr(p, '\n')))
                ultimoFim = p;
        }
    }
    if (!ultimoInicio || (ultimoFim && ultimoFim > ultimoInicio))
        return 0;
    inicio = ultimaLinha ? ultimaLinha : ultimoInicio;
    snprintf(ultima, tam, "%.*s", (int)tam - 1, inicio);
    logLimpar(ultima);
    return 1;
}

#if defined(__3DS__)
static const char *logModelo3DS(void) {
    static const char *nomes[] = {
        "Old 3DS", "Old 3DS XL", "New 3DS",
        "2DS", "New 3DS XL", "New 2DS XL"};
    u8 modelo = 0xFF;
    if (R_SUCCEEDED(cfguInit())) {
        CFGU_GetSystemModel(&modelo);
        cfguExit();
    }
    if (modelo < sizeof nomes / sizeof nomes[0])
        return nomes[modelo];
    return "3DS modelo desconhecido";
}
#endif

void logJogoIniciar(const char *pasta, const char *versao) {
    const char *ambiente;
    char anterior[256];
    int aberta;
    if (logIniciado) return;
    ambiente = getenv("REDE_FANTASMA_LOG");
    if (ambiente && ambiente[0])
        snprintf(logCaminho, sizeof logCaminho, "%s", ambiente);
    else if (pasta && pasta[0])
        snprintf(logCaminho, sizeof logCaminho,
                 "%s/rede-fantasma.log", pasta);
    else
#if defined(__3DS__)
        snprintf(logCaminho, sizeof logCaminho,
                 "sdmc:/rede-fantasma.log");
#else
        snprintf(logCaminho, sizeof logCaminho,
                 "./rede-fantasma.log");
#endif
    logAgora(logSessao, sizeof logSessao, "%Y%m%d-%H%M%S");
    aberta = logSessaoAnteriorAberta(anterior, sizeof anterior);
    logIniciado = 1;
    logRepetidos = 0;
    logUltimoEvento[0] = 0;
    logUltimoDetalhe[0] = 0;
#if defined(__3DS__)
    logJogo("INFO", "app_iniciou",
            "versao=%s plataforma=3DS aparelho=%s formato=%s "
            "tela_cima=400x240 tela_baixo=320x240 "
            "memoria_app_mib=%lu linear_livre_mib=%lu log=%s",
            versao ? versao : "?", logModelo3DS(),
            envIsHomebrew() ? "3dsx" : "cia",
            (unsigned long)(osGetMemRegionSize(
                                MEMREGION_APPLICATION) >>
                            20),
            (unsigned long)(linearSpaceFree() >> 20),
            logCaminho);
#else
    logJogo("INFO", "app_iniciou", "versao=%s log=%s",
            versao ? versao : "?", logCaminho);
#endif
    if (aberta)
        logJogo("AVISO", "sessao_anterior_sem_encerramento",
                "ultima_linha=[%s]", anterior);
}
