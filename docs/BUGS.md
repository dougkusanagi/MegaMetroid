# Defeitos e pendências conhecidas

Uma linha por defeito. Prioridade: **alta** (trava, perde quadro ou quebra o jogo),
**média** (diferença visível do original), **baixa** (detalhe ou cobertura de teste).
Ao corrigir, remova a linha e registre a correção no `CHANGELOG.md` e no `HISTORICO.md`.
Impressões de playtest do usuário também entram aqui.

| # | Prioridade | Defeito | Etapa | Origem |
|---|---|---|---|---|
| B5 | baixa | Oclusão da Samus nas bordas dos túneis: sem captura de validação em Crateria 2, nas portas verticais e em todas as poses | B | `HISTORICO.md`, Fase 7 |
| B45 | média | Na Crateria 10 faltam os efeitos ambientais. Conferir os tipos e a regeneração dos blocos e a travessia completa da sala. | B | Estado 9668 da ROM original |
| B6 | baixa | Portas sem sala de destino (oeste da Crateria 10, fundo da Crateria 7, leste da Crateria 8, três da Crateria 11, oeste da Crateria 13, oeste da Crateria 16, oeste da Brinstar 1 e leste da Brinstar 2) abrem, mas não levam a lugar nenhum: as salas não existem no porte | Marco B | `HISTORICO.md`, 6.5 |
| B52 | baixa | Na Crateria 11 faltam os dez insetos decorativos, o estado depois que Zebes acorda (outras cores e onze Piratas do Espaço), a fuga e as portas cinza e amarela | B | Estados `96D1`, `96EB` e `9705` da ROM original |
| B53 | baixa | A cápsula da Crateria 12 grava, mostra Samus de frente e toca o som, mas não tem a animação de luz do original | B | Sala `93D5` |
| B56 | média | Em Brinstar continua a música de Crateria. A faixa do original (conjunto 6, faixa 7) pede 442 KB em meia taxa e não cabe na folga da ROM. Pelo mesmo motivo, a luta com o Bomb Torizo não tem a música do chefe | C | ADR 0003, ADR 0008 e B40 |
| B57 | baixa | Em Brinstar e na Crateria 13, os rostos de pedra não viram para Samus, e o olho da Brinstar 1 não a segue nem emite o feixe depois da Morph Ball | C | Objetos `EA7F` e `E6BF` da ROM original |
| B58 | baixa | Bomb Torizo: o clarão do dano pinta só parte do corpo; em poucos quadros uma linha passa de 16 sprites e um membro perde linhas; faltam a baba, os pingos e a poeira do original; solta 8 prêmios, não 16. Falta comparar a luta em jogo com o original | B | `HISTORICO.md`, 28/12/2026, e ADR 0013 |
| B55 | baixa | Nas salas novas faltam os dez insetos decorativos da 17 e o estado dela depois que Zebes acorda. Os Zoomers da 16 são mais lentos que os do original. A porta cinza da 17 é azul | B | Salas `9A44`, `975C` e `990D` |
| B12 | baixa | Com o raio de gelo e o míssil selecionado, um inimigo congelado volta à cor normal (continua parado e sólido): o azul vem da PAL3, que o míssil ocupa | 4.4 | Escolha registrada em `HISTORICO.md`, 4.4 |
| B13 | baixa | Cores do gelo e da onda, desenho do tiro carregado, largura da onda e escolha dos sons são do porte; falta referência do original | 4.4 | `HISTORICO.md`, 4.4 |
| B18 | baixa | O Ripper sai marrom-rosado em vez de laranja: a PAL1 da `92FD` não tem entrada livre | 5.2 | ADR 0004 |
| B20 | média | A sala `93AA` guarda a bomba de força no original. A arma não existe no porte; no pedestal há um tanque de mísseis, e a sala reúne as melhorias provisórias | B | ROM original, itens da `93AA` |
| B23 | baixa | As cores da Yapping Maw na `92B3` são aproximadas (a PAL1 não tem entradas livres) | 5.2 | Disassembly público, ADR 0004 |
| B26 | baixa | Os tons intermediários do céu do Landing Site são misturas de dois pontos, um pouco mais azuis que o original, e nos relâmpagos as faixas escuras acendem pela metade | B | Precisão de cor do VDP |
| B32 | baixa | A abertura do título começa na cena final: faltam os textos em vermelho e os quatro passeios com zoom pelo laboratório (22 s no original) | 8.3 | `$8B:9CE1` a `$8B:9EB3` no disassembly público |
| B36 | baixa | O comportamento do Mellow, do Rio, do Sciser e do Kihunter vem do código do original, mas ainda não foi comparado em jogo com ele | B | Disassembly público |
| B43 | baixa | Pouca folga no quadro mais pesado de teste: pulos e tiros entre os Zoomers no fundo da Crateria 4 terminam a 7 linhas do limite. Nenhum quadro se perde | B | `PROFILE_11_LEFT_MIN` do smoke |
| B39 | baixa | Na água da Crateria 8, as linhas claras não passam sobre a rocha e o pilar | B | ADR 0010 |
| B59 | baixa | Na pausa faltam a caixa RESERVA (os tanques de reserva não existem no porte), o brilho do botão apertado e as setas animadas do mapa. O botão TIRA/LIGA e a linha com o nome do item são do porte | B | `HISTORICO.md`, 29/12/2026 |
| B40 | média | A ROM está perto do limite de 2 MB que o save impõe: sobram 151.740 bytes antes do alinhamento, medidos a cada compilação. As músicas em PCM são a maior parte | B | ADR 0003 e ADR 0008 |
