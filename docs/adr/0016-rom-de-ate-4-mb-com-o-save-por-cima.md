# 0016. ROM de até 4 MB, com a memória do save no lugar da metade de cima

- Status: Aceito
- Data: 2026-12-29
- Substitui o limite de 2 MB da [ADR 0003](0003-formato-do-save.md); o formato e o endereço do save não mudam.

## Contexto

O save fica em `$200000`, e por isso a ROM parava em 2 MB. Sobravam 151.740 bytes. A música de Brinstar ocupa 562 KB em
meia taxa, com a abertura, e a do chefe, 269 KB. O registro `$A130F1` do cartucho escolhe quem aparece de `$200000` para
cima: a ROM ou a memória do save. Enquanto o save aparece, nada pode ler a ROM dessa faixa.

## Decisão

- A ROM pode ter até 4 MB. `scripts/finalize_rom.py` recusa uma maior.
- `src/boot/md.ld`, uma cópia do script de ligação do SGDK, define a ordem: código, constantes, dados iniciais e sons
  abaixo de `$200000`; depois, desenhos e mapas; por último, as músicas de `res/far_music.res`. A ligação falha se o código e
  os sons passarem de `$200000`.
- `src/savefile.c` troca a ROM pelo save com as interrupções desligadas, 32 bytes por vez.
- Uma música só entra em `res/far_music.res` se nunca tocar no título, nos menus nem numa sala em que se salva. O chip de
  som lê a música sozinho, sem saber da troca.

## Alternativas

- Músicas a uma taxa menor ou em FM: a primeira perde qualidade em todas as faixas; a segunda exige refazer cada uma.
- Parar o chip de som durante a troca: permitiria qualquer música em cima, mas interromperia o som a cada gravação.
- Mapeador SSF, para mais de 4 MB: não é preciso por enquanto.

## Consequências

- Com as três músicas novas, a ROM tem 2,99 MB. Sobram 1,2 MB no cartucho e 472 KB na faixa de baixo.
- Uma sala nova com ponto de gravação em Brinstar exige levar a música de Brinstar para a faixa de baixo.
- O cartucho ou o flashcart precisa aceitar `$A130F1`. O BlastEm aceita; não foi testado num console.
- Uma versão nova do SGDK pede conferir `src/boot/md.ld` com o `md.ld` dela.
