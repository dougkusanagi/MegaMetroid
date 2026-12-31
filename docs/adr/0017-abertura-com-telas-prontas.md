# 0017. Abertura do título com telas prontas na ROM

- Status: Aceito
- Data: 2026-12-31

## Contexto

A abertura do original é uma imagem só, que o chip de vídeo amplia e move. O Mega Drive não amplia imagens. Faltavam ao
porte os quatro textos, os três passeios pelo laboratório e o recuo do tanque até a cena inteira. Antes disso, sobravam 1,2 MB no
cartucho.

## Decisão

- Cada passeio é uma imagem já ampliada, que rola 1,5 px por quadro, como no original.
- O recuo são 55 telas inteiras prontas, uma a cada 7 quadros. Cada uma é montada numa parte escondida da memória de vídeo
  e aparece de uma vez.
- `scripts/build_opening.py` gera tudo a partir das medidas do Mesen e compacta com o LZ4W do SGDK. As linhas repetidas de
  cada tile são guardadas uma vez. As telas em movimento não usam o pontilhado da cena parada.
- A parte quieta da música do título fica em `res/far_music.res`, acima de `$200000`. É uma exceção à regra do
  [ADR 0016](0016-rom-de-ate-4-mb-com-o-save-por-cima.md): ela para antes da tela dos jogos, onde o save é lido.

## Alternativas

- Uma tela a cada 6 quadros, com o pontilhado e sem guardar as linhas uma vez: 625 KB em vez de 352 KB.
- Ampliar a imagem pela CPU: pela conta feita, daria poucos quadros por segundo e uma só paleta para a tela. Não foi testado.
- Escurecer a tela no lugar do recuo: não custa espaço, mas perde a cena mais marcante da abertura.

## Consequências

- A abertura ocupa 352 KB, e a música dela, 132 KB. Na ROM de teste, sobram 697 KB no cartucho.
- O recuo anda a 8,6 quadros por segundo; no original, a escala muda a cada 2 quadros.
- Se faltar espaço, `STEP`, no gerador, troca suavidade por tamanho.
