# 0003. Formato do save na memória de bateria

- Status: Aceito
- Data: 2026-12-23

## Contexto

O jogo passou a salvar na nave (7.4). O save fica com o jogador e será lido por versões futuras da ROM, em
que as salas, a posição da nave e o tamanho do cartucho ainda vão mudar.

## Decisão

- Um só jogo salvo, na SRAM de 8 bits em `$200000` (endereços ímpares), que o cabeçalho da ROM já declara.
- Duas cópias, a 512 bytes uma da outra. Cada gravação substitui a mais antiga e a confere em seguida. A leitura
  usa a cópia válida de número de sequência mais novo.
- Cada cópia tem 278 bytes: marca `MMSV`, versão, estação, sequência, itens coletados, habilidades, capacidades de
  energia, míssil e super míssil, mapa explorado e soma de verificação. Os números têm o byte alto primeiro.
- O save guarda o número da estação, não coordenadas. Um número de estação nunca é reutilizado.
- Energia e munição atuais não são salvas, porque salvar recarrega tudo.
- Um save de versão desconhecida é tratado como inexistente. Mudar o formato exige somar 1 à versão e converter a
  anterior.
- A ROM fica limitada a 2 MB. `scripts/finalize_rom.py` recusa uma maior.

## Alternativas

- Uma cópia só: metade do código, mas desligar o console durante a gravação perderia o jogo.
- Salvar sala e posição: permitiria salvar em qualquer lugar, mas um mapa refeito poderia deixar a Samus dentro de
  uma parede.
- ROM acima de 2 MB com troca de banco: a SRAM cobriria os dados da ROM acima de `$200000` durante a gravação,
  inclusive a música lida pelo Z80. Só compensa quando houver conteúdo para tanto.

## Consequências

- O original tem três jogos salvos; o porte tem um.
- Os 32 itens da [ADR 0002](0002-itens-com-numero-fixo.md) e as 64×32 células do mapa de uma região estão no formato.
  Uma segunda região exige uma nova versão.
- O limite de 2 MB atinge a música em PCM antes de tudo: cada faixa ocupa cerca de 1,1 MB.
