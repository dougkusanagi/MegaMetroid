# Defeitos e pendências conhecidas

Uma linha por defeito. Prioridade: **alta** (trava, perde quadro ou quebra o jogo),
**média** (diferença visível do original), **baixa** (detalhe ou cobertura de teste).
Ao corrigir, remova a linha e registre a correção no `CHANGELOG.md` e no `HISTORICO.md`.
Impressões de playtest do usuário também entram aqui.

| # | Prioridade | Defeito | Etapa | Origem |
|---|---|---|---|---|
| B64 | alta | A simulação aleatória de Brinstar perdeu um quadro isolado em 2.133 depois do recorte da luz na armadura. O teste específico do olho passou sem perdas | C | `RANDOM_3_MISSED` no BlastEm, 01/01/2027 |
| B5 | baixa | Oclusão da Samus nas bordas dos túneis: sem captura de validação em Crateria 2, nas portas verticais e em todas as poses | B | `HISTORICO.md`, Fase 7 |
| B45 | média | Na Crateria 10 faltam os efeitos ambientais. Conferir os tipos e a regeneração dos blocos e a travessia completa da sala. | B | Estado 9668 da ROM original |
| B6 | baixa | Portas sem sala de destino (oeste da Crateria 10, fundo da Crateria 7, leste da Crateria 8, três da Crateria 11, oeste da Crateria 13, oeste da Crateria 16, oeste da Brinstar 1 e leste da Brinstar 2) abrem, mas não levam a lugar nenhum: as salas não existem no porte | Marco B | `HISTORICO.md`, 6.5 |
| B52 | baixa | Na Crateria 11 faltam os dez insetos decorativos, o estado depois que Zebes acorda (outras cores e onze Piratas do Espaço), a fuga e as portas cinza e amarela | B | Estados `96D1`, `96EB` e `9705` da ROM original |
| B53 | baixa | A cápsula da Crateria 12 grava, mostra Samus de frente e toca o som, mas não tem a animação de luz do original | B | Sala `93D5` |
| B57 | baixa | Na Brinstar 1, a armadura usa tons aproximados sem a pulsação da luz. Rostos e tiros continuam sem luz. A mira e o fundo podem atrasar durante a montagem do cone. Falta o estado depois que Zebes acorda, sem o olho e com inimigos | C | Objetos `EA7F` e `E6BF` da ROM original e teste no BlastEm de 01/01/2027 |
| B61 | baixa | Na nave faltam a descida no começo do jogo, a pergunta antes de salvar, as luzes piscando e o leve balanço | B | Funções `A2:A80C` a `A2:ABC7` da ROM original |
| B62 | baixa | O míssil que acerta a porta vermelha sem abri-la não tem o som do original (biblioteca 3, número 9) | B | Objeto `84:C88A` da ROM original |
| B63 | média | Sobram 600.064 bytes na ROM. As músicas em PCM ocupam 1,94 MB, mais da metade do que está em uso. Cada região nova com música em PCM gasta perto de 550 KB. Antes de Norfair é preciso passar a música para FM ou outro formato menor, ou usar um cartucho maior | B | `HISTORICO.md`, 01/01/2027 |
| B58 | baixa | Na luta contra o Bomb Torizo, algumas linhas passam de 16 sprites e um membro perde linhas. O teste de 2.400 quadros perdeu um quadro antes e depois da mudança na luz do olho. Faltam os pingos soltos no começo de alguns ataques e a comparação em jogo com o original | B | `HISTORICO.md`, 29/12/2026 e 01/01/2027, e ADR 0013 |
| B55 | baixa | Nas salas novas faltam os dez insetos decorativos da 17 e o estado dela depois que Zebes acorda. Os Zoomers da 16 são mais lentos que os do original. A porta cinza da 17 é azul | B | Salas `9A44`, `975C` e `990D` |
| B12 | baixa | Com o raio de gelo e o míssil selecionado, um inimigo congelado volta à cor normal (continua parado e sólido): o azul vem da PAL3, que o míssil ocupa | 4.4 | Escolha registrada em `HISTORICO.md`, 4.4 |
| B13 | baixa | Cores do gelo e da onda, desenho do tiro carregado, largura da onda e escolha dos sons são do porte; falta referência do original | 4.4 | `HISTORICO.md`, 4.4 |
| B18 | baixa | O Ripper sai marrom-rosado em vez de laranja: a PAL1 da `92FD` não tem entrada livre | 5.2 | ADR 0004 |
| B20 | média | A sala `93AA` guarda a bomba de força no original. A arma não existe no porte; no pedestal há um tanque de mísseis, e a sala reúne as melhorias provisórias | B | ROM original, itens da `93AA` |
| B23 | baixa | As cores da Yapping Maw na `92B3` são aproximadas (a PAL1 não tem entradas livres) | 5.2 | Disassembly público, ADR 0004 |
| B26 | baixa | Os tons intermediários do céu do Landing Site são misturas de dois pontos, um pouco mais azuis que o original, e nos relâmpagos as faixas escuras acendem pela metade | B | Precisão de cor do VDP |
| B36 | baixa | O comportamento do Mellow, do Rio, do Sciser e do Kihunter vem do código do original, mas ainda não foi comparado em jogo com ele | B | Disassembly público |
| B43 | baixa | Pouca folga no quadro mais pesado de teste: pulos e tiros entre os Zoomers no fundo da Crateria 4 terminam a 3 linhas do limite, sem perder quadro. Na simulação aleatória, duas das quatro partidas perdem um quadro cada | B | `PROFILE_11_LEFT_MIN` do smoke |
| B39 | baixa | Na água da Crateria 8, as linhas claras não passam sobre a rocha e o pilar | B | ADR 0010 |
| B59 | baixa | Na pausa falta a caixa RESERVA (os tanques de reserva não existem no porte). O botão TIRA/LIGA e a linha com o nome do item são do porte | B | `HISTORICO.md`, 29/12/2026 |
| B60 | baixa | O fluxo padrão passou sob carga, inclusive nas capturas. Com `--gdb` explícito, ainda falta isolar o erro intermitente `Invalid hex digit 111` na conexão sob saturação da CPU. | B | `HISTORICO.md`, 31/12/2026 |
