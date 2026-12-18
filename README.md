# Rede Fantasma — Caça-Vírus (3DS)

Jogo original em português brasileiro, feito por **DarknessMetal7**, inspirado
nas mecânicas clássicas de batalha em grade com chips (estilo Mega Man Battle
Network) e nos homebrews de caça a fantasmas e vírus em ondas. Personagens,
arte, nomes, músicas e textos são 100% nossos — nada copiado da Capcom nem de
outro homebrew.

![Título](renders/01-titulo.png)
![Seleção de lutador](renders/02-selecao.png)
![Luta contra fantasmas](renders/03-luta-fantasmas.png)
![Tela Custom de chips](renders/04-custom-chips.png)
![Chips marcados e incompatíveis](renders/11-custom-marcado.png)
![Especial e números de dano](renders/14-virus-e-efeitos.png)

## O jogo

- **Grade 6×3 fiel ao Battle Network**: painéis azuis (seus) e vermelhos
  (inimigos), mover painel a painel, painéis rachados que viram buraco,
  lava, gelo que escorrega e **roubo de área** roubando uma coluna.
- **Medidor de chips + Tela de Chips**: quando a barra enche, aperte **X** e escolha
  chips pela regra clássica — mesmo código, mesmo chip ou código `*`.
  12 chips: Canhão, Espada Larga, Espada Longa, Bomba, Recupera, Trovão,
  Fogo, Gelo, Área, Escudo, Míssil e Quebra.
- **Buster com carga**: toque em **B** para atirar, segure para o tiro forte
  que perfura. **A** usa o chip da frente da fila, **L/R** gira a fila,
  **Y** solta o especial quando a barra roxa enche.
- **Ondas de caça**: primeiro fantasmas (os de sombra só caem para espada,
  garra ou foice), depois vírus — capacete que se esconde e solta onda,
  canhão, espada que teleporta, bomba em arco e curandeiro. Chips e
  fragmentos de cura surgem nos seus painéis.
- **5 fases** com chefe Rei Fantasma no fim, **modo infinito** por pontos,
  recorde salvo no SD (`sdmc:/rede-fantasma-save.bin`).
- Música chiptune e efeitos sintetizados no aparelho (sem `dspfirm.cdc`
  o jogo abre mudo, sem travar).
- **Visual detalhado estilo GBA, tudo desenhado por código**: fundo da rede
  em camadas (circuitos, chuva de dados, grade em perspectiva), painéis com
  relevo, brilho de vidro, rebites e pulso de energia (rachado, buraco, lava
  e gelo com textura própria), lutadores e vírus com contorno, sombra,
  sombreamento e animação de idle/ataque/dano, HP numérico dos inimigos,
  números de dano flutuantes, efeitos de corte/raio/cura/explosão, tremor de
  impacto, faixa de abertura de fase, ícones desenhados para os 12 chips e
  HUD com barras segmentadas. Na Tela de Chips, o escolhido levanta com
  marca verde e o incompatível escurece com X.

## 7 lutadores jogáveis

| Lutador | Estilo | Especial (Y) |
|---|---|---|
| Ceifador | Foice e equilíbrio | Raio Deleção na coluna |
| Darkness | Garras rápidas | Garras Sombrias em 2 colunas |
| Batuta | Tanque, punho pesado | Onda Sísmica que racha painéis |
| Nuscas | Velocidade e carga rápida | Apagão: congela todos |
| Piu | Ritmo e notas guiadas | 3 notas teleguiadas |
| Mushi | Judô digital, muito HP | Puxa e arremessa o inimigo |
| Alex | Sombra veloz | Ataque pelas costas |

## Controles (3DS)

- **Direcional / Circle Pad**: mover nos painéis e nos menus
- **B**: buster (segure para carregar) · **A**: usar chip / confirmar
- **X**: Tela Custom · **Y**: especial · **L/R**: girar fila de chips
- **START**: pausa / confirmar chips · **SELECT**: voltar / desistir

Funciona em Old 3DS, Old 3DS XL, New 3DS, New 3DS XL, 2DS e New 2DS XL
(`SystemMode: 64MB`, sem efeito 3D obrigatório). Requer console destravado
(CFW/Luma3DS). Para testar uma versão nova: desinstale o `.cia` antigo e
instale o novo.

## Build

O GitHub Actions testa o motor no PC (`tools/teste_host.c`, jogando com
entradas simuladas), compila o `.3dsx`/`.smdh` com devkitARM e gera o `.cia`
com bannertool/makerom. Arte do banner/ícone e som do banner são gerados por
`tools/gerar_arte.py` e já vão prontos no repositório.

By DarknessMetal7
