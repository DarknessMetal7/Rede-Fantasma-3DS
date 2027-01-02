# Rede Fantasma — Caçador de Virus (3DS)

**Versão 3.2.1** — correções locais de 2027-01-01 sobre a 3.2.0
(teto de pontuação, avisos com ganho real, especiais Piu/Batuta,
salvar ao fechar pelo HOME, fragmento de HP, painel rachado,
MINA OCULTA, ESPELHO × BARREIRA), mantendo o **Continuar**
(checkpoint da próxima fase no menu do título) e a abertura da
desenvolvedora **Team Darkness Metal** ("Apresenta" e depois a
logo completa com som, na tela de cima, sem pular). Verde/host
não é aparelho: falta testar no 3DS real.

> **Som da logo (2026-12-29):** a logo Team Darkness Metal entra com fade-in suave, zoom sutil centrado sem cortar, leve pulso de brilho e fade-out; junto dela toca o riff de guitarra metal oficial aprovado pelo Guigo, embutido em 22050 Hz e volume seguro; a introdução da desenvolvedora não é pulável (botão/toque é consumido), a BGM só começa depois dela e falha de áudio nunca impede o app de abrir. No teste em aparelho, confira efeito e som na logo, corte ao fechar pelo HOME e BGM sem sobreposição.
Para testar esta versão: **desinstale o `.cia` antigo e instale o
novo** (nunca por cima).

Jogo original em português brasileiro, feito por **DarknessMetal7**, inspirado
nas mecânicas clássicas de batalha em grade com chips (estilo Mega Man Battle
Network) e nos homebrews de caça a fantasmas e vírus em ondas. Personagens,
arte, nomes, músicas e textos são 100% nossos — nada copiado da Capcom nem de
outro homebrew.

![Título](docs/01-titulo.png)
![Seleção de lutador](docs/02-selecao.png)
![Luta contra fantasmas](docs/03-luta-fantasmas.png)
![Tela Custom de chips](docs/04-custom-chips.png)
![Chips marcados e incompatíveis](docs/11-custom-marcado.png)
![Especial e números de dano](docs/14-virus-e-efeitos.png)
![Seleção com os 6 amigos](docs/23-selecao-seis-amigos.png)
![Luta do Darkness](docs/17-luta-darkness.png)
![Mushi contra o Rei Fantasma](docs/21-luta-mushi-rei.png)
![Loja de chips](docs/27-loja.png)
![Confirmação de compra](docs/28-loja-confirmacao.png)
![Chips novos na Tela de Chips](docs/29-custom-chips-novos.png)
![Porto Neon com inimigos novos](docs/30-porto-neon-inimigos-novos.png)
![Deserto de Silício](docs/31-deserto-de-silicio.png)
![Trono do Rei](docs/32-trono-do-rei.png)

## O jogo

- **Grade 6×3 fiel ao Battle Network**: painéis azuis (seus) e vermelhos
  (inimigos), mover painel a painel, painéis rachados que viram buraco,
  lava, gelo que escorrega e **roubo de área** roubando uma coluna.
- **Medidor de chips + Tela de Chips**: quando a barra enche, aperte **X** e escolha
  chips pela regra clássica — mesmo código, mesmo chip ou código `*`.
  **START** troca a fila pelos escolhidos; **B** volta sem trocar a
  fila nem gastar a barra, e o **X** reabre a mesma mão guardada.
  São **48 chips** no catálogo (12 já vêm na pasta e 36 são comprados ou
  achados em batalha), inspirados nas ideias de toda a série Battle
  Network, com nomes, arte e textos 100% nossos: canhões (duplo, pesado),
  espadas (curta, cruz, lâmina sombria), bombas (grande, mina oculta),
  recuperações (Recupera+, Cura Total), trovões (raio em cadeia, chuva de
  raios), fogos (bola, parede), gelos (estaca, nevasca), área (simples e
  dupla), escudos (barreira, espelho), mísseis (triplo), quebras (total),
  ventos (corte, furacão), veneno (nuvem tóxica), dreno vital, painéis de
  lava/gelo, reparo, invocações (fantasma aliado, golem de dados, torre
  vigia), suporte (buster turbo, passo rápido, relógio parado), meteoros,
  eco de chip e ímã de moedas. Cada um tem código (A–E ou `*`), dano/efeito
  próprio funcionando e ícone desenhado por código.
- **Buster com carga**: toque em **B** para atirar, segure para o tiro forte
  que perfura. **A** usa o chip da frente da fila, **L/R** gira a fila,
  **Y** solta o especial quando a barra roxa enche.
- **Ondas de caça**: primeiro fantasmas (os de sombra só caem para espada,
  ou garra), depois vírus — capacete que se esconde e solta onda,
  canhão, espada que teleporta, bomba em arco, curandeiro e os novos
  **aranha de dados** (anda na diagonal e joga teia que deixa você lento),
  **bomba viva** (avança e explode perto, sem recompensa), **ladrão de
  moedas** (joga moeda que rouba suas moedas, mas vale 120 ao cair) e
  **invocador sombrio** (teleporta e chama fantasmas). Chips (inclusive
  chips novos que ainda não são seus, quando não são exclusivos da loja) e
  fragmentos de cura surgem nos seus painéis.
- **Moedas de Dados e loja**: derrotar inimigos rende moedas (fantasma 12,
  sombra 30, vírus de 25 a 70, ladrão 120, Rei Fantasma 1000), com bônus
  ao completar a fase — maior se terminar **sem tomar dano**. A **loja de
  chips** abre entre as fases, pelo menu do título e pela pausa (**X**):
  lista rolável com preço, saldo, descrição, confirmação de compra e
  avisos de "já tem"/"moedas insuficientes" (**L/R** troca de página).
  Preços de 250 (Espada Curta) a 2500 (Cura Total); chip comprado entra
  na pasta e passa a aparecer na Tela de Chips.
- **8 fases**, cada uma num cenário com fundo e paleta próprios: Beco de
  Dados, Fornalha Binária, Lago Congelado, Floresta de Circuitos,
  Cemitério Digital, **Porto Neon**, **Deserto de Silício** e **Trono do
  Rei** (chefe Rei Fantasma no fim), além do **modo infinito** por pontos,
  que também passeia pelos cenários. **Continuar**: fechar uma fase grava
  o checkpoint da próxima (lutador, fase, pontos e HP já curado) e o menu
  do título ganha **CONTINUAR - FASE N**, retomando dali mesmo fechando o
  jogo na loja; morrer ou desistir mantém o checkpoint, zerar limpa e o
  modo infinito não sobrescreve. Recorde, moedas e pasta de chips salvos
  no SD (`sdmc:/rede-fantasma-save.bin`) — save antigo abre sem quebrar,
  começando com 0 moedas e os 12 chips iniciais, e continua da fase
  liberada escolhendo o lutador.
- Música chiptune e efeitos sintetizados no aparelho (sem `dspfirm.cdc`
  o jogo abre mudo, sem travar).
- **Lutadores estilo NetNavi anime GBA SP, arte 100% nossa por código**: proporções anime, olhos grandes com brilho, capacetes/armaduras estilizadas com emblema no peito, disco de ouvido, ombreiras, luvas e botas grandes, contorno limpo e cel-shading chapado de 2–3 tons (sem degradê borrado), mantendo a identidade de cada amigo (cabelão roxo cacheado e garras do Darkness, barba do Batuta, óculos do Nuscas, boné e fones do Piu, faixa de judô do Mushi e bandana do Alex). Inimigos com olhos anime maiores e rostinho no curandeiro.
- **Visual detalhado estilo GBA, tudo desenhado por código**: fundo da rede
  em camadas (circuitos, chuva de dados, grade em perspectiva), painéis com
  relevo, brilho de vidro, rebites e pulso de energia (rachado, buraco, lava
  e gelo com textura própria), lutadores e vírus com contorno, sombra,
  sombreamento e animação de idle/ataque/dano, HP numérico dos inimigos,
  números de dano flutuantes, moedas douradas ao derrotar, efeitos de
  corte/raio/cura/explosão/veneno, tremor de impacto, faixa com o nome do
  cenário, ícones desenhados para os 48 chips e HUD com barras segmentadas,
  pontos e saldo de Moedas de Dados. Na Tela de Chips, o escolhido levanta com
  marca verde e o incompatível escurece com X.

## 6 lutadores jogáveis

| Lutador | Estilo | Especial (Y) |
|---|---|---|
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
- **Na loja**: direcional escolhe, **L/R** página, **A** compra (com
  confirmação), **B** volta / vai pra próxima fase

Funciona em Old 3DS, Old 3DS XL, New 3DS, New 3DS XL, 2DS e New 2DS XL
(`SystemMode: 64MB`, sem efeito 3D obrigatório). Requer console destravado
(CFW/Luma3DS). Para testar uma versão nova: desinstale o `.cia` antigo e
instale o novo (nunca por cima).

## Build

O GitHub Actions testa o motor no PC (`tools/teste_host.c`, jogando com
entradas simuladas — incluindo save antigo, loja, compra e chip novo em
uso — e `tools/teste_interno.c`, que confere moedas, bônus, os 48 chips,
os inimigos e cenários novos direto no motor), compila o `.3dsx`/`.smdh`
com devkitARM e gera o `.cia`
com bannertool/makerom (`.cia` 3.2.1). Arte do banner/ícone e som do banner
são gerados por `tools/gerar_arte.py` e já vão prontos no repositório; o
logo da abertura vai embutido no atlas `gfx/sprites.t3s` (só
`gfx/logo_team.png`, índice 0), sem romfs.

By DarknessMetal7
