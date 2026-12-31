#!/bin/sh
# Check local sem devkitARM: sintaxe/tipos de main.c,
# log_jogo.c (caminho __3DS__) e motor.c com stubs
# (tools/stubs). Nao substitui o build do CI nem o
# teste no 3DS real.
set -e
cd "$(dirname "$0")/.."
gcc -fsyntax-only -std=gnu11 -Wall -Wextra \
  -Wno-unused-function -Wno-unused-parameter \
  -D__3DS__ -Itools/stubs -Isource \
  source/main.c source/log_jogo.c source/motor.c source/logo_som.c
echo "gcc -fsyntax-only (stubs): OK"
# Atlas do logo: so o logo_team (idx 0), 400x240, sem romfs.
python3 -c "
import struct
linhas=[l.strip() for l in open('gfx/sprites.t3s') if l.strip() and not l.startswith('--')]
assert linhas==['logo_team.png'], linhas
d=open('gfx/logo_team.png','rb').read(24)
assert d[:8]==b'\\x89PNG\\r\\n\\x1a\\n'
w,h=struct.unpack('>II', d[16:24])
assert (w,h)==(400,240), (w,h)
print('atlas logo_team: ok 400x240 idx 0')
"

# Som oficial da logo (riff aprovado 2026-12-29): embutido
# 22050 Hz, toca na logo, para antes da BGM, falha silenciosa.
python3 -c "
main=open('source/main.c').read(); som=open('source/logo_som.c').read(); dados=open('source/logo_som_data.h').read()
assert 'logo_som_tocar();' in main and 'logo_som_parar();' in main
assert main.index('logo_som_tocar();') < main.index('logo_som_parar();')
assert 'LOGO_SOM_VOLUME 0.55f' in som and 'ndspExit();' in som
assert 'dspfirm.cdc' in som and '22050 Hz' in dados
efeito=open('source/logo_efeito.h').read()
assert 'logo_efeito_escala' in main and 'logo_efeito_alfa' in main and 'logo_efeito_brilho' in main
assert '0.958f' in efeito and 'escala > 1.0f ? 1.0f' in efeito
print('  ok som/efeito da logo: riff, fade/zoom/brilho, parar antes da BGM')
"

# Intro desenvolvedora (2026-12-30): etapa "Team Darkness Metal
# Apresenta" (90 quadros) antes da logo com riff; intro inteira
# NAO pulavel (botao/toque consumido), HOME via aptMainLoop.
python3 -c "
main=open('source/main.c').read(); efeito=open('source/logo_efeito.h').read()
assert 'LOGO_APRESENTA_QUADROS 90' in efeito and 'logo_apresenta_alfa' in main
assert main.index('\"Apresenta\"') < main.index('logo_som_tocar();')
assert 'hidKeysDown() != 0) break' not in main and 'para pular' not in main
print('  ok intro: Apresenta 90q + logo 144q nao pulavel, riff depois do texto')
"
