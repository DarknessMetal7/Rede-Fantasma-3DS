# Rede Fantasma — Caçador de Virus (3DS) — checklist de teste em aparelho real

> Estado: **ainda NÃO testado em 3DS real.** Este arquivo é só o roteiro
> preparado localmente em 2026-12-20. Nada aqui foi confirmado no aparelho.
> Preencher o resultado de cada item durante o teste (data, modelo do 3DS
> e o que aconteceu), sem apagar item que falhar — anotar o defeito do
> jeito que apareceu, com foto da tela se der.
>
> **Reauditoria local em 2026-12-22 (sem upload, sem declarar pronto):**
> testes de host re-rodados e verdes — `tools/teste_host.c` (39 checagens
> OK: save antigo, loja, compra, chip novo em uso, sessão longa) e
> `tools/teste_interno.c` (43 checagens OK na época; 139 em 2027-01-01:
> 48 chips, moedas/bônus, loja, inimigos e cenários novos, save com teto
> e `.bak`, Continuar), os dois também com AddressSanitizer/UBSan sem
> erro. Isso é só o motor no PC; **não** prova o `.cia` no aparelho — o
> teste abaixo continua pendente, desinstalando o `.cia` antigo e
> instalando o novo (nunca por cima).
>
> **Atualizado em 2027-01-01:** o Guigo escolheu o **Continuar**
> (2026-12-28) e ele já está no jogo (3.2.0): com checkpoint salvo, o
> título mostra "CONTINUAR - FASE N" como primeira opção (5 opções;
> sem checkpoint são 4). A abertura também ganhou a introdução da
> desenvolvedora (2026-12-30): "Team Darkness Metal Apresenta" e depois
> a logo completa com o riff, **não pulável** por botão/toque. Os itens
> abaixo já cobrem os dois.

## Antes de começar (ordem segura)

1. **Backup do save atual primeiro.** O save deste jogo é um arquivo solto
   na raiz do SD: `sdmc:/rede-fantasma-save.bin`. Antes de testar, copiar
   esse arquivo para um lugar seguro (PC ou outra pasta do SD) ou renomear
   para `rede-fantasma-save-antes-do-teste.bin`. Não apagar o original.
   - Observação: como o save não é de cartucho/título instalado, o
     Checkpoint não faz backup dele; o equivalente seguro aqui é essa
     cópia manual do arquivo. Para testar "do zero", renomear o arquivo
     atual (save descartável) e deixar o jogo criar um novo; depois do
     teste, voltar o arquivo original.
   - Se existirem `rede-fantasma-save.bin.tmp` ou `.bak` na raiz do SD,
     anotar: o `.bak` é a cópia de segurança da gravação e só deve ficar
     se o jogo fechou no meio de salvar.
2. **Desinstalar o `.cia` antigo e instalar o novo** (pelo FBI), nunca
   instalar por cima — é a regra de garantia de teste. Se aparecerem dois
   ícones do jogo no menu HOME, anotar (pode ser UniqueId diferente entre
   versões; o `0xFF408` do RSF ainda é só proposto).
3. Anotar antes de abrir: modelo do aparelho (Old/New, XL, 2DS), versão do
   Luma3DS se souber, e se o `sdmc:/3ds/dspfirm.cdc` existe (sem ele o jogo
   abre mudo de propósito, sem travar — isso não é defeito).
4. Conferir no menu HOME: ícone, banner e o **nome que aparece**. O Guigo
   decidiu em 2026-12-20: o título oficial é "Rede Fantasma — Caçador de
   Virus" (grafia dele, sem acento em Virus) e o jogo/banner/Makefile/RSF
   foram renomeados localmente. No teste, anotar o nome que aparece no
   menu HOME, no banner e na tela de título — tem que ser "Caçador de
   Virus" nos três; se aparecer nome antigo, é defeito (build velho).

## Teste rápido (primeiro, ~10 minutos)

- [ ] Ao abrir, aparece a introdução da desenvolvedora: "Team Darkness
      Metal Apresenta" e depois a logo completa com o riff de guitarra,
      sem pular apertando botão/toque; só depois vem o título.
- [ ] O jogo abre sem crash e chega na tela de título (música tocando se
      houver `dspfirm.cdc`; tela de baixo com recorde e moedas).
- [ ] Menu do título navega com direcional/Circle Pad nas opções
      (novo jogo, modo infinito, como jogar, loja de chips — e
      "Continuar - Fase N" na frente, quando há checkpoint salvo).
- [ ] "Como jogar" abre e volta com A/B/SELECT.
- [ ] Seleção mostra **só os 6 amigos** — Darkness, Batuta, Nuscas, Piu,
      Mushi e Alex (nada de Ceifador) — e navega nos 6 sem sair da tela.
- [ ] Entrar numa luta: grade **6×3** (azul seu lado, vermelho inimigo),
      mover nos 4 sentidos sem sair dos painéis azuis.
- [ ] B atira o buster; segurar B carrega e soltar dá o tiro forte.
- [ ] START pausa e START volta; SELECT na pausa desiste e volta ao título.
- [ ] Fechar pelo HOME e reabrir: recorde/moedas continuam os mesmos.
- [ ] Continuar: avançar pelo menos uma fase, fechar pelo HOME, reabrir
      e escolher "Continuar - Fase N": volta na fase/pontos/HP do
      checkpoint, com o lutador escolhido de novo na seleção.
- [ ] Fechar pelo HOME sem crash (não trava na tela preta nem volta com
      erro do sistema); START continua sendo pausa, não sair.
- [ ] Depois de abrir e fechar uma vez, existe `sdmc:/rede-fantasma.log`
      na raiz do SD com `app_iniciou` e `encerramento_limpo`; se o jogo
      fechar sozinho algum dia, mandar esse arquivo (não tem dado pessoal).

Se algo do teste rápido falhar, parar aqui, anotar/fotografar e não seguir
para o teste completo até corrigir.

## Teste completo

### Lutadores e luta
- [ ] Começar uma luta com cada um dos 6 lutadores (visual, HP e especial
      de cada um conferem com a ficha da seleção).
- [ ] Fantasmas nascem em ondas; depois dos fantasmas vêm os vírus
      (faixa "AGORA OS VÍRUS!").
- [ ] Fantasma de sombra só cai para espada/garra (buster mostra o aviso).
- [ ] Painéis especiais: rachado vira buraco ao pisar/sair, lava queima,
      gelo escorrega (fases mais pra frente têm mais deles).
- [ ] Y solta o especial quando a barra roxa enche; L/R gira a fila de chips.
- [ ] Tomar dano mostra número, tremor e invulnerabilidade curta; morrer
      mostra a tela de fim e volta ao título com A/START.

### Chips e Tela de Chips (X)
- [ ] A barra de chips enche com o tempo; X abre a Tela de Chips só com a
      barra cheia (antes disso mostra o aviso de carregando).
- [ ] Marcar chips pela regra: mesmo código, mesmo chip ou código `*`;
      chip incompatível não marca e mostra o aviso.
- [ ] START confirma e volta pra luta com a fila; A usa o chip da frente.
- [ ] Usar pelo menos um chip de cada tipo que aparecer (ataque, cura,
      área roubando coluna, escudo/barreira) sem travar.
- [ ] Chip comprado na loja passa a aparecer na Tela de Chips.

### Moedas de Dados e loja
- [ ] Derrotar inimigo rende moedas (fantasma 12, ladrão 120, Rei 1000) e
      o saldo sobe na tela.
- [ ] Loja pelo título: navegar com cima/baixo, L/R troca de página,
      B volta ao título.
- [ ] Comprar chip que já tem: aviso "você já tem", sem debitar.
- [ ] Tentar comprar sem moedas: aviso de moedas insuficientes, sem debitar.
- [ ] Comprar de verdade: A pede confirmação, B cancela sem debitar,
      A de novo confirma, debita o preço e o chip entra na pasta.
- [ ] Loja pela pausa (START → X) abre e volta pra pausa.
- [ ] Fim de fase abre a loja entre fases com o bônus (maior se terminar
      sem tomar dano); B sai da loja já na próxima fase, com parte do HP
      recuperada.

### As 8 fases e o infinito
- [ ] Fase 1 Beco de Dados, 2 Fornalha Binária, 3 Lago Congelado,
      4 Floresta de Circuitos, 5 Cemitério Digital, 6 Porto Neon,
      7 Deserto de Silício, 8 Trono do Rei — faixa com o nome certo e
      cenário diferente em cada uma.
- [ ] Inimigos novos aparecem nas fases altas: aranha de dados (teia deixa
      lento), bomba viva (explode perto, sem recompensa), ladrão de moedas
      (rouba até 25 moedas), invocador sombrio (chama fantasma).
- [ ] Fase 8 termina no Rei Fantasma; vencer mostra a tela de vitória.
- [ ] Modo infinito: sobreviver por pontos, cenários vão trocando e a
      dificuldade sobe; recorde atualiza ao cair.

### Save (o mais importante de conferir no aparelho)
- [ ] Ganhar moedas/comprar chip, fechar o jogo pelo HOME, reabrir:
      moedas, pasta de chips e recorde continuam.
- [ ] Desistir pela pausa (SELECT) depois de ganhar moedas: fechar e
      reabrir mantém moedas e recorde da partida.
- [ ] Com save antigo (4 inteiros, de versão velha) o jogo abre com
      recorde/fase dele, 0 moedas e os 12 chips iniciais, sem quebrar.
- [ ] Sem arquivo de save nenhum, o jogo abre do zero sem crash.
- [ ] Depois de salvar (fim de fase, compra, morte ou desistir), não fica
      `.tmp` esquecido na raiz do SD.

### Som, telas e aparelho
- [ ] Música muda entre título, batalha e chefe; efeitos de tiro, dano,
      chip e compra tocam sem estourar nem travar.
- [ ] Sem `dspfirm.cdc` o jogo abre mudo e jogável (não é defeito).
- [ ] Tela de baixo mostra status certo em cada tela (título, luta, loja).
- [ ] Fluidez no Old 3DS (sem engasgo perceptível) e no New 3DS, se der
      pra testar nos dois; sem efeito 3D obrigatório.
- [ ] Fechar a tampa (sleep) no meio da luta e abrir: volta sem crash.
- [ ] Sessão longa (20+ minutos) sem crash, sem som preso e sem lentidão
      crescente.

## Registro do teste

- Data:
- Aparelho/modelo:
- Versão testada (run/artefato):
- Resultado geral:
- Defeitos encontrados (com foto se der):
- Nome que aparece no menu HOME/banner:
