# Defeitos e pendências conhecidas

Uma linha por defeito. Prioridade: **alta** (trava, perde quadro ou quebra o jogo),
**média** (diferença visível do original), **baixa** (detalhe ou cobertura de teste).
Ao corrigir, remova a linha e registre a correção no `CHANGELOG.md` e no `HISTORICO.md`.
Impressões de playtest do usuário também entram aqui.

| # | Prioridade | Defeito | Etapa | Origem |
|---|---|---|---|---|
| B47 | alta | A Morph Ball fica em Brinstar, que ainda não existe. Numa partida nova, não se alcançam as Crateria 12, 14, 15 e 16, nem os túneis das 13 e 17. Até lá, use a ROM de teste com itens. | B | Partida nova |
| B51 | média | Na pausa, revisar a disposição dos equipamentos, as legendas e os ícones sobre o mapa com a tela do SNES. | B | Playtest |
| B5 | baixa | Oclusão da Samus nas bordas dos túneis: sem captura de validação em Crateria 2, nas portas verticais e em todas as poses | B | `HISTORICO.md`, Fase 7 |
| B45 | média | Na Crateria 10 faltam os efeitos ambientais. Conferir os tipos e a regeneração dos blocos e a travessia completa da sala. | B | Estado 9668 da ROM original |
| B6 | baixa | Portas sem sala de destino (oeste da Crateria 10, fundo da Crateria 7, leste da Crateria 8, três da Crateria 11, oeste da Crateria 13 e oeste da Crateria 16) abrem, mas não levam a lugar nenhum: as salas não existem no porte | Marco B | `HISTORICO.md`, 6.5 |
| B52 | baixa | Na Crateria 11 faltam os dez insetos decorativos, o estado depois que Zebes acorda (outras cores e onze Piratas do Espaço), a fuga e as portas cinza e amarela | B | Estados `96D1`, `96EB` e `9705` da ROM original |
| B53 | média | O elevador da Crateria 18 não se move. A estação de salvar da Crateria 12 não tem os efeitos da cápsula e recarrega energia e munição, o que o original não faz | B | Salas `97B5` e `93D5` |
| B54 | média | Falta o Bomb Torizo na Crateria 15: as bombas estão soltas no chão, sem a estátua e sem a luta | B | Sala `9804` |
| B55 | baixa | Nas salas novas faltam os seis blocos com rosto da Crateria 13 (`EA7F`), os dez insetos decorativos da 17 e o estado dela depois que Zebes acorda. Os Zoomers da 16 são mais lentos que os do original. As portas cinza da 15 e da 17 são azuis | B | Salas `9A44`, `975C`, `990D` e `9804` |
| B12 | baixa | Com o raio de gelo e o míssil selecionado, um inimigo congelado volta à cor normal (continua parado e sólido): o azul vem da PAL3, que o míssil ocupa | 4.4 | Escolha registrada em `HISTORICO.md`, 4.4 |
| B13 | baixa | Cores do gelo e da onda, desenho do tiro carregado, largura da onda e escolha dos sons são do porte; falta referência do original | 4.4 | `HISTORICO.md`, 4.4 |
| B18 | baixa | O Ripper sai marrom-rosado em vez de laranja: a PAL1 da `92FD` não tem entrada livre | 5.2 | ADR 0004 |
| B20 | média | A sala `93AA` guarda a bomba de força no original. A arma não existe no porte; no pedestal há um tanque de mísseis, e a sala reúne as melhorias provisórias | B | ROM original, itens da `93AA` |
| B23 | baixa | As cores da Yapping Maw na `92B3` são aproximadas (a PAL1 não tem entradas livres) | 5.2 | Disassembly público, ADR 0004 |
| B26 | baixa | Os tons intermediários do céu do Landing Site são misturas de dois pontos, um pouco mais azuis que o original, e nos relâmpagos as faixas escuras acendem pela metade | B | Precisão de cor do VDP |
| B32 | baixa | A abertura do título começa na cena final: faltam os textos em vermelho e os quatro passeios com zoom pelo laboratório (22 s no original) | 8.3 | `$8B:9CE1` a `$8B:9EB3` no disassembly público |
| B36 | baixa | O comportamento do Mellow, do Rio, do Sciser e do Kihunter vem do código do original, mas ainda não foi comparado em jogo com ele | B | Disassembly público |
| B43 | baixa | Pouca folga no quadro mais pesado de teste: pulos e tiros entre os Zoomers no fundo da Crateria 4 terminam a 6 linhas do limite. Nenhum quadro se perde | B | `PROFILE_11_LEFT_MIN` do smoke |
| B39 | baixa | Na água da Crateria 8, as linhas claras não passam sobre a rocha e o pilar | B | ADR 0010 |
| B40 | média | A ROM está perto do limite de 2 MB que o save impõe: sobram 152.464 bytes antes do alinhamento, medidos a cada compilação. As músicas em PCM são a maior parte | B | ADR 0003 e ADR 0008 |
