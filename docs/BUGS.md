# Defeitos e pendências conhecidas

Uma linha por defeito. Prioridade: **alta** (trava, perde quadro ou quebra o jogo),
**média** (diferença visível do original), **baixa** (detalhe ou cobertura de teste).
Ao corrigir, remova a linha e registre a correção no `CHANGELOG.md` e no `HISTORICO.md`.
Impressões de playtest do usuário também entram aqui.

| # | Prioridade | Defeito | Etapa | Origem |
|---|---|---|---|---|
| B47 | alta | Falta ligar o percurso inicial à Morph Ball, aos mísseis e às bombas nos locais originais. | B | Partida nova |
| B48 | média | A porta de entrada fica aberta após a travessia. | B | Playtest |
| B49 | média | Conferir apoio do Zoomer nas diagonais do poço oeste. | B | Captura do playtest |
| B50 | média | A rocha escura diante do céu perde detalhes. Comparar os tons com a ROM. | B | Captura do playtest |
| B51 | média | Na pausa, revisar a disposição dos equipamentos, as legendas e os ícones sobre o mapa com a tela do SNES. | B | Playtest |
| B5 | baixa | Oclusão da Samus nas bordas dos túneis: sem captura de validação em Crateria 2, nas portas verticais e em todas as poses | B | `HISTORICO.md`, Fase 7 |
| B45 | média | Na Crateria 10 faltam os efeitos ambientais. Conferir os tipos e a regeneração dos blocos e a travessia completa da sala. | B | Estado 9668 da ROM original |
| B6 | baixa | Portas sem sala de destino (oeste da Crateria 10, cinco portas da Crateria 4, fundo da Crateria 7 e leste da Crateria 8) abrem, mas não levam a lugar nenhum: as salas não existem no porte | Marco B | `HISTORICO.md`, 6.5 |
| B12 | baixa | Com o raio de gelo e o míssil selecionado, um inimigo congelado volta à cor normal (continua parado e sólido): o azul vem da PAL3, que o míssil ocupa | 4.4 | Escolha registrada em `HISTORICO.md`, 4.4 |
| B13 | baixa | Cores do gelo e da onda, desenho do tiro carregado, largura da onda e escolha dos sons são do porte; falta referência do original | 4.4 | `HISTORICO.md`, 4.4 |
| B18 | baixa | O Ripper sai marrom-rosado em vez de laranja: a PAL1 da `92FD` não tem entrada livre | 5.2 | ADR 0004 |
| B20 | média | A sala `93AA` guarda a bomba de força no original. A arma não existe no porte; no pedestal há um tanque de mísseis, e a sala reúne as melhorias provisórias | B | ROM original, itens da `93AA` |
| B23 | baixa | As cores da Yapping Maw na `92B3` são aproximadas (a PAL1 não tem entradas livres) | 5.2 | Disassembly público, ADR 0004 |
| B26 | baixa | Os tons intermediários do céu do Landing Site são misturas de dois pontos, um pouco mais azuis que o original, e nos relâmpagos as faixas escuras acendem pela metade | B | Precisão de cor do VDP |
| B32 | baixa | A abertura do título começa na cena final: faltam os textos em vermelho e os quatro passeios com zoom pelo laboratório (22 s no original) | 8.3 | `$8B:9CE1` a `$8B:9EB3` no disassembly público |
| B36 | baixa | O comportamento do Mellow, do Rio, do Sciser e do Kihunter vem do código do original, mas ainda não foi comparado em jogo com ele | B | Disassembly público |
| B43 | baixa | Pouca folga no quadro mais pesado de teste: giro atirando entre os Zoomers no fundo da Crateria 4 termina a 4 linhas do limite (eram 2). Nenhum quadro se perde | B | `PROFILE_10_LEFT_MIN` do smoke |
| B39 | baixa | Na água da Crateria 8, as linhas claras não passam sobre a rocha e o pilar | B | ADR 0010 |
| B40 | média | A ROM está perto do limite de 2 MB que o save impõe: sobram 309.832 bytes antes do alinhamento, medidos a cada compilação. As músicas em PCM são a maior parte | B | ADR 0003 e ADR 0008 |
