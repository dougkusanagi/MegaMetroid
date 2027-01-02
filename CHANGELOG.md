# Histórico de alterações

Registro das mudanças entregues, em ordem cronológica inversa. Cada entrada usa
data e hora com fuso explícito (`America/Sao_Paulo`, UTC−03:00), descreve o efeito
no jogo e informa a validação realizada. Novas entregas são acrescentadas neste
mesmo arquivo; não se cria um arquivo por commit. As categorias são **Adicionado**,
**Melhorado**, **Corrigido** e **Removido**, usadas quando aplicáveis.

O registro detalhado começa em 18/10/2026. A entrada anterior abaixo foi
reconstituída do commit indicado; o histórico anterior completo permanece no Git
(`git log`) e as entregas por etapa estão em [docs/PLANO.md](docs/PLANO.md).

## 2027-01-01 21:50:00 -03:00 (America/Sao_Paulo) — Música de Brinstar no chip de som

**Melhorado** — A música de Brinstar toca no chip de som do Mega Drive, no lugar da gravação. Tem menos chiado e toca mais alta. O jogo ocupa 520.704 bytes a menos, e o espaço livre passa de 600.064 para 1.120.768 bytes. O começo das notas é um pouco mais macio que no original.

**Validação** — Suíte local e 20 grupos do BlastEm aprovados. Som gravado da saída do BlastEm e comparado com o original: andamento e repetição certos, e ruído menor que o da gravação nas três faixas medidas. Timbre aprovado de ouvido pelo usuário.

## 2027-01-01 20:27:00 -03:00 (America/Sao_Paulo) — Mais espaço livre no cartucho

**Melhorado** — O jogo ocupa 72.960 bytes a menos, sem mudar imagem, som nem comportamento. O espaço livre passa de 527.104 para 600.064 bytes. A abertura do título cai de 426.480 para 382.470 bytes. Saem quatro drivers de som que o jogo nunca usava. As linhas de colisão e os fundos repetidos entre salas ocupam menos.

**Validação** — Suíte local e 20 grupos do BlastEm aprovados. As 14 telas capturadas do título, da abertura e dos menus são idênticas às da versão anterior, pixel a pixel. A abertura não perde quadros.

## 2027-01-01 19:38:00 -03:00 (America/Sao_Paulo) — Luz do olho ocupa menos cartucho

**Melhorado** — Os dados da luz do olho de Brinstar caem de 122.994 para 78.894 bytes, menos do que ocupavam antes da luz na armadura (81.210). A imagem é a mesma nas cenas conferidas. Em movimento, o cone troca de desenho cerca de 10% menos vezes.

**Validação** — Suíte local e 20 grupos do BlastEm aprovados. Nenhum quadro perdido nos 420 do teste do olho e um em 2.133 na simulação aleatória de Brinstar, como antes.

## 2027-01-01 19:18:00 -03:00 (America/Sao_Paulo) — Luz do olho na armadura

**Melhorado** — A luz do olho de Brinstar clareia só a parte da armadura que está dentro do cone. Antes, Samus clareava por inteiro. O brilho da armadura é fixo e não acompanha a pulsação do cone. O efeito ocupa mais 41.784 bytes no cartucho.

**Validação** — Suíte local e 20 grupos do BlastEm aprovados. Nos dois instantes conferidos, todos os pixels da armadura têm a cor esperada dentro e fora da luz. Nenhum quadro perdido nos 420 do teste do olho; um em 2.133 na simulação aleatória de Brinstar, que antes não perdia nenhum. [Antes e depois](docs/screenshots/brinstar-olho/armadura.webp).

## 2027-01-01 17:51:00 -03:00 (America/Sao_Paulo) — Luz do olho de Brinstar

**Corrigido** — O fundo dentro da luz permanece alinhado com a caverna durante o salto vertical.

**Melhorado** — A mira passa de 46 para 91 direções. O efeito libera 53.504 bytes no cartucho e 14 tiles na memória de vídeo. A montagem usa mais CPU.

**Validação** — Suíte local e 20 grupos do BlastEm aprovados. Nenhum quadro perdido nos 420 do teste do olho. Os 4.476 pixels conferidos no salto coincidem com o cenário. [Comparação visual](docs/screenshots/brinstar-olho/cone-em-movimento.webp).

## 2026-12-31 22:30:00 -03:00 (America/Sao_Paulo) — Ritmo da abertura

**Corrigido** — A música da abertura começa antes da primeira letra, como no original. Ela entrava 3,8 s depois. O começo, muito baixo, ficou mais audível, e a virada coincide com o letreiro.

**Melhorado** — O recuo do tanque até a cena inteira troca de imagem de 10 a 15 vezes por segundo, em vez de 8,6.

**Validação** — Suíte local e 20 grupos no BlastEm, sem quadro perdido nos trechos em movimento da abertura. O som não foi ouvido.

## 2026-12-31 22:27:00 -03:00 (America/Sao_Paulo) — Aviso de jogo salvo na nave

**Removido** — A nave não mostra mais "JOGO SALVO": Samus voltar ao topo já indica o fim. O som continua, e uma falha ao gravar ainda aparece na tela.

**Validação** — Suíte local e 20 grupos no BlastEm.

## 2026-12-31 16:50:00 -03:00 (America/Sao_Paulo) — Entrar e sair da nave

**Adicionado** — Num jogo novo, Samus sai de dentro da nave, e o jogo já fica salvo. **↓** na escotilha faz Samus entrar: a nave recarrega energia e munição aos poucos, salva e a devolve ao topo, com os tempos e os sons do original.

**Validação** — Suíte local e 20 grupos no BlastEm, sem quadro perdido fora da gravação. O som não foi ouvido. [Capturas](docs/screenshots/portas-e-nave/nave.webp).

## 2026-12-31 16:45:00 -03:00 (America/Sao_Paulo) — Portas vermelhas

**Corrigido** — As portas que pedem mísseis agora são vermelhas e piscam a cada acerto. Depois de abertas, ficam azuis, abrem com qualquer tiro, e o save guarda isso. Os saves antigos continuam válidos, com essas portas fechadas.

**Validação** — Suíte local e 20 grupos no BlastEm. [Capturas](docs/screenshots/portas-e-nave/portas-vermelhas.webp).

## 2026-12-31 15:53:27 -03:00 (America/Sao_Paulo) — A luz do olho de Brinstar

**Melhorado** — A luz do olho agora clareia o cenário e Samus, como no original, em vez de cobri-los com pontos amarelos. Ela vai mais longe e acende e apaga aos poucos.

**Validação** — Suíte local e 20 grupos no BlastEm. Na cena do olho, nenhum quadro perdido e um terço a menos de dados por quadro no pico. Na captura, os pixels do cone são iguais à soma de cores calculada; não houve comparação em jogo com o original. [Antes e depois](docs/screenshots/brinstar-olho/luz-do-olho.webp).

## 2026-12-31 14:46:49 -03:00 (America/Sao_Paulo) — Os rostos e o olho de Brinstar

**Adicionado** — Depois da Morph Ball, os rostos de pedra de Brinstar e da Crateria 13 brilham em vermelho, e os quatro da Brinstar 1 viram para Samus. O olho da Brinstar 1 acorda, segue Samus e joga nela um feixe de luz, com o som do original.

**Corrigido** — O olho fechado olhava para a parede. Agora olha para a sala, como no original.

**Validação** — Suíte local e 20 grupos no BlastEm, sem quadro perdido na cena do olho. O som não foi ouvido. [Capturas](docs/screenshots/brinstar-olho/antes-e-depois-da-morph-ball.webp).

## 2026-12-31 14:13:48 -03:00 (America/Sao_Paulo) — Modos de teste no BlastEm

**Adicionado** — Modos rápido, direcionado pelas alterações locais e completo com capturas. Uma nova verificação confere os grupos da ROM, os perfis e as simulações aleatórias.

**Melhorado** — O teste ajusta o paralelismo pela CPU e memória disponíveis, reduz o trabalho da janela oculta e agrupa envios GDB. A simulação de Brinstar roda separada da travessia.

**Validação** — Núcleo aprovado. Execução rápida em 17,9 s e completa em 97,6 s no BlastEm, além da reconstrução das 70 cenas. Os PNGs coincidiram com os anteriores.

## 2026-12-31 13:41:01 -03:00 (America/Sao_Paulo) — Capturas no BlastEm sob carga

**Melhorado** — As capturas usam o protocolo GDB direto e verificam a sequência da VRAM. O teste de sprites roda separado das cenas para reduzir o tempo de cada sessão.

**Validação** — Núcleo e 19 grupos no BlastEm com 70 cenas, dois emuladores e limite de 120 s por sessão. Os grupos 1, 64 e 65536 também passaram com o GDB externo opcional.

## 2026-12-31 05:20:00 -03:00 (America/Sao_Paulo) — A abertura completa e os menus nas cores do original

**Adicionado** — O jogo começa com a abertura do original: os textos em vermelho, os três passeios pelo laboratório e o recuo do tanque até a cena do título, com a parte quieta da música. Dura 24 segundos, e qualquer botão de ação a pula. Quem volta da tela dos jogos vai direto ao título.

**Adicionado** — No TESTE DE SOM, segurar **←** ou **→** percorre a lista.

**Corrigido** — O planeta dos menus voltou às cores do original. Ele estava apagado, esverdeado e sem a metade de baixo.

**Melhorado** — A moldura dos títulos tem a margem do original. O aviso de projeto de fã usa letras menores e não cobre mais o cenário.

**Validação** — Suíte local e 18 grupos no BlastEm, sem quadro perdido na abertura. O som não foi ouvido, nem a ROM testada num console. [Original e porte](docs/screenshots/titulo-abertura/abertura.webp), [antes e depois](docs/screenshots/titulo-abertura/antes-e-depois.webp) e [ADR 0017](docs/adr/0017-abertura-com-telas-prontas.md).

## 2026-12-31 03:38:45 -03:00 (America/Sao_Paulo) — Leitura do título e dos menus

**Melhorado** — “APERTE START” usa letras maiores. Os espaços vazios mostram “NOVO JOGO” na seleção e “LIVRE” nas operações de arquivo. Só jogos gravados exibem o tempo. O planeta ficou menos claro atrás dos textos.

**Validação** — Suíte local, 18 grupos no BlastEm e comparação das oito telas por leitura da memória de vídeo.

## 2026-12-31 03:28:34 -03:00 (America/Sao_Paulo) — Teste independente dos menus

**Melhorado** — O teste dos menus captura as oito telas sem carregar os demais grupos. A compilação repetida reaproveita a ligação quando os arquivos conferem.

**Corrigido** — No Windows, o BlastEm gravava áudio no disco. Agora a saída vai para o dispositivo nulo.

**Validação** — Suíte local, 18 sessões do BlastEm via GDB e captura isolada dos menus.

## 2026-12-31 03:18:24 -03:00 (America/Sao_Paulo) — Proteção dos jogos gravados

**Corrigido** — B cancela a cópia ou exclusão mesmo quando outro botão confirma no mesmo quadro.

**Validação** — Suíte local e ROM completa no BlastEm via GDB. O teste releu os dois jogos na SRAM após cancelar.

## 2026-12-29 23:43:26 −03:00 (America/Sao_Paulo) — Cores do elevador, setas do mapa e efeitos do Bomb Torizo

**Corrigido** — A plataforma do elevador tem as cores do original: marrom, e depois ouro, amarelo e lilás. Ela usava as cores do traje de Samus, com vermelho e creme.

**Adicionado** — Na pausa, setas amarelas piscam nos lados em que o mapa continua, e o botão apertado acende.

**Melhorado** — O Bomb Torizo fica branco por inteiro quando é atingido. Com a barriga aberta, ele pinga, e os pingos respingam no chão. A poeira do pouso sobe. Ao morrer, ele solta até 16 prêmios (eram 8).

**Corrigido** — A barra de status espera um quadro mais leve para ser desenhada. Isso evita um quadro perdido na sala com doze Mellows.

A suíte local e os dezoito grupos do BlastEm passaram. [Detalhes](docs/HISTORICO.md#29122026--cores-do-elevador-setas-do-mapa-e-efeitos-do-bomb-torizo), [plataforma](docs/capturas/2026-12-29-plataforma-do-elevador.png), [pausa](docs/capturas/2026-12-29-pausa-setas-e-botao.png) e [chefe](docs/capturas/2026-12-29-torizo-antes-e-depois.png).

## 2026-12-29 21:30:00 −03:00 (America/Sao_Paulo) — As músicas de Brinstar, do chefe e da caverna

**Adicionado** — Brinstar tem a sua música. A luta com o Bomb Torizo começa com a música do chefe e, no fim, volta a da caverna, que também toca no elevador depois da Morph Ball e dos mísseis. As três estão no TESTE DE SOM.

**Melhorado** — A ROM pode ter até 4 MB (o limite era 2 MB). Ela tem 3 MB, com 1,2 MB livre. Os jogos salvos continuam válidos.

A suíte local e os dezoito grupos do BlastEm passaram. Não foi testado num console. [Detalhes](docs/HISTORICO.md#29122026--rom-de-até-4-mb-e-as-músicas-das-salas) e [ADR 0016](docs/adr/0016-rom-de-ate-4-mb-com-o-save-por-cima.md).

## 2026-12-29 20:15:00 −03:00 (America/Sao_Paulo) — Título, menus e pausa como no original

**Adicionado** — Tela DADOS DA SAMUS, com três jogos salvos. Cada um mostra a energia, os tanques e o tempo de jogo, e pode ser copiado ou apagado, com confirmação. Um save de uma versão anterior aparece em SAMUS A.

**Melhorado** — O título mostra só a cena e APERTE START. O teste de som e o fim de jogo têm a moldura, o planeta Zebes, as letras e o cursor em forma de míssil do original. Os textos dessas telas têm acentos.

**Melhorado** — Na pausa, as caixas, a moldura, a grade e os botões seguem o original. No mapa, colchetes marcam a posição de Samus, e um ícone mostra a nave.

**Melhorado** — A colisão das salas ocupa menos da metade da ROM que ocupava. Sobram 151.740 bytes (eram 64.688).

A suíte local e os dezoito grupos do BlastEm passaram. A gravação não foi testada num console. [Detalhes](docs/HISTORICO.md#29122026--título-menus-e-pausa-no-estilo-do-original), [título e menus](docs/capturas/2026-12-29-titulo-e-menus-antes-e-depois.png), [os três jogos](docs/capturas/2026-12-29-dados-da-samus.png), [pausa](docs/capturas/2026-12-29-pausa-antes-e-depois.png), [ADR 0014](docs/adr/0014-tres-jogos-salvos-com-tempo.md) e [ADR 0015](docs/adr/0015-colisao-com-linhas-repetidas-uma-vez.md).

## 2026-12-28 21:30:00 −03:00 (America/Sao_Paulo) — A luta com o Bomb Torizo

**Adicionado** — As bombas da Crateria 15 estão na mão da estátua Chozo. Ao pegá-las, a porta tranca e fica cinza, a estátua se desfaz e o Bomb Torizo acorda. Ele anda, salta, cospe esferas, lança ondas e usa a garra. Com pouca vida, a barriga abre; depois, ele perde a cabeça. Ao morrer, solta prêmios e a porta destranca.

**Adicionado** — Três sons do original para a luta, também no TESTE DE SOM.

A suíte local e as dezessete sessões do BlastEm passaram. Em 2.400 quadros de luta, um se perdeu. Ainda faltam a música do chefe, por falta de espaço na ROM (sobram 64.688 bytes), e alguns efeitos. [Detalhes](docs/HISTORICO.md#28122026--estátua-chozo-e-bomb-torizo-na-crateria-15), [antes e depois](docs/capturas/2026-12-28-bombas-antes-e-depois.png), [a luta](docs/capturas/2026-12-28-bomb-torizo.png) e [ADR 0013](docs/adr/0013-chefe-montado-por-partes.md).

## 2026-12-27 23:10:00 −03:00 (America/Sao_Paulo) — O elevador desce até Brinstar

**Adicionado** — O elevador da Crateria 18 funciona. Fique na plataforma e aperte **↓** para descer ou **↑** para voltar. Samus fica de frente durante a viagem, na velocidade do original, com o som dele.

**Adicionado** — Três salas de Brinstar, com arte, fundo, colisão e itens lidos da ROM original:

- Brinstar 1 (`9E9F`): fim do elevador e a Morph Ball.
- Brinstar 2 (`9F11`): sala dos blocos que quebram com tiro.
- Brinstar 3 (`A107`): estátua Chozo com os primeiros mísseis.

**Adicionado** — O minimapa e a pausa mostram o mapa de Brinstar quando Samus está lá.

**Adicionado** — Os seis blocos com rosto da Crateria 13.

**Melhorado** — A cápsula da Crateria 12 mostra Samus de frente, toca o som do original e não recarrega mais energia nem munição. O jogo salvo guarda os valores do momento. Jogos salvos antigos continuam válidos. A nave ainda recarrega.

**Melhorado** — A ROM perdeu imagens repetidas das salas. Mesmo com as salas novas, sobram 118.460 bytes.

A suíte local e as dezesseis sessões do BlastEm passaram, sem quadros perdidos. Uma delas faz o trajeto de ida e volta: elevador, Morph Ball, blocos, mísseis. Ainda falta a música de Brinstar: a de Crateria continua tocando. [Detalhes](docs/HISTORICO.md#27122026--elevador-e-primeiras-salas-de-brinstar), [antes e depois](docs/capturas/2026-12-27-elevador-antes-e-depois.png), [salas novas](docs/capturas/2026-12-27-brinstar.png) e [ADR 0012](docs/adr/0012-save-com-energia-e-duas-regioes.md).

## 2026-12-27 22:21:51 −03:00 (America/Sao_Paulo) — Teste de som, giro no ritmo certo e inimigo constante nas rampas

**Adicionado** — Opção TESTE DE SOM no título. Toca as quatro músicas e os 37 efeitos que estão na ROM.

**Corrigido** — O salto girando parecia lento: cada desenho durava 5 quadros. Agora dura 4 no primeiro e depois 3 e 2 alternados, como medido no original. Uma volta leva 20 quadros, em vez de 40.

**Corrigido** — O Zoomer dobrava a velocidade ao subir uma rampa para a esquerda. Agora ele anda no mesmo ritmo nos dois sentidos, no chão e no teto, e não acelera na diagonal.

**Corrigido** — O item de míssil trocava de paleta a cada 5 quadros e tinha a ponta cortada. O desenho novo, próprio do porte, usa uma só paleta e um brilho que desce pelo corpo.

A suíte local e as quinze sessões do BlastEm passaram, sem quadros perdidos, com oito cenários novos de corrida com salto girando. [Detalhes](docs/HISTORICO.md#27122026--teste-de-som-giro-rampas-e-item-de-míssil), [item de míssil](docs/capturas/2026-12-27-item-de-missil.png) e [teste de som](docs/capturas/2026-12-27-teste-de-som.png).

## 2026-12-27 00:15:00 −03:00 (America/Sao_Paulo) — Sete salas novas e as portas da Crateria 4

**Adicionado** — Sete salas de Crateria, com arte, fundo, colisão e itens lidos da ROM original. As sete portas da Crateria 4 agora têm destino, e o fundo da Crateria 11 leva até o elevador de Brinstar:

- Crateria 12 (`93D5`): estação de salvar. Segure **↓** dentro da cápsula.
- Crateria 13 (`9A44`): túnel da bola, com blocos de bomba.
- Crateria 14 (`9879`): corredor com doze Mellows. A porta vermelha do fundo pede mísseis.
- Crateria 15 (`9804`): sala das bombas, ainda sem o chefe.
- Crateria 16 (`990D`): ladeira com três Wavers, seis Zoomers e um tanque de energia.
- Crateria 17 (`975C`): antiga sala da Mother Brain, com um tanque de mísseis no fosso.
- Crateria 18 (`97B5`): elevador de Brinstar, ainda parado.

**Adicionado** — ROM de teste `MegaMetroid-com-itens.bin`, que começa com a Morph Ball, as bombas e dez mísseis. Sem eles, três das sete salas ficam fora de alcance numa partida nova.

**Melhorado** — Os Mellows de uma sala dividem os mesmos desenhos na memória de vídeo. Doze deles juntos não perdem quadros; antes, perdiam cerca de 20 em 300.

A suíte local e as catorze sessões do BlastEm passaram, sem quadros perdidos nas salas novas. [Detalhes](docs/HISTORICO.md#27122026--sete-salas-a-partir-da-crateria-4) e [comparação com o original](docs/capturas/crateria-12-a-18.png).

## 2026-12-26 23:58:00 −03:00 (America/Sao_Paulo) — Crateria 11, o grande poço

**Adicionado** — Crateria 11 (`96BA`), o poço de nove telas de altura abaixo da Crateria 4. A arte, o fundo, a colisão, as plataformas e as paredes que a bomba quebra vêm da ROM original. A porta do piso da Crateria 4 leva até lá.

**Melhorado** — Nas portas de piso e de teto, a queda ou o pulo da Samus continua do outro lado, na mesma posição da abertura. Ao subir, ela para em cima da porta, que fecha sob os pés.

A suíte local e as treze sessões do BlastEm passaram, sem quadros perdidos na sala nova. [Detalhes](docs/HISTORICO.md#26122026--crateria-11-o-grande-poço) e [comparação com o original](docs/capturas/crateria-11.png).

## 2026-12-26 23:50:00 −03:00 (America/Sao_Paulo) — Câmera sem trancos e bichos sem piscar

**Corrigido** — A tela não congela mais no lado esquerdo do Landing Site. A câmera pulava até 176 pixels de uma vez perto das duas portas e o jogo parava por quatro quadros. Agora ela desliza. O mesmo vale para os poços da Crateria 4.

**Corrigido** — O Zoomer não pisca mais ao descer rampas: ele alternava entre o chão e a parede a cada três ou quatro quadros.

**Melhorado** — Menos picos de processamento ao atirar perto de paredes, quando inimigos entram na tela e quando a barra de energia muda.

**Adicionado** — O teste da ROM também joga ao acaso nas dez salas e reprova trancos que os cenários fixos não alcançam.

A suíte local e as treze sessões do BlastEm passaram. [Detalhes e captura](docs/HISTORICO.md#26122026--câmera-sem-trancos-e-zoomer-sem-piscar).

## 2026-12-26 23:35:00 −03:00 (America/Sao_Paulo) — Desempenho no poço oeste e ajustes do playtest

**Melhorado** — O poço oeste de Crateria roda sem perder quadros. No teste mais pesado, com pulos e tiros entre os Zoomers, eram 10 quadros perdidos em 300. As demais salas ganharam folga.

**Melhorado** — A rocha escura do Landing Site usa azul e ardósia, com o relevo visível.

**Corrigido** — O Zoomer se apoia nas rampas e nos tetos inclinados, em vez de flutuar ao lado deles.

**Removido** — Dicas no topo da tela que ensinavam a abrir portas e a usar a nave.

A suíte local e as onze sessões do BlastEm passaram; os 20 cenários de desempenho não perderam quadros. [Detalhes e capturas](docs/HISTORICO.md#26122026--desempenho-no-poço-oeste).

## 2026-12-26 22:41:00 −03:00 (America/Sao_Paulo) — Rocha escura do Landing Site

**Corrigido** — A rocha escura diante do céu mostra de novo o relevo cinza das bordas e os pontos azuis do interior. [Detalhes e capturas](docs/HISTORICO.md#26122026--rocha-escura-do-landing-site). A suíte local e as oito sessões do BlastEm passaram sem perda de quadros.

## 2026-12-26 22:33:58 −03:00 (America/Sao_Paulo) — ROM para jogar

**Corrigido** — A pasta Downloads recebe só a ROM de jogo na raiz. Testes e variantes vão para uma subpasta. [Detalhes](docs/HISTORICO.md#26122026--rom-para-jogar). Suíte local, oito sessões do BlastEm e comparação das duas cópias passaram.

## 2026-12-26 21:28:00 −03:00 (America/Sao_Paulo) — Portas de chegada

**Corrigido** — A porta fecha atrás de Samus e exige outro tiro para voltar. A suíte local e os oito grupos do BlastEm passaram sem perda de quadros na ROM final de teste. [Detalhes](docs/HISTORICO.md#26122026--fechamento-das-portas).

## 2026-12-26 21:03:58 −03:00 (America/Sao_Paulo) — Mapa de Crateria

**Corrigido** — O minimapa e a pausa usam a grade da ROM original, com passagens diagonais, elevadores e recortes das salas. [Detalhes e capturas](docs/HISTORICO.md#26122026--mapa-de-crateria). A suíte local e as oito sessões do BlastEm passaram sem perda de quadros, com dois emuladores por vez.

## 2026-12-26 20:31:00 −03:00 (America/Sao_Paulo) — Partida nova e cópia da ROM

**Corrigido** — Samus começa sem Morph Ball. As bombas provisórias do poço oeste foram removidas. A rota original de coleta ainda está em desenvolvimento.

**Adicionado** — Cópia automática da ROM em Downloads, com arquivos separados para testes. Suíte local e oito sessões do BlastEm passaram. [Detalhes](docs/HISTORICO.md#26122026--partida-nova-e-distribuição-local).

## 2026-12-26 20:15:40 −03:00 (America/Sao_Paulo) — Mergulho em Crateria 8

**Corrigido** — Os respingos de entrada na água e as bolhas perderam o tom verde da armadura. [Comparação](docs/capturas/agua-efeitos.png). Suíte local e oito sessões do BlastEm passaram sem perda de quadros.

## 2026-12-26 11:40:18 −03:00 (America/Sao_Paulo) — Fundo da estação do mapa

**Melhorado** — As colunas voltaram a mostrar sete tons de sombra e luz. [Detalhes](docs/HISTORICO.md#26122026--fundo-da-estação-do-mapa). Suíte local e oito sessões no BlastEm passaram sem perda de quadros.

## 2026-12-26 11:37:30 −03:00 (America/Sao_Paulo) — Pilar da sala com água

**Corrigido** — O pilar recuperou o tom mais escuro e as sombras da rocha voltaram a se distinguir do preto. [Comparação](docs/capturas/cores-crateria-8.png). Suíte local e oito sessões no BlastEm passaram com 21 cenas e sem perda de quadros.

## 2026-12-26 11:34:33 −03:00 (America/Sao_Paulo) — Contraste em Crateria

**Corrigido** — A pedra da estação do mapa recuperou a textura. A passagem das estátuas voltou a distinguir o dourado do branco e os quatro tons de roxo. [Detalhes e capturas](docs/HISTORICO.md#26122026--contraste-das-salas-de-crateria).

Validação com a suíte local, oito sessões no BlastEm sem perda de quadros e comparação de cinco cenas.

## 2026-12-26 11:30:37 −03:00 (America/Sao_Paulo) — Retorno do Zebbo

### Corrigido

- O Zebbo volta após a morte sem recarregar a sala. A contagem espera a coleta ou o fim do item. Suíte local e oito sessões do BlastEm aprovadas, sem perda de quadros nos cenários medidos.

## 2026-12-26 11:24:41 −03:00 (America/Sao_Paulo) — Zebbo

### Adicionado

- O [Zebbo da Crateria 10](docs/capturas/zebbo.png) sai do piso e avança na altura de Samus. A suíte local e as oito sessões do BlastEm passaram, com 20 cenas e sem quadros perdidos nos cenários medidos.

## 2026-12-26 11:20:38 −03:00 (America/Sao_Paulo) — Planta da Crateria 10

### Adicionado

- Uma [Yapping Maw](docs/capturas/planta-crateria-10.png) ataca pelo teto perto da porta oeste da Crateria 10. A suíte local e oito sessões do BlastEm passaram, incluindo a verificação do ataque em uma das 20 cenas.

## 2026-12-26 11:17:29 −03:00 (America/Sao_Paulo) — Túnel da Crateria 10

### Corrigido

- A câmera mantém a [estátua e a porta](docs/capturas/camera-estatua.png) na mesma tela até Samus entrar no túnel. A suíte local e oito sessões do BlastEm passaram, com 19 cenas e teste de passagem com duas bombas.

## 2026-12-26 11:10:45 −03:00 (America/Sao_Paulo) — Crateria 10

### Adicionado

- A [porta oeste da Crateria 3](docs/capturas/crateria-10.png) dá acesso à sala 965B, com tanque de energia, paredes destrutíveis e espinhos. Inimigos e efeitos ambientais ainda estão pendentes.

### Melhorado

- A colisão descarta mais cedo os inimigos que não estão congelados. A suíte local e as oito sessões do BlastEm passaram, com 18 cenas e sem perda de quadros nos cenários medidos.

## 2026-12-26 10:50:22 −03:00 (America/Sao_Paulo) — Estação do mapa

### Adicionado

- A estação da Crateria 9 revela a região em azul e mantém as telas visitadas em rosa. Salvar na nave preserva o acesso. [Detalhes e capturas](docs/HISTORICO.md#26122026--terminal-de-crateria-b44).
- Validação com suíte local, oito sessões do BlastEm e 16 cenas, incluindo o terminal e o mapa na pausa.

## 2026-12-26 03:30:26 −03:00 (America/Sao_Paulo) — Crateria 9

### Adicionado

- A porta leste da Crateria 6 leva à [sala do mapa](docs/capturas/crateria-9.png). É possível voltar pela mesma porta. A estação ainda não revela o mapa.
- Validação com a suíte local e oito sessões do BlastEm, incluindo a travessia nos dois sentidos e 14 capturas.

## 2026-12-26 03:23:53 −03:00 (America/Sao_Paulo) — Câmera da Crateria 7

### Corrigido

- A câmera mantém o corredor à vista até Samus passar pelo piso quebrável e acompanha a descida pelo centro do poço (B35). [Antes e depois](docs/capturas/camera-poco.png).
- Validação com a suíte local, oito sessões do BlastEm e leitura da memória de vídeo em 12 cenas.

## 2026-12-26 03:18:29 −03:00 (America/Sao_Paulo) — Passos em Crateria

### Corrigido

- Os passos levantam respingos na chuva do Landing Site e no piso molhado da Crateria 7 (B38). [Antes e depois](docs/capturas/passos-chuva.png).
- Validação local com 80 mil ciclos de simulação, oito sessões do BlastEm e 11 capturas de vídeo. Os testes de vídeo agora consideram a chuva diante das portas e o indicador do minimapa.

## 2026-12-26 03:08:17 −03:00 (America/Sao_Paulo) — Proteção da ROM durante a compilação

### Corrigido

- A compilação preserva a última ROM válida se a nova falhar e verifica o limite de 2 MiB mesmo com Python otimizado. A saída informa a margem antes da SRAM. [Detalhes da validação](docs/HISTORICO.md#26122026--limite-da-rom-b40).
- Validação com testes de limite, falha induzida, suíte local e oito sessões do BlastEm sem quadros perdidos.

## 2026-12-25 14:31:35 −03:00 (America/Sao_Paulo) — Rampas, fundo das cavernas e portas abertas

### Corrigido

- Nas rampas a Samus anda a 3/4 da velocidade, subindo ou descendo, como no original (B41).
- O fundo das cavernas e da Crateria 6 anda a 3/4 da câmera, em vez de ficar parado na tela (B42).
- Ao abrir, a moldura da porta não se afasta mais da parede. Ela andava 4 px e deixava uma faixa vazia em todas as portas.
- Nas quatro portas do meio da Crateria 4, a câmera para na borda da porta e não mostra mais o vazio atrás dela. Ao entrar
  e sair dos dois poços da sala, a câmera desliza até o novo limite.

Comparação: `docs/capturas/2026-12-25-portas-abertas.png` e `docs/capturas/2026-12-25-fundo-acompanha.png`.

Validação: `scripts/test.ps1`, com cinco trechos de rampa que terminam onde o original termina; captura das 23 portas
abertas; smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS em 8 sessões, sem quadros perdidos.

## 2026-12-25 14:10:56 −03:00 (America/Sao_Paulo) — Fundo da Crateria 6 e câmera das salas baixas

### Corrigido

- O fundo da Crateria 6 (`98E2`) era montado com os gráficos de outra região. Agora é a parede azul-escura com relevos do
  original. Os Mellows voltaram a ser avermelhados, e o mini-mapa pisca em amarelo nessa sala, e não em marrom.
- Nas Crateria 2, 3, 5 e 6 a câmera não desce mais: o teto não some atrás da barra, e a faixa abaixo do chão não aparece.
  No fundo da Crateria 8 ela para 32 px antes. É a regra do original.

Comparação: `docs/capturas/2026-12-25-crateria-6-fundo.png`.

Validação: captura da sala no original (Mesen), `scripts/test.ps1` e smoke completo no BlastEm (GDB, acelerado, sem áudio,
headless): PASS em 8 sessões, sem quadros perdidos.

## 2026-12-25 14:03:27 −03:00 (America/Sao_Paulo) — Roteiros dos vídeos 5 e 6

### Adicionado

- Roteiro do vídeo 6 (água, salas e inimigos novos), com cortes verticais e uma ordem única de gravação para os vídeos 5 e 6.
- Registro de uma diferença do original: nas rampas a Samus anda mais rápido que lá (B41). O jogo não mudou.

### Corrigido

- O roteiro do vídeo 5 ainda falava em quatro salas e em quadros perdidos. Agora também cita a pausa, o título animado e as
  explosões.

Validação: `scripts/test.ps1`, e a física atual comparada com a de 06/11 e com as capturas do original. A ROM não mudou.

## 2026-12-24 22:45:00 −03:00 (America/Sao_Paulo) — Água da Crateria 8

### Adicionado

- A Crateria 8 (`95FF`) tem a água do original, com a superfície em y = 176: o desenho vem da ROM, com a corrente e a
  ondulação, e o cenário abaixo da superfície fica azulado (ADR 0010).
- Física na água, medida no original: a Samus acelera devagar, pula mais baixo, cai devagar e tem animações mais longas.
  O ataque giratório e o salto espacial não funcionam com ela toda submersa.
- Respingo ao entrar e sair, gotas nos passos na margem, bolhas de ar e os cinco sons da água, todos do original.
- Dezesseis medições do original na água, em `tests/reference/super_metroid/water_*.csv.gz`.

Validação: `scripts/test.ps1` (13 trajetórias na água repetidas tick a tick) e smoke completo no BlastEm (GDB, acelerado,
sem áudio, headless): PASS em 8 sessões. O smoke lê as cores acima e abaixo da superfície, mergulha atirando sem perder
quadro, e abre e fecha a pausa dentro da água. Os sons foram gerados da ROM, mas não foram ouvidos em jogo.

## 2026-12-24 22:26:00 −03:00 (America/Sao_Paulo) — Fundo das salas pequenas depois da pausa

### Corrigido

- Ao sair da pausa em uma sala com menos de 124 tiles de cenário (a Crateria 2, por exemplo), o fundo voltava com tiles
  errados. Agora ele é recarregado junto.

Validação: o teste novo do smoke falha sem a correção e passa com ela (BlastEm, GDB, acelerado, sem áudio, headless).

## 2026-12-24 21:37:17 −03:00 (America/Sao_Paulo) — Sala Crateria 8 (95FF)

### Adicionado

- Nova sala `crateria_8` (`95FF`, 512×512 px), a leste da Crateria 7, lida da ROM original (ADR 0005): poço fundo com um
  pilar no meio e um tanque de mísseis no topo dele, na posição do original. O pé do pilar tem o bloco que só uma
  bomba quebra. A água do original ainda não existe no porte, e a porta leste, para a `93FE`, abre sem destino.

Validação: `scripts/test.ps1` e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS em 8 sessões. O
smoke entra pela Crateria 7, coleta o tanque, cai até o fundo sem perder quadro e testa a porta leste.

## 2026-12-24 21:35:49 −03:00 (America/Sao_Paulo) — Arte e sons originais dos inimigos das salas 98E2 e 948C

### Corrigido

- Mellow, Rio, Sciser, Kihunter e o ácido dele usam os desenhos da ROM original, no lugar das figuras provisórias da
  entrega anterior. O mergulho do Rio e a cuspida do Kihunter têm os sons do original.
- As asas soltas do Kihunter caem em zigue-zague, como uma folha, com a trajetória, as velocidades e o desenho do
  original. Elas somem ao tocar o chão e continuam caindo com o Kihunter congelado.

### Removido

- `scripts/build_enemy_art.py`, que desenhava as figuras provisórias.

Validação: `scripts/test.ps1` e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS em 8 sessões. As
posições das asas são conferidas com as calculadas das tabelas da ROM.

## 2026-12-24 21:22:58 −03:00 (America/Sao_Paulo) — Inimigos das salas 98E2 e 948C

### Adicionado

- Mellow (três) e Rio na Crateria 6; dois Scisers e dois Kihunters na Crateria 7, nas posições da ROM original. O
  Kihunter perde as asas com pouca vida, pula e cospe ácido; tiro comum causa metade do dano nele, míssil causa o dobro
  e bomba não causa dano. O Rio mergulha do teto e volta; o Mellow voa em círculos e ataca; o Sciser anda pelas
  plataformas.
- Figuras próprias do porte para esses quatro inimigos (`scripts/build_enemy_art.py`). A arte e os sons deles no jogo
  original não foram copiados; o mergulho e a cuspida usam sons que o projeto já tinha.

Validação: `scripts/test.ps1` e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS em 8 sessões,
com um trecho novo nas duas salas sem quadro perdido. O comportamento não foi comparado lado a lado com o original.

## 2026-12-24 20:41:54 −03:00 (America/Sao_Paulo) — Sala Crateria 7 (948C)

### Adicionado

- Nova sala `crateria_7` (`948C`, 768×768 px), a leste do túnel da Crateria, lida da ROM original (ADR 0005): corredor
  com rampas, bloco 2×2 que quebra com tiro e poço com plataformas até a porta do fundo. Os inimigos originais
  ainda não existem no porte; as portas para `95FF` e `962A` abrem, mas não levam a lugar nenhum.

### Corrigido

- O extrator (`scripts/extract_original_art.py`) lê os blocos de extensão, que repetem o tipo de um bloco vizinho.

Validação: `scripts/test.ps1` e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS em 8 sessões. O
smoke atravessa da Crateria Tube para a sala nova, quebra o bloco, cai até a primeira plataforma e abre as duas portas
sem destino. Medição temporária de 900 quadros na sala, com Samus andando, pulando e atirando: nenhuma perda (menor
folga de 56 linhas), fora o quadro em que o próprio teste a teletransportou.

## 2026-12-24 19:31:00 −03:00 (America/Sao_Paulo) — Sala Crateria 6 (98E2)

### Adicionado

- Nova sala `crateria_6` (`98E2`, 768×256 px), lida da ROM original (ADR 0005) com o fundo próprio `bg-98E2.png` (`B920`),
  ligada à porta `[480, 864]` da `crateria_4` (`92FD`). Os inimigos `D0FF`/`D27F` ainda não existem no porte e ficaram
  de fora; a porta leste aguarda a sala `9994`.

Validação: `build_cave_art.py --check`, `build_original_rooms.py --check`, `tests/check_rooms.py`,
`tests/check_world.py` e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS em 16,0 s (8 sessões),
sem quadros perdidos.

## 2026-12-24 19:23:00 −03:00 (America/Sao_Paulo) — Sala Crateria 5 (95D4, Crateria Tube)

### Adicionado

- Nova sala `crateria_5` (`95D4`, 256×256 px), lida da ROM original (ADR 0005) e ligada à porta leste inferior do Landing
  Site (`91F8`). Com isso, todas as quatro portas do Landing Site agora levam a uma sala.

### Corrigido

- O exportador de salas (`scripts/export_rooms.py`) ignora a conferência de bloco da tampa quando o grafo da ROM traz
  `at == [0, 0]` (caso do túnel `95D4`, que não tem tampa fixa no original).

Validação: `build_original_rooms.py --check`, `tests/check_rooms.py`, `tests/check_world.py` e smoke completo no
BlastEm (GDB, acelerado, sem áudio, headless): PASS em 16,3 s (8 sessões), sem quadros perdidos. O smoke atravessa do
Landing Site para a `crateria_5` e verifica a porta leste (ainda sem sala `948C`).

## 2026-12-24 19:13:00 −03:00 (America/Sao_Paulo) — Tremor da explosão do super míssil

### Corrigido

- A explosão do super míssil treme a tela por 30 quadros (1 px na diagonal), como no original (`$93:8128`). O tremor atua
  apenas na renderização (cenário, fundo, céu e sprites) sem deslocar a câmera da simulação.

Validação: smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS em 16,4 s (8 sessões), sem quadros
perdidos. O smoke confere que o tremor começa em 30 ticks, alterna o deslocamento, volta a 0 e não altera `g->camera`.

## 2026-12-23 20:16:00 −03:00 (America/Sao_Paulo) — Imagens do vídeo 5 refeitas

### Melhorado

- As imagens de "depois" do vídeo 5 mostram o jogo atual: chuva, minimapa e céu novos. Entraram imagens únicas do título, da
  pausa e da morte.

### Removido

- O par de antes e depois do título, que comparava uma tela que não existia nas versões antigas.

Validação: imagens conferidas no `indice.png`. O jogo não mudou.

## 2026-12-23 20:14:00 −03:00 (America/Sao_Paulo) — Garras do teto da Crateria 2

### Corrigido

- As duas garras presas ao teto da Crateria 2 ferem a Samus ao toque: 60 de energia, como no original (metade com o Varia).

Validação: testes do host e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS, sem quadros perdidos. O
smoke confere que pular ao lado da garra não fere e que bater nela fere uma vez.

## 2026-12-23 20:12:00 −03:00 (America/Sao_Paulo) — Explosão do super míssil

### Corrigido

- O super míssil tem a explosão dele, maior que a do míssil (até 48×48), com os seis desenhos e os tempos do original.

Comparação: `docs/capturas/2026-12-23-super-missil.png`.

Validação: testes do host e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS, sem quadros perdidos. O
smoke confere que os seis desenhos aparecem.

## 2026-12-23 20:10:00 −03:00 (America/Sao_Paulo) — Animação da morte da Samus

### Adicionado

- Ao morrer, a sala escurece e a Samus fica sozinha, pisca em amarelo, e a armadura se parte enquanto a tela clareia, com os
  tempos, os desenhos, as cores e a música do original. Só depois vem a tela de fim de jogo.

Limite: no lugar dos desenhos da Samus sem a armadura, o porte mostra a silhueta dela em branco. A música foi conferida pelo
sinal gerado, não de ouvido. Comparação: `docs/capturas/2026-12-23-morte.png`.

Validação: testes do host e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS, sem quadros perdidos. O
smoke confere a duração, os 15 clarões, os cinco desenhos dos fragmentos, a tela branca e a memória devolvida.

## 2026-12-23 20:05:00 −03:00 (America/Sao_Paulo) — Fanfarra dos itens e alarme de pouca energia

### Adicionado

- Pegar um item para o jogo por 6 segundos, como no original, com o nome na barra e a fanfarra. Depois a música da sala recomeça.
- Com 30 de energia ou menos, o alarme do original toca em laço. Ele se cala no giro e nos outros sons da Samus e volta em seguida.

Limite: os sons foram conferidos pelo sinal gerado, não de ouvido.

Validação: testes do host e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS, sem quadros perdidos nos
11 cenários (folga mínima de 11 linhas). O smoke confere a duração da pausa, o jogo parado e quando o alarme começa e para.

## 2026-12-23 20:02:00 −03:00 (America/Sao_Paulo) — Sons dos inimigos e fragmentos do Skree

### Adicionado

- O Skree solta quatro fragmentos ao enterrar e ao morrer; cada um tira 4 de energia.
- Sons do original no mergulho e no impacto do Skree, na mordida da Yapping Maw e nos Alcoons ao sair do chão e ao cuspir fogo.

Limite: os sons foram conferidos pelo sinal gerado, não de ouvido.
Comparação: `docs/capturas/2026-12-23-skree-fragmentos.png`.

Validação: testes do host e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS, sem quadros perdidos nos
11 cenários (folga mínima de 35 linhas sob os três Skrees e de 17 no pior cenário).

## 2026-12-23 19:44:00 −03:00 (America/Sao_Paulo) — Pausa com mapa e equipamento

### Adicionado

- START pausa o jogo e abre o mapa de Crateria, com as telas já visitadas, a nave e a posição da Samus piscando. O
  direcional move o mapa quando há mais para ver.
- B troca para a tela de equipamento: a silhueta da Samus, as molduras e as cores do original. A liga ou desliga cada
  raio, traje, bota e item, e a mudança vale na hora.
- O save guarda o que está desligado (ADR 0009). Saves antigos continuam valendo.

Limites: não há as opções de tanque reserva, porque o porte não tem esse item, nem a estação de mapa.
Comparação: `docs/capturas/2026-12-23-pausa.png`.

Validação: testes do host (inclusive a leitura do save antigo) e smoke completo no BlastEm (GDB, acelerado, sem áudio,
headless): PASS. O smoke abre a pausa, desliga o raio e o traje, fecha e confere os tiles, as cores e a posição da Samus.

## 2026-12-23 19:37:00 −03:00 (America/Sao_Paulo) — Título animado, com música e com as cores do original

### Adicionado

- Música do título, a do original.
- Abertura: o laboratório surge do escuro, o letreiro aparece por cima e só então vem o menu. START, A, B ou C pulam a
  abertura.
- Animação do original: o Metroid se mexe no tanque, as luzes do tanque mudam e as telas dos computadores piscam.

### Melhorado

- O cenário do título sai da memória de vídeo do original, com as cores e o degradê dele. Antes havia faixas de cor e
  partes refeitas à mão. O menu não cobre mais o cenário com uma caixa preta.
- A música do Landing Site passou a meia taxa (ADR 0008): a ROM ficou menor, mesmo com a faixa nova.

O letreiro "MEGA METROID" continua sendo próprio do porte. Faltam os passeios com zoom que abrem o original (B32).
Comparação: `docs/capturas/2026-12-23-titulo-animado.png`.

Validação: testes do host e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS, zero quadros perdidos.
O smoke confere que a música está tocando e que a cena se mexe. O som em si não foi ouvido.

## 2026-12-23 19:27:00 −03:00 (America/Sao_Paulo) — Drops, explosões e fumaça do original

### Adicionado

- Explosão do míssil e do super míssil, com som, e rastro de fumaça.
- Explosão dos inimigos ao morrer; Alcoon e Yapping Maw morrem numa série de explosões. O drop só aparece no fim dela.
- Drop de energia grande (20) e de super míssil (1).

### Melhorado

- As chances de cada drop são as do original para cada inimigo, inclusive a de não vir nada. O que a Samus já tem cheio
  não vem, e com menos de 30 de energia só vem energia, até ela voltar a 50.
- O drop de míssil tem o desenho e o piscar do original. Os drops duram 400 quadros e são pegos a 16 px de distância.

### Removido

- O piscar dos drops antes de sumir, que era do porte: no original eles somem de uma vez.

O super míssil usa a mesma explosão do míssil; no original ela é maior. Comparação: `docs/capturas/2026-12-23-drops.png`.

Validação: testes do host (chances contadas nos 255 sorteios) e smoke completo no BlastEm (GDB, acelerado, sem áudio,
headless): PASS, zero quadros perdidos nos 11 cenários. Os sons não foram ouvidos, só conferido o disparo deles.

## 2026-12-23 19:15:00 −03:00 (America/Sao_Paulo) — Chuva em dois tons e à frente da Samus

### Melhorado

- A chuva do Landing Site tem os dois tons do original, fica mais fraca sobre as rochas escuras e cai na frente da Samus,
  da nave e dos inimigos.

O Mega Drive não soma cores: na borda entre céu e rocha, alguns pontos ficam no tom do vizinho.
Comparação: `docs/capturas/2026-12-23-chuva.png`.

Validação: testes do host e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS, com zero quadros
perdidos nos 11 cenários.

## 2026-12-23 19:10:00 −03:00 (America/Sao_Paulo) — Minimapa como no original

### Corrigido

- O ponto do minimapa que marca onde a Samus está aparecia corrompido em algumas salas: ele dividia memória de vídeo com
  um sprite. Também tinha um desenho próprio do porte, um alvo branco que apagava as paredes da sala.
- A célula atual agora pisca como no original: mantém as paredes e só muda de rosa para amarelo.

### Adicionado

- O ponto que marca a nave, e as linhas pontilhadas de cima e da direita do minimapa.

### Melhorado

- A grade do minimapa fica branca e alinhada às salas, como no original.

O amarelo fica mais claro na Crateria 3, porque a paleta dessa sala não tem o tom exato (o original usa laranja).
Comparação: `docs/capturas/2026-12-23-minimapa.png`.

Validação: testes do host e smoke completo no BlastEm (GDB, acelerado, sem áudio, headless), três vezes seguidas: PASS. O
smoke agora relê da memória de vídeo todos os tiles da barra em cada sala.

## 2026-12-23 19:03:00 −03:00 (America/Sao_Paulo) — Sem quadros perdidos

### Corrigido

- O jogo não perde mais quadros nas cavernas: antes eram até 14 em 300 entre os Zoomers, 6 com os Wavers e as Yapping
  Maws e 2 sob os Skrees, em salto giratório atirando sem parar (B19). Física, desenhos e inimigos não mudaram.

### Melhorado

- O processador ficou com mais folga em todas as salas, o que abre espaço para chuva, efeitos e novos inimigos.

Validação: testes do host, com 80.000 ticks nos mapas reais: PASS. Smoke completo no BlastEm (GDB, acelerado, sem áudio,
headless): PASS, zero quadros perdidos nos 11 cenários; a partir de agora, um quadro perdido reprova o smoke.

## 2026-12-23 18:40:00 −03:00 (America/Sao_Paulo) — Imagens para o vídeo e comparação de cores do céu

### Adicionado

- Imagens de antes e depois para a edição do vídeo de novidades, em `docs/divulgacao/video-5/`, ligadas aos blocos do
  roteiro.
- Comparação do céu do Landing Site em cinza, azul (atual) e amarelo neutro, em `docs/capturas/`. O jogo não mudou.
- Pendências novas em `docs/BUGS.md`: pausa com mapa (B28), explosão dos mísseis (B29) e coleta de itens (B30).

### Corrigido

- O `README.md` dizia que o moonwalk diagonal e o salto de costas estavam pendentes; os dois já existem.

Validação: capturas lidas da memória de vídeo no BlastEm (GDB, acelerado, sem áudio, headless), de ROMs compiladas em
cada versão. Testes do host e smoke completo: PASS.

## 2026-12-23 16:07:00 −03:00 (America/Sao_Paulo) — Roteiro do vídeo de novidades

### Adicionado

- Roteiro do vídeo sobre as novidades de 22 e 23/12, dividido em sete cortes para Shorts e TikTok, com ordem de
  gravação, legendas e agenda (`docs/divulgacao/roteiros.md`).

Validação: só documentação; textos conferidos com o `README.md` e o `BUGS.md`. As cenas ainda precisam ser
confirmadas na ROM durante a gravação.

## 2026-12-23 15:24:00 −03:00 (America/Sao_Paulo) — Mais tons no céu do Landing Site

### Melhorado

- O céu do Landing Site tem sete tons em vez de três: os intermediários misturam, ponto a ponto, um cinza com um cinza
  azulado. As nuvens ganham bordas suaves, e a serra do horizonte volta a aparecer.

### Validação

- Tons comparados com as cores de tela das capturas arquivadas do original.
- Verificações de arte, smoke completo no BlastEm (GDB, acelerado, sem áudio, headless) e `--capture-scenes`: PASS. Sem
  custo por quadro: só mudou o desenho do fundo.
- Capturas em `docs/capturas/2026-12-23-ceu-tons.png`.

## 2026-12-23 15:23:00 −03:00 (America/Sao_Paulo) — Tetos inclinados como no original

### Corrigido

- Os tetos e beirais inclinados das quatro salas agora são diagonais de verdade, nas posições da ROM original. No ar, a
  Samus desliza por eles em vez de bater em degraus invisíveis. Os Zoomers também os acompanham.
- Um buraco de 8×8 px na rocha do Landing Site foi fechado.

### Validação

- Regra lida no disassembly público do original; formato conferido pixel a pixel nos testes do núcleo.
- 1.314 saltos simulados sob os 558 tiles inclinados das quatro salas: nenhum entra na rocha.
- Núcleo no host, smoke completo no BlastEm (GDB, acelerado, sem áudio, headless) e `--capture-scenes`: PASS. Landing Site
  sem quadros perdidos nos seis cenários.
- Limite: no fundo da Crateria 4, entre os Zoomers, os quadros perdidos subiram de 7 para até 12 em 300 (B19).

## 2026-12-23 14:42:00 −03:00 (America/Sao_Paulo) — Chuva no Landing Site

### Adicionado

- Chuva no Landing Site, com o desenho, a velocidade e a direção sorteada da ROM original. Ela cai na frente do céu, da
  nave e do terreno.

### Validação

- Desenho decodificado da ROM e conferido com as capturas arquivadas do original: 298 dos 319 pontos claros coincidem.
- Teste novo na ROM: os 35 sprites caem 6 px por quadro, andam de lado a uma das velocidades do original, chegam à
  memória de vídeo e não aparecem em outra sala.
- Núcleo no host, smoke completo no BlastEm (GDB, acelerado, sem áudio, headless) e `--capture-scenes`: PASS. Landing Site
  sem quadros perdidos nos seis cenários; no máximo 42 de 64 sprites por quadro e 10 de 16 por linha.
- Limites: um só tom, atrás da Samus (B27).
- Capturas em `docs/capturas/2026-12-23-landing-site-chuva.png`.

## 2026-12-23 14:05:00 −03:00 (America/Sao_Paulo) — Landing Site fiel à ROM original

### Corrigido

- O céu do Landing Site não repete mais o horizonte no alto da sala: agora são as cinco telas da ROM original.
- As pedras e o horizonte do Landing Site são verde-azulados, como no original, e não verdes.
- A nave é sólida, e o alto do poço é fechado.

### Adicionado

- Faixas de nuvens que deslizam em velocidades próprias e relâmpagos quando a Samus está na parte baixa da sala.
- Vinte blocos de bomba do original: sob a torre e na saída da caverna superior esquerda.

### Melhorado

- O jogo novo começa em cima da nave, e salvar é na escotilha. As bombas provisórias mudaram para a Crateria 4, porque o
  lado leste agora só abre com elas ou com o salto de parede.

### Validação

- Colisão comparada com os blocos da ROM; a altura e as cores, com as capturas arquivadas do original.
- Teste novo na ROM: a câmera sobe e desce a sala inteira, e cada linha do céu na memória de vídeo é a daquela altura.
- Núcleo no host, smoke completo no BlastEm (GDB, acelerado, sem áudio, headless) e `--capture-scenes`: PASS. Landing Site
  sem quadros perdidos nos seis cenários medidos.
- Limites: falta a chuva (B25), os tetos inclinados são degraus (B24) e o céu tem quatro cinzas em vez de oito (B26).
- Capturas em `docs/capturas/2026-12-23-landing-site-ceu.png`.

## 2026-12-23 13:44:00 −03:00 (America/Sao_Paulo) — Yapping Maws na Crateria 3

### Adicionado

- Yapping Maw, nas quatro posições da ROM original da Crateria 3: a planta lança a cabeça em arco até 64 px, agarra a
  Samus sem tirar energia, recolhe e a solta cerca de um segundo depois. Presa, a Samus só pode atirar. O gelo e a morte
  da planta também a soltam.

### Validação

- Núcleo no host: alcance nas quatro direções, tempo de captura, distâncias mínima e máxima, gelo e morte; em 109 posições
  da sala real, a Samus nunca termina dentro de uma parede.
- Smoke completo no BlastEm (GDB, acelerado, sem áudio, headless): PASS. No máximo 17 sprites por quadro e 8 por linha.
- Quadros perdidos em 300, no pior caso de cada sala: 5 na Crateria 3 (antes 0) e 6 na Crateria 4 (antes 4); ver B19.
- Tempos e curva vêm do disassembly público; não foram medidos quadro a quadro no original.
- Capturas de antes e depois em `docs/capturas/2026-12-23-yapping-maw.png`.

## 2026-12-23 13:23:00 −03:00 (America/Sao_Paulo) — Crateria 2 real, com Alcoons

### Adicionado

- Alcoon, com três posições da ROM original: salta de dentro do pilar quando a Samus chega perto, anda, cospe três bolas
  de fogo e volta para o chão.

### Melhorado

- A Crateria 2 é a sala `93AA` do original (2×1 telas, pilares e canos roxos), com a colisão lida da ROM.
- As melhorias provisórias ficam na nova sala. As cores delas não dependem mais da paleta de cada sala.

### Removido

- A sala substituta de 5×5 telas e o Geemer que só existia nela.

### Validação

- Testes do núcleo e smoke do BlastEm (`SMOKE PASS`), com um teste novo do ataque do Alcoon.
- Perde 1 quadro em 300 em salto giratório atirando entre os Alcoons (B19); nenhum em saltos parados.
- Comportamento tirado do disassembly público, sem medição quadro a quadro no original.

## 2026-12-23 12:58:00 −03:00 (America/Sao_Paulo) — Inimigos e fundos das cavernas como no original

### Adicionado

- Waver, o inimigo voador da Crateria 3, com três posições da ROM original.
- População original das cavernas: onze Zoomers, três Skrees e dois Rippers na Crateria 4.

### Melhorado

- Zoomer e Geemer percorrem chão, paredes e teto com o algoritmo do original, com quadros próprios de parede.
- A colisão com a sala custa menos por quadro, e só os inimigos na tela são simulados e têm sprite.

### Corrigido

- O Skree usava os quadros de outro inimigo. Agora tem o desenho, o preparo, o mergulho e a caixa de colisão dele.
- O fundo das Crateria 3 e 4 era cinza por uma conversão de paleta; agora é o da ROM, em azul-petróleo.

### Removido

- Zoomer, Skree e Ripper do Landing Site, que não existem no original.

### Validação

- Testes do núcleo e smoke do BlastEm (`SMOKE PASS`). A colisão nova deu o mesmo resultado da anterior em 1,6 milhão de
  retângulos e 1,2 milhão de passos.
- Nenhum quadro perdido em nove cenários; 1 em 300 sob os Skrees e 3 em 300 entre os Zoomers do fundo (B19).
- Comportamento tirado do disassembly público, sem medição quadro a quadro no original.

## 2026-12-23 12:14:00 −03:00 (America/Sao_Paulo) — Cabeçalho da ROM e controles

### Melhorado

- O cabeçalho da ROM traz o nome MEGA METROID em vez de SAMPLE PROGRAM. Emuladores que mostram ou usam esse nome passam
  a identificar o jogo.
- README com a tabela de controles.

### Validação

- Cabeçalho lido da ROM gerada; testes do núcleo e smoke do BlastEm (`SMOKE PASS`, nenhum quadro perdido).
- Não testado em console real.

## 2026-12-23 12:13:00 −03:00 (America/Sao_Paulo) — Título e fim de jogo

### Adicionado

- Tela de título com o laboratório do jogo original, letreiro próprio e as opções CONTINUAR e NOVO JOGO.
- Tela de fim de jogo: continuar do último save ou voltar ao título.

### Melhorado

- Ficar sem energia encerra o jogo, como no original, em vez de recomeçar a sala com tudo o que foi coletado.

### Validação

- Testes do núcleo e smoke do BlastEm (`SMOKE PASS`, nenhum quadro perdido, memória devolvida a cada volta).
- `src/main.c` real com controle simulado no BlastEm: título, jogo novo, caminhada até a nave, save, fim de jogo,
  continuar e título com CONTINUAR.
- Quadros da ROM antes e depois: `docs/capturas/2026-12-23-titulo-e-fim-de-jogo.png`.

## 2026-12-23 12:08:00 −03:00 (America/Sao_Paulo) — Save na nave

### Adicionado

- Save na nave do Landing Site: embaixo do centro dela, ↓ salva e recarrega energia e munição. Ao ligar, o jogo
  continua da nave com os itens, as capacidades e o mapa explorado. Uma segunda cópia protege o save se a energia
  cair durante a gravação. Formato em `docs/adr/0003-formato-do-save.md`.

### Validação

- Testes do núcleo (ida e volta, qualquer byte alterado é recusado) e smoke do BlastEm (`SMOKE PASS`, nenhum quadro perdido).
- Quadros da ROM antes e depois: `docs/capturas/2026-12-23-salvar-na-nave.png`.

## 2026-12-23 12:04:00 −03:00 (America/Sao_Paulo) — Mini-mapa

### Adicionado

- Mini-mapa na barra: as telas já visitadas aparecem em rosa, com as paredes da sala, e a tela atual pisca.

### Validação

- Testes do núcleo e smoke do BlastEm (`SMOKE PASS`, nenhum quadro perdido, folga mínima de 8 linhas).
- Quadros da ROM antes e depois: `docs/capturas/2026-12-23-mini-mapa.png`.

## 2026-12-23 12:01:00 −03:00 (America/Sao_Paulo) — Salto espacial, ataque giratório e poses novas

### Adicionado

- Salto espacial: novos pulos no ar durante o giro.
- Ataque giratório: o giro destrói inimigos e blocos de bomba, com o brilho verde original.
- Poses originais de pouca energia (em pé e agachada) e de recuo ao levar um golpe.
- Os dois giros estão na Crateria 2, em posições provisórias.

### Validação

- Testes do núcleo e smoke do BlastEm (`SMOKE PASS`, nenhum quadro perdido, folga mínima de 12 linhas).
- Quadros da ROM antes e depois: `docs/capturas/2026-12-23-giros-e-recuo.png`.

## 2026-12-23 11:58:00 −03:00 (America/Sao_Paulo) — Raios carregado, de gelo e de onda

### Adicionado

- Raio carregado: segurar A por um segundo e soltar dispara com dano triplo; a Samus brilha com a carga cheia.
- Raio de gelo: congela o inimigo por alguns segundos. Congelado, ele não fere e serve de apoio.
- Raio de onda: ondula e atravessa paredes; continua abrindo portas.
- Os três se somam e estão na Crateria 2, em posições provisórias.

### Melhorado

- Portas e itens fora da tela não gastam mais tempo do quadro nem transferência de vídeo.

### Validação

- Testes do núcleo e smoke do BlastEm (`SMOKE PASS`, nenhum quadro perdido, folga mínima de 16 linhas).
- Quadros da ROM antes e depois: `docs/capturas/2026-12-23-raios.png`. Os sons não foram ouvidos.

## 2026-12-23 11:52:00 −03:00 (America/Sao_Paulo) — Cor do traje Varia e reação a golpes

### Adicionado

- O traje Varia muda a cor da Samus, com a paleta original.
- Um golpe faz a Samus brilhar em branco por um instante; depois ela pisca enquanto está invulnerável.

### Validação

- Smoke do BlastEm (`SMOKE PASS`, nenhum quadro perdido), com leitura das cores na CRAM.
- Quadros da ROM antes e depois: `docs/capturas/2026-12-23-traje-varia-e-dano.png`.

## 2026-12-23 11:49:00 −03:00 (America/Sao_Paulo) — Blocos destrutíveis e porta no chão

### Adicionado

- Blocos destrutíveis: 27 na Crateria 3 e 10 na Crateria 4 quebram com bomba e voltam ao recarregar a sala.
  O formato também aceita blocos de tiro, míssil e super míssil.
- A porta azul no chão da Crateria 4 aparece com a tampa original e abre com um tiro. A sala abaixo dela
  ainda não existe.

### Corrigido

- A Samus em bola continua em bola ao atravessar uma porta.

### Validação

- Testes do núcleo e smoke do BlastEm (`SMOKE PASS`, nenhum quadro perdido).
- Quadros da ROM antes e depois: `docs/capturas/2026-12-23-blocos-e-porta-vertical.png`.

## 2026-12-22 20:26:00 −03:00 (America/Sao_Paulo) — Salas a oeste alinhadas

### Corrigido

- Crateria 3 e 4: a arte estava 6 px à direita e 1 px abaixo da colisão, porque o recorte do mapa ignorava
  onde começa a grade de blocos. Agora parede, chão e porta desenhados coincidem com o que bloqueia a Samus.
- Crateria 4: os canos e blocos de metal, que apareciam como rocha verde, têm o desenho original.
- As plataformas pequenas da Crateria 4 bloqueiam na altura desenhada, inclusive na parte com grama.
- Os Skrees das duas salas ficam encostados no teto.

### Melhorado

- A arte da Crateria 4 caiu de 868 para 167 tiles e a da Crateria 3, de 417 para 31. Sobra VRAM para o fundo
  original, quando houver uma referência dele.

### Validação

- `scripts/build_crateria_west.py --check` nas duas salas, `scripts/test.ps1` e smoke do BlastEm (`SMOKE PASS`).
- Quadros da ROM antes e depois: `docs/capturas/2026-12-22-salas-oeste-alinhadas.png`.

## 2026-12-22 20:19:00 −03:00 (America/Sao_Paulo) — Bombas, salto alto e Varia

### Adicionado

- Bombas: em bola, **A** deixa uma bomba no chão ou no ar. A explosão fere inimigos, abre portas azuis e
  arremessa a bola para cima, ou para o lado quando a bomba não está embaixo dela.
- Botas de salto alto e traje Varia (metade do dano) entre os itens coletáveis.
- As bombas, as botas e o Varia estão na Crateria 2, em posições provisórias.

### Validação

- Testes do núcleo: altura do pulo com e sem as botas, dano com o Varia, pavio, limite de bombas e arremesso.
- Smoke do BlastEm (`SMOKE PASS`): bomba só depois do item, os cinco quadros da explosão, dano no inimigo
  e arremesso; nenhum quadro perdido, 63 tiles de sprite livres na pior sala.

## 2026-12-22 20:14:00 −03:00 (America/Sao_Paulo) — Itens coletáveis

### Adicionado

- Itens coletáveis nas salas: tanque de energia e tanque de mísseis na Crateria 2 (posições provisórias,
  porque essa sala substitui a original). O nome do item aparece sob o HUD, e o que foi recolhido não volta.

### Melhorado

- Um jogo novo começa sem mísseis, como no original; eles vêm dos tanques.

### Validação

- `scripts/test.ps1` e smoke do BlastEm (`SMOKE PASS`): cada item é tocado na ROM, conferido no HUD e
  continua ausente depois de trocar de sala.

## 2026-12-22 20:09:00 −03:00 (America/Sao_Paulo) — Orçamento de sprites por sala

### Melhorado

- Cada sala reserva memória de vídeo só para as portas que tem (antes, oito portas em toda sala).
- Inimigos fora da tela ficam parados e não são animados nem posicionados, como a maioria no original.
  No pior caso medido (giro atirando no Landing Site), a folga subiu de 18 para 38 linhas de varredura.

### Validação

- `scripts/test.ps1` e smoke do BlastEm (`SMOKE PASS`), com uma verificação nova que anda atirando nas
  quatro salas: no máximo 9 sprites de hardware por quadro e 5 por linha (limites: 64 e 16), com ao menos
  111 tiles livres para sprites.

## 2026-12-22 20:06:00 −03:00 (America/Sao_Paulo) — Efeitos sonoros de porta, dano, inimigos e coleta

### Adicionado

- Som de porta abrindo, de dano na Samus, de inimigo atingido e destruído, e de energia e munição
  recolhidas (efeitos originais já presentes em `res/sound/Sound-Effects`).

### Melhorado

- O smoke passa a ter sete grupos independentes, para caber em cerca de 15 s.

### Validação

- `scripts/test.ps1` e smoke do BlastEm (`SMOKE PASS`): o evento de cada som é conferido no tick em que
  ocorre. O volume e a mistura não foram ouvidos: o teste roda sem áudio.

## 2026-12-22 20:02:00 −03:00 (America/Sao_Paulo) — Build sem make e smoke em paralelo

### Corrigido

- `scripts/build.ps1` volta a compilar nesta máquina. O `make` 3.81 e o `sh` do SGDK falham no
  Windows atual; `scripts/build_rom.py` chama as ferramentas do SGDK direto, com as mesmas opções.

### Melhorado

- A build recompila só o que mudou, em paralelo, e a de smoke usa `out/smoke`, sem substituir
  `out/rom.bin`.
- O smoke roda seus quatro grupos de verificação em emuladores simultâneos: de cerca de 85 s para
  cerca de 15 s, com as mesmas verificações. `--sequential` mantém a sessão única.

### Validação

- `scripts/test.ps1` e smoke do BlastEm (`SMOKE PASS`, acelerado e headless). Com defeitos injetados
  numa cópia (dano, porta e pose de virada), os três grupos com critério de falha reprovaram; o quarto
  só mede desempenho. Os perfis agora partem de uma sala recém-carregada e não são comparáveis linha
  a linha com os anteriores.

## 2026-11-07 00:30:00 −03:00 (America/Sao_Paulo) — Colisão da 92FD refeita a partir da arte

### Corrigido

- A colisão da sala 92FD é refeita do zero a partir da arte: todo degrau de 1 tile (8 px) no chão
  vira rampa de 45°, porque a Samus sobe só 1 px por pixel andado e travava neles. Degraus de 2+
  tiles continuam paredes e bordas de plataformas flutuantes continuam bordas.
- Os quatro Skrees da 92FD ficavam presos na ponta de plataformas finas de grama e pareciam soltos
  no ar; agora ficam sob tetos de rocha (corredor de cima, poço e caverna da direita).

### Validação

- Simulação de caminhada de 1 px por vez com a regra de subida do `mm_move` em todo o chão da sala:
  24 pontos de travamento na colisão anterior, nenhum na nova. `--check` do gerador falha se voltar
  algum degrau de 8 px. `scripts/test.ps1` e smoke do BlastEm (`SMOKE PASS`, acelerado e headless;
  o smoke carrega a sala 1, não a 92FD).

## 2026-11-06 23:40:00 −03:00 (America/Sao_Paulo) — Colisão, portas e contraste da sala 92FD

### Corrigido

- A grama volta a não bloquear e a colisão da 92FD perde os degraus isolados de 8 px no chão e
  no teto: eles prendiam a Samus ao andar (73 degraus de 1 tile antes, 27 agora, todos bordas reais).
- A tampa azul das portas, desenhada um pouco mais larga que a porta, deixa de virar parede.
- O miolo da rocha e o padrão do fundo das salas 2 a 4 usavam o mesmo verde: tetos e paredes
  sumiam e os Skrees pareciam pendurados no nada. O verde do fundo passa a cinza-escuro. É ajuste
  de contraste, não de fidelidade: o fundo real da 92FD continua sem referência (B11).

### Validação

- `scripts/test.ps1`, `--check` dos geradores e smoke do BlastEm (`SMOKE PASS`, acelerado e
  headless). O smoke carrega a sala 1; a sala 4 foi conferida pelo número de tiles (868 de
  primeiro plano, antes 877), sem sessão própria no emulador.

## 2026-11-06 22:50:00 −03:00 (America/Sao_Paulo) — Plataforma, porta e cores da sala 92FD

### Corrigido

- A colisão das plataformas passa a incluir a grama: a Samus ficava afundada ~14 px nela.
  A grama ao lado das portas continua sem bloquear, para o chão ficar nivelado com a soleira.
- A porta das salas 2, 3 e 4 aparecia azul-marinho e agora usa o metal e a tampa azul do
  Landing Site (a paleta do fundo dessas salas passa a ser a do Landing Site, a mesma que os
  inimigos já esperavam). Os restos de moldura ao lado das portas deixam de ser barras verdes lisas.

### Adicionado

- `scripts/build_crateria_bg.py` recolore o fundo das salas de Crateria; `--check` roda em
  `scripts/test.ps1`.

### Validação

- `scripts/test.ps1` e smoke do BlastEm (`MM_SMOKE_RESULT=1`); captura da VRAM com sprites.
- Pendente: o desenho do fundo da sala ainda não foi comparado com o original (B11).

## 2026-11-06 22:20:00 −03:00 (America/Sao_Paulo) — Arte e colisão reais na sala a oeste inferior (92FD)

### Corrigido

- A Crateria 4 (`92FD`) deixa de ser uma silhueta verde chapada com contorno em degraus
  e passa a usar a arte do mapa de Crateria salvo: rocha em relevo, contorno de seixos,
  grama e blocos, com o ar transparente sobre o fundo. A colisão sai da mesma arte, com
  71 rampas onde o chão sobe ou desce (antes só havia sólido e aberto) e sem tufos de
  grama bloqueando o chão do ponto de chegada.
- O tileset de primeiro plano das salas é gravado sem compressão na ROM
  (`scripts/export_rooms.py`): a arte real da Crateria 4 tem 872 tiles e não caberia no
  buffer de descompactação da heap (~18 KB livres). A ROM passa de 1,57 MB para 1,70 MB.

### Adicionado

- `scripts/build_crateria_west_lower.py` regenera a arte e a colisão da `92FD` a partir do
  mapa salvo; `--check` roda em `scripts/test.ps1`.

### Validação

- `scripts/test.ps1` completo no host (66 verificações) e smoke do BlastEm
  (`MM_SMOKE_RESULT=1`, acelerado, sem áudio, headless), incluindo ida e volta pelas
  portas oeste das salas 3 e 4. Captura da VRAM da sala 4 no BlastEm comparada com a
  captura do usuário (`tests/out/c4_before_after.png`).
- Não validado: jogabilidade manual na sala (rampas, tufos e blocos do mapa) e a Crateria 2
  (substituta da `93AA`), registrada como B10 em `docs/BUGS.md`.

## 2026-11-06 19:51:58 −03:00 (America/Sao_Paulo) — Smoke usa símbolos da própria build

### Corrigido

- A tabela de símbolos da build `-SmokeTest` agora é preservada em
  `tests/out/symbol.txt` e usada por padrão, mesmo depois de rebuilds da ROM
  padrão. Sem isso, o GDB podia ler endereços de outro binário e o smoke exibir
  sprites/paletas como se faltasse memória.

### Validação

- Smoke do BlastEm (`SMOKE PASS`, acelerado, sem áudio, headless) após rebuild
  padrão da ROM.

## 2026-11-06 19:45:17 −03:00 (America/Sao_Paulo) — Molduras da porta cobrem a Samus por completo

### Corrigido

- A oclusão da porta por plano cobria apenas os batentes superior e inferior;
  partes laterais/centrais da moldura ainda deixavam pixels da Samus visíveis.
  Agora toda a área de 32×64 px da moldura, mais uma fileira acima e abaixo,
  fica em alta prioridade, então a moldura cobre a Samus integralmente na
  travessia.

### Validação

- `scripts/test.ps1` completo no host e smoke do BlastEm (`SMOKE PASS`,
  acelerado, sem áudio, headless); verificação VDP confere a prioridade em toda
  a moldura e 400+ pixels da Samus ocluídos na porta.

## 2026-11-06 19:12:38 −03:00 (America/Sao_Paulo) — Sala a oeste inferior do Landing Site (92FD)

### Adicionado

- Nova sala `Crateria 4` a oeste inferior do Landing Site, recortada do mapa de
  Crateria salvo pelo usuário, com o poço vertical, as sete portas do grafo (a
  leste para o Landing Site ligada; as demais desenhadas, sem destino) e quatro
  Skrees. A porta oeste inferior acessível pelo chão não diz mais "sala em
  construção".

### Validação

- `scripts/test.ps1` completo no host e smoke do BlastEm (`SMOKE PASS`,
  acelerado, sem áudio, headless), incluindo ida e volta pela porta oeste
  inferior.

## 2026-11-05 22:08:32 −03:00 (America/Sao_Paulo) — Sala a oeste do Landing Site (92B3)

### Adicionado

- Nova sala `Crateria 3` a oeste do Landing Site, recortada do mapa de Crateria
  salvo pelo usuário em `res/images/referencias-spriters-resource/`, com porta
  leste ligada ao Landing Site e porta oeste já desenhada (destino ainda não
  construído). Quatro Skrees penduram no teto do corredor.

### Removido

- Zoomer de teste junto ao spawn do Landing Site. Os testes que dependiam dele
  passaram a criá-lo explicitamente.

### Validação

- `scripts/test.ps1` completo no host e smoke do BlastEm (`SMOKE PASS`,
  acelerado, sem áudio, headless), incluindo ida e volta pela porta oeste.

## 2026-11-05 19:03:11 −03:00 (America/Sao_Paulo) — Giro do pulo giratório não reinicia na troca de direção (B8)

### Corrigido

- Alternar esquerda/direita no meio do pulo giratório congelava a rotação no
  primeiro quadro da tira: cada virada trocava a linha da tira (direita/esquerda)
  e o `SPR_setAnim` do SGDK reiniciava o quadro e o temporizador, então a
  animação nunca avançava. Agora os quadros do giro são pilotados pelo relógio
  da simulação no `render()` (como já eram os do moonwalk), na mesma cadência
  anterior (cinco ticks por quadro), e a rotação progride através das trocas de
  direção. Estado, pose e velocidade do giro já se mantinham no núcleo; só a
  apresentação quebrava.

### Validação

- `scripts/test.ps1` completo no host. Smoke do BlastEm (`SMOKE PASS`,
  acelerado, sem áudio, headless) com cenário novo `spin_alternate`
  (`tests/rom_smoke.c`): pulo giratório alternando a cada tick e a cada 5 ticks
  na Crateria 1, conferindo estado, pose, linha renderizada e avanço da rotação;
  antes da correção o quadro do sprite nunca passava de 0 na alternância. ROM
  padrão rebuildada em `out/rom.bin` (1.572.864 bytes, checksum D3ED).

## 2026-11-05 18:23:00 −03:00 (America/Sao_Paulo) — Troca de arma no MODE (SELECT do SNES)

### Corrigido

- Trocar de arma era no START; no original é no SELECT. Agora o MODE do controle
  de 6 botões (equivalente ao Select) troca a arma, como no Super Metroid; o
  START fica livre para a tela de status da Samus (etapa 8.3). O botão X
  continua como alternativa. Nenhum botão sobra/falta: o controle de 6 botões
  tem 10 inputs (direcional + A/B/C/X/Y/Z/Mode/Start).

### Validação

- `scripts/test.ps1` completo e smoke do BlastEm (`SMOKE PASS`, acelerado, sem
  áudio, headless). ROM padrão rebuildada em `out/rom.bin` (1.572.864 bytes,
  checksum 49E7). Configuração do Xbox no BlastEm nativo (`default.cfg`):
  X=atirar, A=pular, B=correr, Y=mirar cima, LB=diagonal baixo, RB=diagonal cima,
  Menu=Start, View=Mode (Select).

## 2026-11-05 18:12:00 −03:00 (America/Sao_Paulo) — Moonwalk no salto (3.3.7)

### Adicionado

- Pulo a partir do moonwalk frontal: vira pulo normal (sem giro) com a pose
  BF/C0 de transição (as tiras de virada, alias na prancha), visível mesmo com
  o tiro segurado. A prancha original foi redownloadada (asset 182270); os
  BF/C0 confirmaram-se aliases das poses de virada.

### Validação

- `scripts/test.ps1` completo no host e smoke do BlastEm (`SMOKE PASS`,
  acelerado, sem áudio, headless, incluindo o pulo a partir do moonwalk).
- ROM padrão rebuildada em `out/rom.bin` (1.572.864 bytes, checksum 3AE7).
  Comportamento qualitativo sem medição própria no original (guia técnico
  público); física de Moonfall fora do escopo. Custo: um inteiro (4 bytes),
  sem tiles novos.

## 2026-11-05 17:15:00 −03:00 (America/Sao_Paulo) — Moonwalk diagonal (3.3.6)

### Adicionado

- Moonwalk mirando em diagonal no chão: poses 75–78 (para cima/baixo), com a
  mesma velocidade e o mesmo ciclo do moonwalk frontal. Vale nos dois controles
  (cima/baixo com direção, ou Y/Z); soltar a mira volta ao frontal sem parar.

### Validação

- `scripts/test.ps1` completo no host (núcleo com os dois lados, as duas miras
  e a volta ao frontal), build `-SmokeTest` e smoke do BlastEm (`SMOKE PASS`,
  acelerado, sem áudio, headless, incluindo as tiras diagonais na ROM).
- ROM padrão rebuildada em `out/rom.bin` (1.572.864 bytes, checksum 5B58).
- Ambiente: Cygwin do SGDK corrigido por rebase 32-bit das DLLs de
  `D:/apps/sgdk/bin` (backup `msys-1.0.dll.orig`) e build com
  `SHELL=C:/msys64/usr/bin/bash.exe`; detalhes em `docs/HISTORICO.md` (3.3.6).
  Sem campo novo de RAM nem aumento de VRAM.

## 2026-11-05 16:48:00 −03:00 (America/Sao_Paulo) — Orbe de energia roxa (PAL0) no lugar da vermelha

### Corrigido

- A orbe de energia mostrava o brilho vermelho da PAL2 (e o quadriculado da folha anterior): a
  folha de energia agora está na PAL0, com os magentas originais, e a paleta só muda quando a
  definição do drop muda (sem custo por quadro).

### Validação

- `scripts/test.ps1` completo e smoke do BlastEm (`SMOKE PASS`, acelerado, sem áudio, headless,
  perfil 4 com 0 VInts perdidos). O drop de míssil segue provisório (vermelho).

## 2026-11-05 16:11:00 −03:00 (America/Sao_Paulo) — Drops de energia originais e míssil no X

### Adicionado

- A orbe verde provisória da energia virou a orbe roxa original animada (quadros de
  `objects_item_r04`, remapeados para a PAL2, oito ticks por quadro). O **X** do controle de
  6 botões alterna a arma como o **START**, para o míssil ser achável.

### Validação

- `scripts/test.ps1` completo e smoke do BlastEm (`SMOKE PASS`, acelerado, sem áudio, headless:
  quadro animado da energia e míssil no quadro 4). O drop de míssil segue provisório (vermelho).

## 2026-11-05 15:55:00 −03:00 (America/Sao_Paulo) — B2: míssil não tinge a nave na PAL3

### Corrigido

- Com o míssil selecionado, a paleta dele sobrescrevia os tons da nave nos índices 10–15 da PAL3.
  A folha do míssil agora usa só os índices 0–9 e os verdes da nave (14–15), sem mudar a
  aparência dos mísseis.

### Validação

- `scripts/test.ps1` completo e smoke do BlastEm (`SMOKE PASS`, acelerado, sem áudio, headless:
  CRAM conferida com o míssil selecionado). Sem custo de RAM/VRAM.

## 2026-11-05 15:42:00 −03:00 (America/Sao_Paulo) — B3: Geemer anda em paredes e teto

### Adicionado

- O Geemer saiu da IA de solo do Zoomer: patrulha no sentido rotacional chão → parede → teto →
  parede → chão, virando de superfície no canto e na borda. A folha girada de 90° serve à parede
  (espelhada para o outro lado) e a folha do chão invertida serve ao teto.

### Validação

- `scripts/test.ps1` completo e smoke do BlastEm (`SMOKE PASS`, acelerado, sem áudio, headless:
  circuito completo no host e definição/`VFlip` por superfície no smoke). Sem medição do
  original em paredes e teto: velocidade, transições e arte de parede valem a hipótese deste porte.

## 2026-11-05 15:06:00 −03:00 (America/Sao_Paulo) — 5.4 validada no BlastEm (matar, ver e pegar)

### Adicionado

- `drops_on_screen` no smoke: matar um Zoomer agachado, ver a esfera provisória no centro do
  inimigo (quadro, posição e profundidade) e pegar os três drops — energia até o teto
  (97 → 99), míssil até a capacidade (4 → 5) e o terceiro expirando.

### Validação

- `scripts/test.ps1` completo e smoke do BlastEm (`SMOKE PASS`, acelerado, sem áudio, headless).
  A arte dos drops e as tabelas de drop do original seguem provisórias.

## 2026-11-05 15:05:00 −03:00 (America/Sao_Paulo) — 5.3 validada no BlastEm e knockback corrigido

### Corrigido

- O arremesso do dano não movia a Samus: o `mm_tick` seguinte recalculava o `vx` a partir da
  direção e cortava a subida quando o pulo não estava segurado. Agora o corpo guarda o stun
  (8 ticks) e o tick ignora a direção e preserva `vx/vy` durante ele, sem tocar na física normal.

### Adicionado

- `contact_damage` no smoke: dano de contato (99 → 94), velocidade e timers do knockback,
  deslocamento com a direção contrária segurada, invulnerabilidade de 96 ticks, segundo dano
  (→ 89) e morte com reinício na entrada da sala e energia cheia. Teste `knockback` no host.

### Validação

- `scripts/test.ps1` completo e smoke do BlastEm (`SMOKE PASS`, acelerado, sem áudio, headless).
  Efeito visual e som de dano seguem pendentes (3.6/8.2).

## 2026-11-05 04:00:00 −03:00 (America/Sao_Paulo) — 5.4 Drops visíveis (arte provisória)

### Adicionado

- Os drops aparecem na tela como esferas 8×8 (verde = energia, vermelha = míssil) e piscam nos
  últimos 2 s. A arte é **provisória**: os sprites originais dos drops não estão no repositório.
  Ela usa cores da PAL2 (`scripts/build_drop_sprite.py`), sem banco de paleta novo; os tons mudam
  se a PAL2 for tingida (B4).

### Validação

- Build e smoke do BlastEm sem regressão (0 VInts perdidos; 968 tiles de VRAM livres como antes).
  Não vi os drops em execução: o smoke não mata inimigos.

## 2026-11-05 03:00:00 −03:00 (America/Sao_Paulo) — 5.4 Drops (lógica, sem arte)

### Adicionado

- Inimigo morto por tiro deixa um drop de energia (+5) ou de míssil (+2), alternando; sem
  capacidade de míssil, só energia. O drop some em 600 ticks. Tocar nele recolhe: a energia sobe
  até o máximo e os mísseis até a capacidade, e o HUD acompanha.
- Valores, alternância e duração são **provisórios**: as tabelas de drop do original não foram medidas.

### Pendente

- Os drops ainda **não aparecem na tela**: falta escolher a arte (`res/images/objects-original-sgdk`)
  e a paleta, pois não há banco livre. Ao tocar, o contador sobe mesmo assim.

### Validação

- `scripts/test.ps1` (teste `drops`) e smoke do BlastEm sem regressão (0 VInts perdidos).
  Pegar drops não tem cenário no smoke.

## 2026-11-05 02:00:00 −03:00 (America/Sao_Paulo) — Tiros ferem e matam inimigos (base da 5.4)

### Adicionado

- Feixe, míssil e super que tocam um inimigo ativo tiram a vida dele (`damage` do tiro) e terminam
  em impacto; a 0 de vida o inimigo some. O Ripper (200 HP) segue a mesma regra por ora: o
  comportamento do original contra tiros ainda não foi medido.

### Validação

- Build e smoke do BlastEm sem regressão (0 VInts perdidos nos 8 cenários). Dano e morte de inimigos
  **não** têm cenário no smoke; ainda não foram vistos em execução.

## 2026-11-05 00:30:00 −03:00 (America/Sao_Paulo) — B1: fim dos VInts perdidos no giro atirando

### Corrigido

- O tiro varria cada pixel do trajeto com `mm_rect_blocked` (~3 linhas de varredura por pixel), a cada
  tick e para até 3 tiros. Agora testa antes uma caixa que cobre o trecho inteiro e só varre pixel a pixel
  se ela estiver bloqueada. Mesma trajetória e mesmos impactos (teste `beam_flight_matches_pixel_walk`).
- Landing Site, giro atirando: 2 VInts perdidos e 8 quadros apertados → 0 e 0 (folga mínima 21 linhas).
  Crateria 2: folga 7 → 43. Os demais cenários não mudaram.

### Validação

- `scripts/test.ps1` e smoke do BlastEm (acelerado, headless) nos 8 cenários. Hardware real não medido.

## 2026-11-04 23:30:00 −03:00 (America/Sao_Paulo) — 5.3 Dano de contato, knockback e morte

### Adicionado

- Inimigos que tocam a Samus tiram energia, a jogam para longe e dão invulnerabilidade
  de 96 ticks; durante o arremesso o direcional é ignorado.
- Ao chegar a 0 de energia, a sala reinicia na entrada com a energia cheia.

### Validação

- Build da ROM e `scripts/test.ps1` passam; smoke do BlastEm sem regressão (perfil 4 com
  os 2 VInts perdidos já conhecidos, B1). Dano e morte **não** têm cenário no smoke:
  falta validar no BlastEm (conferir também o knockback, pois `mm_tick` pode alterar o vx).

## 2026-11-05 01:00:00 −03:00 (America/Sao_Paulo) — Plano enxuto, histórico e lista de defeitos

### Melhorado

- `docs/PLANO.md` passa de 651 para 89 linhas: objetivo do porte (jogabilidade e
  aparência o mais semelhantes possível ao original), marco atual com as próximas
  tarefas em ordem e só as etapas pendentes. Menos leitura e menos tokens por conversa.
- O registro detalhado das etapas foi movido sem perdas para `docs/HISTORICO.md`.

### Adicionado

- `docs/BUGS.md`: defeitos e pendências conhecidos, com prioridade e etapa, incluindo
  os já anotados no plano (paleta do míssil, Geemer, VInts perdidos e outros).
- Fluxo em `AGENTS.md`/`CLAUDE.md`: ler plano e lista de defeitos antes de continuar,
  registrar defeitos fora do escopo e pedir playtest ao fechar cada marco.

**Validação:** referências a `docs/PLANO.md` em README, docs, agentes e scripts conferidas
e apontadas para o arquivo certo; sem mudança no jogo.

## 2026-11-04 21:31:34 −03:00 (America/Sao_Paulo) — Samus coberta pelas bordas do túnel

### Corrigido

- Terreno nas faixas superior/inferior das portas horizontais passa à frente
  da Samus ao entrar e sair. A prioridade fica restrita às bordas, sem esconder
  o sprite inteiro nem alterar colisão, animação ou a abertura central.
- Também cobre as extremidades do metal nessas faixas, conforme a composição
  inspecionada. Nenhum tile, cor ou sprite novo; custo de quatro bytes de RAM.

**Validação:** revisão independente sem bloqueantes; suíte local completa;
smoke BlastEm GDB acelerado/headless e onze capturas VDP do Landing Site,
incluindo quatro sobreposições nos dois lados/orientações. Animação, travessias
e estabilidade de heap aprovadas. Profile 4 mantém duas perdas em 300 quadros,
como a base. Faltam readback específico da Crateria 2, scrolling incremental
junto às portas e cobertura de todas as poses/portas verticais.

## 2026-11-04 21:29:55 −03:00 (America/Sao_Paulo) — Fidelidade visual do HUD

### Melhorado

- HUD com fundo preto, glifos originais branco/azul, energia separada dos números
  e contadores abaixo dos ícones. A seleção usa os tons rosa/branco disponíveis.
- Avisos de portas em português, exibidos por 120 quadros e rearmados após sair
  da condição. Indicadores permanecem visíveis; cache por estado preservado.
- Reserva de seis posições PAL0 sem mudar cores efetivas ou transparência do
  terreno das duas salas, sem novo banco/sprite e com os mesmos 37 tiles.

**Validação:** revisão independente; suíte local completa; smoke BlastEm GDB
acelerado/headless com nove capturas VDP; teste da configuração Window ao mostrar,
expirar e rearmar avisos (espelho SGDK do registrador, sem leitura direta de
registradores VDP write-only). Mini-mapa/progressão seguem pendentes.
Decisão de paleta registrada no ADR 0001.

## 2026-11-04 21:11:57 −03:00 (America/Sao_Paulo) — ROM padrão somente em out

### Corrigido

- `scripts/build.ps1` mantém a ROM para jogar em `out/rom.bin` e informa o caminho,
  sem gerar `build.bin` na raiz. README, instruções e guia de build usam a mesma saída.
- Cópia local antiga da raiz removida após confirmar que era igual à ROM padrão.

**Validação:** suíte local completa e build padrão; ROM com o mesmo SHA256
`423b528f…` da build anterior, sem mudança no jogo. O visual do HUD segue em etapa separada.

## 2026-11-04 21:07:03 −03:00 (America/Sao_Paulo) — Escalada GPT sem Astra automático

### Melhorado

- Papel GPT `decisao` usa Sol high em questão delimitada de arquitetura. Astra
  exige pedido explícito; não há medição de consumo nessa assinatura que
  justifique sua inclusão automática como opção econômica.
- Diagnóstico Sol high sem progresso encerra com evidências e dúvida concreta,
  sem abrir outro agente para repetir a investigação.

**Validação:** configuração TOML verificada, suíte local `scripts/test.ps1`
completa e `git diff --check`. Nenhuma chamada adicional a modelos para revisar
esta alteração de configuração.

## 2026-11-04 21:03:36 −03:00 (America/Sao_Paulo) — Agentes GPT e entradas por assinatura

### Adicionado

- Configuração Codex com Sol low na entrada, um filho nativo por vez e cinco
  papéis: consulta Luna low, implementação Luna medium, problemas Sol high,
  revisão Sol medium e decisão excepcional Astra low.
- Alvos T3 com `reasoningEffort` e `serviceTier: default`, mantendo os filhos
  no provedor escolhido, sem habilitar cobrança extra ou API paga.

### Melhorado

- README, guia e prompts explicitam as entradas T3: Claude/Sonnet 5.5 low ou
  Codex/GPT-6.1 Sol low, conforme a assinatura usada. Entrega com commit/push
  fica exclusivamente no coordenador quando houver delegação.

**Validação:** TOML e campos verificados com `tomllib`, leitura de configuração
por `codex features list`, conferência por Luna low via T3, suíte local
`scripts/test.ps1` completa e `git diff --check`. O CLI não aceita
`--strict-config` com `features`; essa checagem não foi usada como evidência.
Os cinco papéis nativos ainda não foram exercitados de ponta a ponta.

## 2026-11-04 20:56:17 −03:00 (America/Sao_Paulo) — Agentes com uso controlado

### Adicionado

- Cinco agentes Claude com modelo, esforço, ferramentas e limite de turnos:
  consulta (Haiku low), implementação (Sonnet low), problemas (Sonnet high),
  revisão (Sonnet medium) e decisão excepcional (Opus low).
- Configuração local do projeto para Sonnet 5.5 low e guia `docs/AGENTES.md`
  com os alvos T3, limites da automação e orientação para a assinatura Claude.

### Melhorado

- Regras de encaminhamento por risco e incerteza, sem delegações triviais,
  escritores concorrentes ou ciclos de tentativas sem novas evidências.
- Revisão independente proporcional ao risco e entrega centralizada no
  coordenador. Não habilita cobrança extra nem altera o comportamento do jogo.

**Validação:** conferência de configuração por Haiku via T3 com alvo low,
campos e JSON verificados localmente, suíte `scripts/test.ps1` completa e
`git diff --check`. Os cinco papéis não foram exercitados de ponta a ponta;
o teste T3 confirma a delegação Haiku, não o carregamento nativo de cada agente.

## 2026-11-04 20:47:44 −03:00 (America/Sao_Paulo) — Tiro sem custo de divisão (8.4, segunda parte)

### Corrigido

- Atirar durante o salto perdia quadros. O quadro em que o tiro nasce traçava o canhão com duas multiplicações e
  duas divisões de 32 bits por passo (software no 68000): cerca de 150 linhas de varredura num disparo de 18 passos
  (mais da metade do quadro) e mais de 224 num de 30. O traçado agora é incremental, sem divisão, e testa o trecho
  inteiro de uma vez. O ponto de impacto é o mesmo de antes. Disparo de 18 passos: ~150 → ~35 linhas.

### Melhorado

- Giro atirando no BlastEm NTSC, em 300 quadros: Landing Site 17 → 2 VInts perdidos, Crateria 2 9 → 0.
  Desde o início desta investigação: 30 → 2 e 16 → 0.

### Limites

- **Ainda sobram 2 VInts perdidos** no giro atirando do Landing Site na build final (foi 1 numa build com código de teste a mais). Os cenários sem
  tiro seguem em 0. Medido só no BlastEm NTSC; hardware real não foi medido.

**Validação:** suíte local `scripts/test.ps1` completa, com o novo `cannon_trace_matches_formula` (compara o ponto
de impacto com a fórmula antiga em ~1,1 milhão de casos: paredes, as duas rampas e portas; uma mutação proposital
foi detectada); smoke no BlastEm via GDB, acelerado, sem áudio e headless, com `MM_SMOKE_FAILURE=0x0`.
Plano da tarefa em `docs/plans/desempenho-saltos.md`.

## 2026-11-04 20:43:33 −03:00 (America/Sao_Paulo) — HUD só refeito quando muda (8.4, primeira parte)

### Adicionado

- O smoke mede oito cenários de 300 quadros (parado, andando, pulos e giros, com e sem tiro, nas duas salas) e
  imprime `PROFILE_<n>_LEFT_MIN/TIGHT/MISSED/DMA`: folga em linhas de varredura, quadros apertados, VInts perdidos
  e maior fila de DMA. Só informa, não reprova.

### Melhorado

- O painel de energia e munição era recalculado todo quadro (~25 linhas de varredura, cerca de um décimo do
  quadro no BlastEm NTSC). Agora só é recalculado quando energia, munição ou arma selecionada mudam.
  CPU média de 8 quadros: parado 70% → 60%, giro 76% → 65%. Folga mínima no giro andando: 21 → 47 linhas.

### Limites

- **Saltar atirando ainda perde quadros**: giro atirando no Landing Site 30 → 17 VInts perdidos em 300 quadros;
  na Crateria 2, 16 → 9. A causa seguinte medida é o `mm_weapon_tick` com tiros no ar. Só pular, sem atirar, não
  perde quadros em nenhum cenário. Medido no BlastEm NTSC; hardware real não foi medido.

**Validação:** suíte local `scripts/test.ps1` completa (inclui `mm_hud_state_equal`); smoke no BlastEm via GDB,
acelerado, sem áudio e headless, com `MM_SMOKE_FAILURE=0x0`; ROM de teste e ROM padrão reconstruídas.
Plano da tarefa em `docs/plans/desempenho-saltos.md`.

## 2026-11-04 20:22:45 −03:00 (America/Sao_Paulo) — Guia de pedidos para agentes

### Adicionado

- `PROMPTS.md` com exemplos para triagem, slowdowns, tiro durante a corrida,
  HUD e retomada após recusas amplas, além de orientações para evitar pedidos
  ambíguos, hipóteses tratadas como fatos e autorizações inventadas.
- Link no README para o guia. Nenhuma mudança no comportamento do jogo.
- Exemplos marcados como Markdown (`md`) para realce de sintaxe no guia.

**Validação:** suíte local `scripts/test.ps1` completa e `git diff --check`.

## 2026-11-04 20:21:55 −03:00 (America/Sao_Paulo) — Contexto do porte para agentes

### Melhorado

- Instruções de escopo para avaliar cada operação sem recusar todo o projeto por
  ser um porte; eventuais impedimentos devem ser específicos, preservando o
  trabalho independente e sem presumir direitos sobre recursos de terceiros.
- `CLAUDE.md` importa as regras e a memória do projeto e adapta o ciclo de
  evidências do Craft Anything para investigar HUD, tiro e desempenho. A mudança
  é documental: não altera o jogo nem garante a aceitação de tarefas pelo Claude.

**Validação:** suíte local `scripts/test.ps1` completa e `git diff --check`.

## 2026-11-02 22:35:00 −03:00 (America/Sao_Paulo) — Geemer, núcleo e arte (5.2, quinta parte)

### Adicionado

- Geemer no alto da Crateria 2 em `(160, 128)`: 15 HP, 5 de dano, corpo 16x16 e a mesma
  velocidade do Zoomer; reusa a IA de solo que cai, anda e vira em paredes e beiradas.
- Sprite de 24x32 com 3 quadros remapeado para a PAL1 por `scripts/build_geemer_sprite.py`.
- `enemy_geemer` no host e `enemy_geemer_art` no smoke; o smoke confere que o spawn não
  nasce dentro da colisão e que o sprite segue posição e quadro.

### Corrigido

- O `enemy_walker` sintético do smoke não zerava os sprites da sala anterior antes de trocar
  o pool; com um Geemer na sala, o sprite 0 continuava apontando para outra folha e travava
  o primeiro `game_update`. O teste agora salva, limpa e restaura `enemy_sprites`.

**Validação:** suíte do host (incluindo `enemy_geemer`), smoke no BlastEm via GDB com
`MM_SMOKE_FAILURE=0x0` e `MM_SMOKE_ENEMY_FAILURE=0x0`; ROM de teste e ROM padrão reconstruídas.

## 2026-11-02 21:25:00 −03:00 (America/Sao_Paulo) — Ripper, núcleo e arte (5.2, quarta parte)

### Adicionado

- Ripper na Crateria 1 em `(440, 552)`: 200 HP, 5 de dano e corpo 8x4 do cabeçalho original.
  Voa em altura fixa pelo corredor e vira ao encontrar uma parede.
- Sprite de 24x16 com 3 quadros remapeado para a PAL1 por `scripts/build_ripper_sprite.py`,
  no ciclo original A, B, A, C.
- `MmEnemyDef` ganhou a direção inicial; o Ripper nasce virado para a esquerda.

**Validação:** suíte do host (incluindo `enemy_ripper`), smoke no BlastEm via GDB com
`enemy_ripper_art`; ROM de teste e ROM padrão reconstruídas.

## 2026-11-02 20:10:00 −03:00 (America/Sao_Paulo) — Skree, núcleo e arte (5.2, terceira parte)

### Adicionado

- Skree na Crateria 1 em `(128, 768)`: 15 HP, 10 de dano e corpo 8x12 do cabeçalho original.
  Fica pendurado girando as asas, prepara por 16 ticks quando a Samus passa embaixo, mergulha na
  diagonal (2 px/tick vertical, 0,5 px/tick horizontal) e enterra no chão.
- Sprite de 32x32 com 8 quadros remapeado para a PAL1 por `scripts/build_skree_sprite.py`;
  quadros 0..3 pendurado e 4..7 no mergulho.
- `mm_enemy_tick` passa a receber o corpo da Samus, para comportamentos que miram no jogador.

**Validação:** suíte do host (incluindo `enemy_skree`), smoke no BlastEm via GDB com
`enemy_skree_art`; ROM de teste e ROM padrão reconstruídas.

## 2026-11-01 22:55:00 −03:00 (America/Sao_Paulo) — Zoomer, arte e spawn (5.2, segunda parte)

### Adicionado

- Zoomer visível na Crateria 1: sprite de 24x24 com 6 quadros, animação de 8 ticks por quadro,
  espelhamento conforme a direção, profundidade abaixo de Samus e spawn em `(400, 1216)`. A arte
  original foi remapeada para a PAL1 da sala por `scripts/build_zoomer_sprite.py`.
- Entrada 15 das paletas de fundo do Landing Site e da Crateria 2 definida como amarelo
  `(224,224,0)`, sem alterar os pixels dos mapas.

**Validação:** suíte do host (incluindo `enemy_zoomer`), smoke no BlastEm via GDB com
`enemy_zoomer_art` e a nova vista `zoomer` reconstruída da VRAM/CRAM; ROM de teste e ROM padrão
reconstruídas.

## 2026-11-01 19:55:00 −03:00 (America/Sao_Paulo) — Zoomer, núcleo (5.2, primeira parte)

### Adicionado

- `MM_ENEMY_ZOOMER` no núcleo de inimigos: 15 HP, 5 de dano, corpo 16x16 e velocidade provisória
  de 0,5 px/tick, reusando o comportamento de solo que cai, anda e vira em paredes e beiradas.
  Ainda não há sprite, paleta, animação nem spawn nas salas.

**Validação:** `enemy_zoomer` no host; suíte completa e smoke no BlastEm via GDB sem falhas;
ROM de teste reconstruída.

## 2026-11-01 16:40:00 −03:00 (America/Sao_Paulo) — Entidade de inimigo, núcleo (5.1)

### Adicionado

- Núcleo `core/enemy.c`: pool estático de 16 inimigos, tabela de comportamentos por ponteiro de
  função e o comportamento provisório `walker`, que cai, anda e vira em paredes e beiradas com a
  mesma colisão da Samus. `enter_room` cria os spawns da sala e `game_update` roda um tick por
  inimigo. Ainda não há arte, paleta nem animação (5.2), e as salas seguem sem inimigos.

**Validação:** `enemy_walker` no host; smoke no BlastEm via GDB com `game_update` sem falhas;
ROM padrão reconstruída.

## 2026-11-01 12:00:00 −03:00 (America/Sao_Paulo) — Energia e dano, primeira parte (5.3)

### Adicionado

- Módulo `core/health.c`: energia, tanques, dano com 96 ticks de invulnerabilidade, empurrão
  (knockback), recuperação limitada ao máximo e morte. A HUD passa a ler esse estado.
  Ainda não há fonte de dano no jogo; ela vem com os inimigos (5.1/5.2).

**Validação:** `health_rules` no host (todos os testes passaram); smoke no BlastEm via GDB
sem falhas; ROM padrão reconstruída.

## 2026-10-28 01:05:00 −03:00 (America/Sao_Paulo) — Barra de status (7.1.1)

### Adicionado

- Barra de status no alto da tela, como no Super Metroid: tanques, `ENERGY 99`,
  ícones de míssil e super com contadores e ícone verde para a arma selecionada.
  Os avisos das portas passam para a terceira linha da barra.
- A barra fica na frente dos sprites, usa só cores da Power Suit (PAL2) e uma
  fonte opaca. Custo: 37 tiles de VRAM e 82 bytes de RAM.

### Melhorado

- O smoke confere a barra pela VRAM e pela CRAM, e a reconstrução das vistas
  compõe o plano WINDOW.

**Validação:** `scripts/test.ps1` (inclui `hud_cells` e os recursos da barra),
build `-SmokeTest` e `python scripts/smoke_test.py --capture-scenes`: `SMOKE PASS`,
acelerado, sem áudio, headless; oito vistas com a barra opaca. O smoke também passou
com atrasos artificiais de 10, 40, 120 e 300 iterações por quadro.

## 2026-10-28 00:49:48 −03:00 (America/Sao_Paulo) — Canal de som inexistente travava o emulador

### Corrigido

- O clique de troca de arma tocava no canal PCM 4, que o XGM2 não tem. A escrita
  caía fora da tabela do driver de som do Z80, que passava a escrever na ROM e,
  dependendo do tempo de cada quadro, congelava o BlastEm. O clique agora usa o
  canal 3, o mesmo dos tiros.
- O smoke falha se o BlastEm registrar escritas do Z80 na área de banco, sinal
  de driver corrompido. A verificação das vistas usa o mesmo Python do smoke.

**Validação:** `scripts/test.ps1`, build `-SmokeTest` e
`python scripts/smoke_test.py --capture-scenes`: `SMOKE PASS` em 10,1 s, acelerado,
sem áudio, headless, oito vistas conferidas. Antes da correção, um atraso artificial
de 10, 40 ou 300 iterações por quadro travava o smoke; depois, todos passam, e as
~20 mil escritas indevidas do Z80 no log caem para zero.

## 2026-10-23 21:58:24 −03:00 (America/Sao_Paulo) — Fundo e prioridade das portas (6.6.4)

### Melhorado

- Porta completa de 32×64 com transparência real no lugar da faixa opaca de
  16×64; a tampa azul gravada no mapa foi removida pela máscara original e o
  metal fica à frente da Samus. Some o retângulo preto que cobria o cenário.
  Custo: 32 tiles por porta, mesmos 16 sprites de hardware, sem RAM nova.

### Corrigido

- Troca da paleta do tiro (PAL3) passa a entrar na fila de DMA do VBlank. O DMA
  imediato no meio do quadro competia com o VBlank e corrompia o comando do VDP,
  congelando o BlastEm logo após disparar um míssil.
- Smoke: removido o modo benchmark (`-b`), que derrubava o BlastEm; a saída do
  emulador vai para `tests/out/blastem.log`. Leituras de CRAM e textos do smoke
  protegidos contra o VBlank.

**Validação:** `scripts/test.ps1 -Compiler gcc`, `tests/check_assets.py`, build
`-SmokeTest`, `python scripts/smoke_test.py`: `SMOKE PASS` em 12,1 s, acelerado,
sem áudio, headless; zero VInts perdidos, heap estável. `--capture-scenes` e
`scripts/check_room_video.py`: oito vistas, com 532 e 420 pixels da Samus cobertos
pelo metal nas portas oeste e leste.

## 2026-10-22 22:02:24 −03:00 (America/Sao_Paulo) — Smoke acelerado e headless

### Corrigido

- Negociação GDB com `qSupported` desativado, IPv4 e timeout remoto explícito;
  preserva a execução acelerada sem áudio. Headless agora é o padrão, `--visible`
  exige monitor secundário. AGENTS.md proíbe usar tempo real como contorno de falha.
- O resultado informa duração e modo para tornar regressões de tempo visíveis.

**Validação:** build SGDK `-SmokeTest` e `python scripts/smoke_test.py`:
`SMOKE PASS` em 11,5 s, acelerado, sem áudio, headless; heap estável e zero
VInts perdidos nos saltos medidos. Nenhuma alteração de configuração global do PC.

## 2026-10-22 21:56:11 −03:00 (America/Sao_Paulo) — Moonwalk frontal (3.3.5)

### Adicionado

- Moonwalk frontal no chão, ligado por padrão: tiro segurado e direção para
  trás mantêm o canhão, com entrada parada, 0,5 px/tick e seis quadros de
  16 ticks. Soltar tiro permite virar; perder o chão encerra a animação.
- Duas capturas headless do original com a opção ligada, preservadas com
  origem e limites. Host e ROM comparam 110 posições e quadros por lado;
  host cobre também saída, paredes, bordas e opção desativada.
- Doze desenhos na ROM e 4 bytes por corpo no 68000; reserva de VRAM mantida.
  Piso controlado: mais 2 KB estáticos apenas no smoke.

**Validação:** `scripts/test.ps1 -Compiler gcc`, build SGDK `-SmokeTest`,
`python scripts/smoke_test.py --realtime --timeout 180`: `SMOKE PASS` via GDB
no monitor secundário sem ativação. Heap estável nas três viagens; zero VInts
perdidos; CPU máxima média 40/45%, DMA 912/1.032 bytes nos saltos medidos.
Limites: diagonais e transições BF/C0 ainda pendentes; entrada com velocidade
prévia, rampas e demais combinações não comprovadas pela referência plana.

## 2026-10-22 21:43:44 −03:00 (America/Sao_Paulo) — Pouso atirando (3.3.4)

### Adicionado

- Poses E6/E7 no pouso com tiro frontal: cinco ticks no quadro 0 e dois no 1,
  medidos nos dois sentidos no Mesen headless. Capturas e origem arquivadas.
- Smoke compara os sete quadros do sprite após VBlank, volta à pose parada,
  prioridade da mira e cancelamento ao andar. Quatro desenhos novos na ROM,
  sem aumentar a reserva de VRAM ou a struct do jogo; fixture de 2 KB só no smoke.

**Validação:** `scripts/test.ps1 -Compiler gcc`, build SGDK `-SmokeTest` e
`python scripts/smoke_test.py --realtime`: `SMOKE PASS` via GDB no monitor
secundário, sem ativação. Heap estável em três viagens, zero VInts perdidos;
CPU máxima média 39/45%, DMA 912/1.032 bytes nos saltos medidos. Duas tentativas
aceleradas anteriores falharam na negociação GDB antes da execução da ROM.
Limites: salto normal, tiro frontal segurado e equipamento do save de referência.

## 2026-10-22 21:37:00 −03:00 (America/Sao_Paulo) — Saída do wall jump (3.3.3)

### Corrigido

- O chute de parede preserva a posição no primeiro tick e começa a acelerar no
  seguinte, com caixa transitória de 24 px antes dos 38 px. Reutiliza o cache
  original, sem nova execução do Mesen, novos tiles ou campos de RAM.
- Testes host e ROM comparam 80 velocidades laterais por lado, posição inicial,
  caixas e animação. O teste de subida libera o botão entre chutes sucessivos.

**Validação:** `scripts/test.ps1 -Compiler gcc`, build SGDK `-SmokeTest` e
`python scripts/smoke_test.py`: `SMOKE PASS` via GDB no monitor secundário,
sem ativação. Heap estável em três viagens; zero VInts perdidos nos saltos.
A aplicação à esquerda é simétrica; trajetória vertical completa não comprovada.

## 2026-10-22 21:33:03 −03:00 (America/Sao_Paulo) — Animação do wall jump (3.3.2)

### Melhorado

- O chute de parede mantém a pose durante o giro no ar e usa os tempos do cache
  original `wall_open`: dois quadros de cinco ticks e ciclo de giro 3/2 ticks.
  A caixa de 38 px permanece no chute; o relógio visual é reiniciado ao sair,
  evitando índices fora da tira normal após atirar. Sem novos tiles ou RAM na ROM padrão.
- A build de smoke gera as expectativas diretamente das medições versionadas.
  Host e ROM comparam 80 quadros por lado e verificam interrupção por tiro e pouso.

**Validação:** `scripts/test.ps1 -Compiler gcc`, build SGDK `-SmokeTest` sem novos
avisos e `smoke_test.py --capture-scenes`: `SMOKE PASS`, máscara zero e seis cenas
VDP aprovadas. BlastEm no monitor secundário via GDB; heap estável nas viagens,
CPU máxima média nos saltos medidos 39/45%, DMA 912/1.032 bytes, VInts perdidos zero.
Não executado Mesen. Limites: medição original só para a direita; saída física
um tick antecipada e caixa transitória do primeiro tick ainda pendentes.

## 2026-10-22 21:04:35 −03:00 (America/Sao_Paulo) — Aviso de porta sem travamento

### Corrigido

- A atualização do aviso de porta bloqueia interrupções durante os comandos de
  escrita no VDP, evitando conflito com scroll/DMA do VBlank e o travamento no BlastEm.
- Restaurado `ROOM NOT BUILT YET` na borda da porta leste inferior do Landing Site,
  cuja sala de destino ainda não foi construída.
- Removido o reposicionamento temporário de depuração; o smoke entra e sai da
  porta três vezes, confere o texto, sua remoção e a permanência na mesma sala.

**Validação:** `scripts/test.ps1 -Compiler gcc`, build SGDK `-SmokeTest` e
`smoke_test.py --capture-scenes`: `SMOKE PASS`, seis cenas VDP aprovadas,
heap estável nas três viagens entre salas e nenhum VBlank perdido nos saltos
medidos. BlastEm visível no monitor secundário, via GDB, sem retirar o foco.

## 2026-10-21 22:34:00 −03:00 (America/Sao_Paulo) — Mísseis e supers na ROM (4.3.2)

### Adicionado

- **START** troca a arma em jogo (Power Beam → míssil → super, pulando compartimentos vazios);
  X continua reservado para cancelar item no controle de 6 botões.
- `res/images/player/missile.png` (gerada por `scripts/build_missile_sheet.py`): uma folha de
  16 quadros 16×16 com os oito quadros do míssil e os oito do super, na ordem de direção do beam,
  em 11 cores opacas mais transparência.
- Enquanto a arma está selecionada ou há projétil na tela, a PAL3 usa a paleta da folha de mísseis;
  ao voltar para o beam (inclusive automaticamente quando a munição zera) a PAL3 do beam é
  restaurada. A seleção pedida durante um tiro fica pendente até o projétil e o impacto saírem.
- Sons de míssil, super e clique de troca (`missile_sfx`, `super_sfx`, `select_sfx`), nos canais 3
  e 4, e impacto do míssil desenhado com o quadro do beam (a arte própria entra com as explosões).

### Corrigido

- O míssil e o super não avançam no tick em que nascem, como medido no original (o beam mantém o
  avanço imediato). Mísseis abrem portas azuis; vermelhas e verdes já estavam no núcleo desde 4.3.1.

**Validação:** `./scripts/test.ps1 -Compiler gcc` (todos os testes de núcleo, incluindo
`measured_missiles` e `missile_loadout`) e `./scripts/build.ps1 -SmokeTest` seguido de
`python scripts/smoke_test.py` no BlastEm via API GDB: `SMOKE PASS`, com o novo check
`missile_weapon` (START, paleta, quadro por direção, munição, porta azul abrindo com o míssil,
super e persistência de munição/seleção na troca de sala). Limites: sem arte de explosão, um
projétil por disparo de super e contador de munição apenas na 7.1.

## 2026-10-21 22:19:00 −03:00 (America/Sao_Paulo) — Núcleo de mísseis e super mísseis (4.3.1)

### Adicionado

- `src/core/weapon.c` ganhou seleção de arma (`MM_WEAPON_BEAM/MISSILE/SUPER`), munição
  (`missiles`/`supers`) e o tipo do tiro em `MmBeam.kind` (`MM_SHOT_*`, agora em
  `inc/core/projectile.h`), compartilhado com as portas.
- Física medida no original: mísseis saem a 1,0 px/tick por eixo e aceleram 80 Q8.8 no
  cardinal e 70 na diagonal; supers aceleram 256 no cardinal e 182 na diagonal (tabela
  `SuperMissileAccelerations`, sem o `$0010` genérico). Dano 100/300 e cadência 10/20 ticks.
- Mísseis e supers só disparam em um toque novo (sem repetição), consomem munição, voltam para
  o beam quando a munição zera e não têm tempo de vida: somem na parede ou fora da tela. A troca
  de arma pedida por `mm_weapon_cycle` fica pendente enquanto há tiro na tela, porque a paleta
  do projétil muda com o tipo.
- O tiro que para na tampa de uma porta agora informa seu tipo (`beam->kind`) ao `mm_lock_hit`:
  vermelha aceita mísseis e supers, verde só supers.
- Munição e seleção sobrevivem à troca de sala (`mm_weapon_clear_shots`); o carregamento inicial
  de 5 mísseis e 0 supers é provisório até os itens coletáveis (7.2).

**Validação:** `./scripts/test.ps1 -Compiler gcc` (novos `measured_missiles` e
`missile_loadout`, incluindo as 48 amostras de velocidade medidas no Mesen, arquivadas em
`tests/reference/super_metroid/{missile_right,missile_up_right,super_right}.csv.gz` e
`tests/out/sm_missiles.h`) e build SGDK da ROM normal. Ainda não há controle nem arte de
míssil na ROM: entram na 4.3.2.

## 2026-10-21 21:41:33 −03:00 (America/Sao_Paulo) — Tampa de porta animada com a arte original (6.6.3)

### Adicionado

- A tampa da porta virou um sprite de 16×64 px com os cinco quadros originais de
  `doors_door_r00`: fechada, três formas de abertura de 6 ticks e batente aberto. O cenário
  continua com a porta fechada e o sprite opaco cobre a faixa durante a abertura.
- `scripts/build_door_cap.py` gera `res/images/doors/door_cap.png` na PAL1 do Landing Site;
  pixels transparentes viram preto opaco para o azul do fundo não vazar.
- Portas criadas antes de Samus e feixes, com profundidade explícita: a Samus e os tiros passam
  na frente da tampa.

### Melhorado

- O smoke no BlastEm confere quadro, espelhamento, posição, visibilidade e profundidade da
  tampa nos quadros 1–4, além de manter ocultos os sprites de portas inexistentes.

### Corrigido

- A nota da 6.6.1 dizia que só o bojo azul de 8 px mudava. A faixa que muda tem 16 px: os
  quadros 3 e 4 também trocam o metal em x=16..23, e o quadro 4 deixa o batente aberto.

**Limites:** portas verticais ficam ocultas (nenhuma sala construída tem uma); a PAL1 da
Crateria 2 não tem cores de porta e sua área de porta é preta, então a tampa reaproveita a
paleta do Landing Site sem regressão visível.

**Validação:** `./scripts/test.ps1 -Compiler gcc`, build SGDK `-SmokeTest` e
`python scripts/smoke_test.py`: `SMOKE PASS` via GDB no BlastEm, sem ativar a janela. Custo:
2 sprites de hardware e 16 tiles por porta; oito portas reservam 16 sprites e 128 tiles, dentro
da região de 420 tiles do `SPR_init()`.

## 2026-10-21 20:53:08 −03:00 (America/Sao_Paulo) — Portas abrem com tiro e só então deixam passar (6.6.2)

### Adicionado

- A tampa de cada porta fechada entra na colisão da sala a cada tick: bloqueia a Samus e os
  feixes como uma parede. Um feixe que para sobre a tampa vale como tiro daquela porta, usando
  a caixa de 5×5 do projétil para alcançar a borda; a porta azul começa a abrir no impacto.
- A travessia de sala exige a porta já aberta, após os 18 ticks medidos. Ao entrar numa sala, a
  porta par da sala de origem fica aberta atrás da Samus.
- `RoomDoorDef.link` liga cada porta desenhada à porta correspondente no grafo do mundo; o
  exportador emite o índice e o jogo resolve a porta de chegada pelo `peer` da porta de origem.

### Melhorado

- O smoke no BlastEm passa a cobrir o ciclo das portas: porta sem rota bloqueia, abre com um
  tiro e deixa a Samus na faixa sem trocar de sala; a rota leste faz três idas e voltas, com a
  porta par aberta em cada chegada e heap estável.

**Validação:** `./scripts/test.ps1 -Compiler gcc` (novo caso da caixa do tiro em `door_locks`),
build SGDK `-SmokeTest` e `python scripts/smoke_test.py`: `SMOKE PASS` via GDB no BlastEm, sem
ativar a janela. Heap livre igual em três viagens: 26.600 bytes.

## 2026-10-21 17:50:31 −03:00 (America/Sao_Paulo) — Mira diagonal de seis botões (3.3.1)

### Adicionado

- Y/Z miram na diagonal acima/abaixo sem andar, em pé ou agachada, com oito poses
  originais e origem do feixe calculada por pose. Y+Z retornam à mira do direcional.
- Testes das duas posturas e direções, soltura, poses na ROM e direção dos disparos.

**Validação:** `scripts/test.ps1 -Compiler gcc`, build SGDK `-SmokeTest` e
`python scripts/smoke_test.py`: `SMOKE PASS` via GDB no BlastEm, sem ativar a janela.
Sem VInts perdidos nas medições; heap estável nas três viagens entre salas.

## 2026-10-20 20:40:00 −03:00 (America/Sao_Paulo) — Núcleo de portas com tampa e cores (6.6.1)

### Adicionado

- `mm_door_cap`, sólidos extras em `MmWorld` e `src/core/doorlock.c`: a tampa de uma porta
  fechada bloqueia Samus e tiros; abrir exige o tiro da cor (azul: qualquer um; vermelha:
  5 mísseis ou 1 super; verde: super). Duração do quadro de abertura provisória (não medida).

Duração medida no original (3 formas de 6 quadros, 18 quadros do impacto à passagem), arquivada em
`tests/reference/super_metroid/door_open` (`sm_reference_cache.py import-door`).

**Validação:** `scripts/test.ps1` com o novo `door_locks` (geometria da tampa nas quatro
orientações, regras por cor, Samus parada pela tampa e livre depois, tiro barrado). O jogo
ainda não usa o núcleo (6.6.2).

## 2026-10-20 20:10:00 −03:00 (America/Sao_Paulo) — Tabela do mundo na ROM (6.5.3)

### Adicionado

- `world_nodes[34]` na ROM (`src/world_map.c`, gerado de `rooms/world.json`) e o núcleo
  `src/core/worldmap.c`: alcançabilidade a partir de uma sala, sala do catálogo de cada nó e
  verificação de que toda porta é respondida pela porta par. Concluída a etapa 6.5.

**Validação:** `scripts/test.ps1` (novo teste do mapa: 29 salas alcançáveis do Landing Site,
5 no enclave da Forgotten Highway) e `SMOKE PASS` no BlastEm via GDB, com a conferência da
tabela embutida; `build.bin` refeito. Só Landing Site e a substituta da `93AA` são jogáveis.

## 2026-10-20 19:50:00 −03:00 (America/Sao_Paulo) — Portas ligadas ao grafo real (6.5.2)

### Melhorado

- As portas dos mapas Tiled apontam para o grafo de Crateria (`world_node` no mapa, `link` na
  porta). O exportador deriva sala de destino e ponto de chegada de `rooms/world.json` e
  recusa porta na parede errada, fora da posição do original, repetida ou ausente. A rota
  Landing Site ↔ Crateria 2 deixa de ser escrita à mão: Crateria 2 representa a sala `93AA`.

**Validação:** `tests/check_rooms.py` (novos casos de recusa), `tests/check_world.py` e
`scripts/test.ps1`; os oito arquivos gerados saíram byte a byte idênticos, portanto a ROM
não mudou.

## 2026-10-20 19:25:00 −03:00 (America/Sao_Paulo) — Grafo real de Crateria (6.5.1)

### Adicionado

- `scripts/extract_world.py` e `rooms/world.json`: as 34 salas de Crateria do original, com
  tamanho, posição no mapa e as 80 portas (parede, posição, sala de destino, chegada).
  Nenhum dado da ROM é guardado, só o desenho do mapa. 29 salas se ligam ao Landing Site por
  portas de Crateria; 5 (Forgotten Highway) só pelo Wrecked Ship e por Maridia.
- `scripts/world_graph.py` e `tests/check_world.py`, ligado a `scripts/test.ps1`.

**Validação:** `scripts/test.ps1` completo (gcc do host), incluindo o novo teste: grafo
simétrico, chegadas dentro das salas, alcançabilidade e as quatro portas do Landing Site
idênticas às de `rooms/crateria_1.tmj`. O jogo ainda não usa o grafo (6.5.2).

## 2026-10-20 19:23:35 −03:00 (America/Sao_Paulo) — Smoke no BlastEm sem limite de 60 fps

### Melhorado

- `scripts/smoke_test.py` roda o BlastEm sem a trava de tempo real: o driver de áudio
  `disk` do SDL com atraso zero, definido só no processo do teste, deixa a emulação
  correr na velocidade da CPU. O smoke completo passou de ~58 s para ~11 s, sem mudar
  a configuração do usuário. `--realtime` mantém o comportamento anterior.

**Validação:** smoke completo oculto, visível no monitor secundário e com
`--capture-scenes`; todas as linhas `MM_SMOKE_*`, `NORMAL_*`, `SPIN_*`, `VRAM_*` e
`HEAP_*` idênticas às da execução em tempo real.

## 2026-10-20 20:45:00 −03:00 (America/Sao_Paulo) — Orçamentos de VRAM, heap e ROM (6.4)

### Adicionado

- `game_room_fits_vram`: uma sala cujos tilesets não cabem na VRAM de usuário é
  recusada. `game_change_room` devolve FALSE antes de mexer na sala atual; `game_init`
  falha com mensagem em vez de sobrescrever os tiles de sprites.
- O smoke mede e imprime VRAM disponível e usada por sala e o heap livre antes e depois
  de cada uma de três idas e voltas pelas portas; falha se faltar VRAM ou se sobrar vazamento.

### Melhorado

- Orçamentos medidos e registrados em `docs/PLANO.md` (6.4): 1.005 tiles de VRAM livres
  (Landing Site usa 437, Crateria 2 usa 121), 26.972 bytes de heap sem perda pelas trocas,
  ROM em 1,44 MB de 4 MB. Decisão: a colisão segue em 1 byte por tile 8×8 (≈5% da ROM).

**Validação:** smoke completo no BlastEm via GDB com as métricas acima; as três idas e voltas
devolvem exatamente os mesmos 26.972 bytes. Regressões do host inalteradas (sem mudança no núcleo).

## 2026-10-20 20:45:00 −03:00 (America/Sao_Paulo) — Orçamentos de VRAM, heap e ROM (6.4)

### Adicionado

- `game_room_fits_vram`: uma sala cujos tilesets não cabem na VRAM de usuário é
  recusada. `game_change_room` devolve FALSE antes de mexer na sala atual; `game_init`
  falha com mensagem em vez de sobrescrever os tiles de sprites.
- O smoke mede e imprime VRAM disponível e usada por sala e o heap livre antes e depois
  de cada uma de três idas e voltas pelas portas; falha se faltar VRAM ou se sobrar vazamento.

### Melhorado

- Orçamentos medidos e registrados em `docs/PLANO.md` (6.4): 1.005 tiles de VRAM livres
  (Landing Site usa 437, Crateria 2 usa 121), 26.972 bytes de heap sem perda pelas trocas,
  ROM em 1,44 MB de 4 MB. Decisão: a colisão segue em 1 byte por tile 8×8 (≈5% da ROM).

**Validação:** smoke completo no BlastEm via GDB com as métricas acima; as três idas e voltas
devolvem exatamente os mesmos 26.972 bytes. Regressões do host inalteradas (sem mudança no núcleo).

## 2026-10-20 20:10:00 −03:00 (America/Sao_Paulo) — Transição entre salas (6.3)

### Adicionado

- Ao empurrar a faixa de 8 px na borda externa de uma porta com destino, o jogo
  escurece, troca tiles, mapas, colisão e paletas, coloca a Samus no ponto de chegada
  (mantendo o lado para o qual olha) e clareia. `game_change_room` faz a troca sem
  reiniciar sprites nem música.
- Rota provisória para exercitar a mecânica: porta leste do Landing Site ↔ porta oeste
  de Crateria 2 (nova, em `rooms/crateria_2.tmj`). A topologia real fica para a 6.5.
- `mm_door_rect`/`mm_door_touched` no núcleo, com teste no host para as quatro direções.

### Melhorado

- `game_init` compartilha o carregamento de sala com a transição.
- Exportador e smoke usam o tamanho real da porta por direção (32×64 ou 64×32); o smoke
  valida também que cada destino de porta é um ponto livre da sala de chegada.
- O timeout padrão do smoke passou de 45 para 120 s (o teste completo leva cerca de 50 s).

**Validação:** regressões do host; smoke no BlastEm via GDB atravessando as portas de
verdade (ida e volta), conferindo VRAM, CRAM, colisão, posição e lado em cada chegada,
e que a porta sem rota não transiciona. As seis vistas do Landing Site continuam
idênticas pixel a pixel depois da ida e volta. O fade em si não foi capturado quadro a
quadro; só seus estados inicial e final. Sem rolagem entre salas; a Samus reinicia em pé.

## 2026-10-20 19:03:00 −03:00 (America/Sao_Paulo) — Exportador de salas (6.2)

### Adicionado

- `rooms/*.tmj`: cada sala é um mapa Tiled com colisão, spawn, zonas de câmera,
  portas e inimigos. `scripts/export_rooms.py` gera `src/map_<id>.c`, `inc/map_<id>.h`,
  `res/<id>.res` e o catálogo `inc/map.h`/`src/map.c`; `--check` acusa arquivo gerado
  desatualizado. Crateria 1 e 2 foram convertidas dos arrays escritos à mão.
- `tests/check_rooms.py`, no `scripts/test.ps1`: confere os arquivos gerados, que pintar
  um tile altera só aquela célula, que porta/inimigo/zona aparecem nas tabelas e que
  mapas inválidos (célula vazia, spawn ou porta fora do mapa, destino inexistente,
  tamanho de imagem divergente, sala fora do índice) são recusados.

### Melhorado

- O build de smoke compila todo `src/map*.c`; uma sala nova não exige editar o script.
- Removidos os `extern` de largura/altura que nunca tiveram definição.

**Validação:** regressões do host e `check_rooms.py`; a ROM padrão reconstruída ficou
idêntica à anterior (SHA256 e403423354d8…1be0124) e o smoke completo passou no BlastEm
via GDB. O formato Tiled segue a especificação, mas não foi aberto no editor.

## 2026-10-18 18:53:45 −03:00 (America/Sao_Paulo) — Formato de sala (6.1)

### Adicionado

- `room_def` reúne MAPs, tilesets, paletas, colisão, dimensões, spawn, câmera,
  inimigos e portas. O catálogo contém Crateria 1 e 2; a inicialização comum
  agora carrega qualquer uma das duas.
- Quatro descritores de portas azuis registram as posições visuais de Crateria 1.
  Rotas ainda não confirmadas ficam sem destino; listas de inimigos permanecem vazias.
- `smoke_test.py` aceita ROM/tabela de símbolos próprios, e o build aceita
  diretório de saída específico para validar uma variante em separado.

### Corrigido

- A validação não presume mais que todas as salas têm 288×156 tiles: verifica
  dimensões, colisão, spawn e descritores de porta para ambas as salas.
- Cada conjunto de `-Define` usa uma pasta própria de objetos, evitando reutilizar
  objetos compilados com flags diferentes.

**Validação:** regressões do host; smoke completo de Crateria 1 e inicialização
de Crateria 2 no BlastEm via GDB, ambos visíveis no monitor secundário. Em cada
sala, a ROM conferiu recursos, dimensões e spawn sem colisão.

## 2026-10-18 17:47:59 −03:00 (America/Sao_Paulo) — Scroll contínuo e auditoria dos relatos (6.0.1)

### Corrigido

- Fundo deixa de receber Y com módulo 512. O MAP já repete os blocos; o módulo
  provocava um salto artificial de 511 px e redraw completo nas emendas.
- Nos dois saltos medidos no BlastEm NTSC, VInts perdidos caíram de 2 para 0.
  Fila DMA máxima: normal 4.368 → 912 bytes; giro 4.872 → 1.032 bytes. As maiores
  médias de carga em oito quadros caíram de 42/46% para 28/32%, respectivamente.
- Documentação do wall jump deixa de citar o antigo impulso de 2,75 px/tick
  e um bloqueio de direção que já não existia no código.

### Adicionado

- Regressão na ROM mede os saltos e rejeita VInts perdidos e DMA acima de 2 KB;
  verifica que a câmera atravessou a emenda e que o giro realmente aconteceu.
- Quatro probes do céu original e um wall jump sem teto arquivados com origem
  e limites. O tiro segurado sem Charge já se repetia na referência existente;
  o wall jump sustenta 1,375 px/quadro, como o port. Forças não foram alteradas.

**Validação:** regressões do host, cache e ROM no BlastEm via GDB; seis vistas
comparadas por VRAM/CRAM. Medições limitadas aos trajetos descritos nos docs.
O horizonte também repete na captura original com câmera Y=43; arte preservada.
Chuva/HDMA e tempos/poses do chute continuam pendentes, sem declarar equivalência
completa ao SNES.

## 2026-10-18 17:06:19 −03:00 (America/Sao_Paulo) — Landing Site e nave (6.0)

### Adicionado

- Nave estática no centro do Landing Site e quatro portas azuis fechadas com
  os recortes originais. Integradas ao MAP, sem sprites de hardware adicionais.
- Captura visual pontual do Mesen arquivada com checksums, origem e limites;
  regenerador da sala usa esses dados, sem repetir a execução do emulador.
- `--capture-scenes`: readback de VRAM/CRAM/SAT pela API GDB do BlastEm,
  reconstrução de seis vistas e conferência de pixels, paletas e scroll.

### Corrigido

- A sala deixa de carregar o cenário editado anterior. O recorte da prancha
  nova restaura paredes, vegetação, cavernas, plataformas e base de blocos.
- Céu claro substituído pelo BG2 medido no original, com nuvens neutras e
  repetição vertical de 512 px. Cores de nave/portas adaptadas por tile aos
  quatro bancos; feixe e impacto conservam exatamente suas cores no VDP.

**Validação:** regressões completas do núcleo com gcc, checksums do cache,
limites de paleta, transparência/cores do feixe, build SGDK sem novos avisos e
`SMOKE PASS` no BlastEm. Seis vistas aprovadas com comparação dos planos e CRAM;
janela de teste no monitor secundário, sem ativação. Cenário: 437 tiles / 13.984
bytes de VRAM, nenhum sprite adicional; ROM alinhada em 1.441.792 bytes.

**Limites:** entrega visual; mantidos spawn, colisão e tamanho atuais. Portas
não abrem, blocos não quebram e a nave ainda não tem plataforma, save/recarga,
escotilha ou animação de luzes. Chuva e demais fases de iluminação ficam pendentes.

## 2026-10-18 17:01:00 −03:00 (America/Sao_Paulo) — Smoke no monitor secundário (0.5)

### Melhorado

- O BlastEm do smoke test aparece no primeiro monitor secundário, centralizado
  na área útil e sem ativação ou alteração da ordem das janelas. A validação
  continua pela API GDB, sem injetar entrada de interface.
- A janela inicia oculta e só aparece após o posicionamento. `--hidden`, ausência
  de monitor secundário ou falha ao posicionar mantêm a sessão oculta. Apenas
  o processo iniciado pelo teste é movimentado e encerrado.

**Validação:** `SMOKE PASS` no BlastEm via GDB; janela do teste encontrada e
posicionada no `DISPLAY2`, à esquerda do principal. Opções Win32
`SWP_NOACTIVATE`, `SWP_NOZORDER` e `SW_SHOWNOACTIVATE` preservam o foco.

## 2026-10-18 16:37:00 −03:00 — Velocidade e aceleração do Power Beam (2.8.5)

### Corrigido

- O feixe usava 12 px/tick constantes. Agora começa a 4 px/tick nos eixos
  cardinais e 683/256 por eixo diagonal, acelerando 1/16 por eixo ativo antes
  de cada movimento. O primeiro avanço já ocorre no quadro do disparo.
- Preservadas colisões por varredura, impacto animado, três slots e cadência
  de 15/25 ticks. Disparos podem atingir uma parede no próprio quadro de criação.

### Adicionado

- Seis capturas direcionais do original, com velocidades de projétil e Y com
  subpixel, arquivadas para reutilização sem iniciar o Mesen novamente.
- Expectativas de trajetória geradas da RAM salva; testes de oito direções,
  cadência, toques rápidos, pool cheio e colisão em alta velocidade. A ROM
  verifica também velocidades e posições no 68000, com resultado pela API.

**Validação:** regressão do núcleo com gcc, build SGDK e `SMOKE PASS` no
BlastEm via API GDB, em sessão oculta. Os componentes de movimento da Samus/
câmera herdados pelo projétil original permanecem pendentes; limites registrados
em `docs/FISICA.md`.

## 2026-10-18 16:25:15 −03:00 — Hitboxes originais por estado (2.8.4)

### Melhorado

- A Samus usa caixas de 10 px de largura, com alturas de 42 em pé, 38 no pulo
  normal, 24 no giro, 32 agachada e 14 em bola. Mirar diretamente para baixo no
  ar usa 20 px. As medidas vêm das capturas de RAM já arquivadas.
- Mudanças de caixa preservam o apoio no chão ou o centro no ar. A expansão é
  adiada se estiver bloqueada; pousos sob teto tentam a caixa agachada.
- Morfar cancela o giro; desmorfar usa a caixa de transição antes de retornar
  ao estado seguinte. Nenhuma nova execução do Mesen foi necessária.
- Mantido suporte a caixas personalizadas nos testes genéricos do núcleo.

### Adicionado

- Expectativas de hitbox geradas das capturas originais versionadas e testes
  do perfil real: ambos os lados, transições, passagens estreitas, tetos,
  72 superfícies de rampa e 80 mil ticks nos mapas de Crateria.
- A ROM verifica pela API as seis dimensões de colisão durante o roteiro.

**Validação:** testes do núcleo com gcc, pulo normal a 111 px/92 ticks, build
SGDK e `SMOKE PASS` no BlastEm via API GDB. Documentados os limites dos raios
de um único quadro nas transições do original.

## 2026-10-18 16:17:35 −03:00 — Referência do original reutilizável

### Adicionado

- Arquivo de 71 cenários medidos no Mesen, com 20.442 amostras de RAM e entradas
  por quadro, em CSV comprimido sem perdas. Manifesto com origem, datas,
  checksums e variações de hitbox observadas; sem ROM ou save state no repositório.
- Importador/validador das capturas, integrado aos testes do host.

### Melhorado

- `AGENTS.md` orienta reutilizar os dados salvos e iniciar o Mesen somente
  quando faltar cobertura, surgir dúvida/contradição ou mudar a referência.
- Documentados os limites: cenários finitos não descrevem toda a lógica do jogo;
  raios transitórios e capturas antigas incompletas não são descartados.

**Validação:** checksums e sequência das 20.442 amostras, regressões do núcleo,
build SGDK e teste da ROM pela API GDB do BlastEm. Nenhuma nova execução do
Mesen foi necessária para arquivar as medições existentes.

## 2026-10-18 16:03:11 −03:00 — Fidelidade de agachar, bola e pousos (2.8.3)

### Corrigido

- A Samus permanece agachada após soltar ↓, inclusive depois de segurá-lo por
  mais tempo. ↑, movimento ou pulo permitem levantar quando há espaço.
- ↑ ou C desfaz a bola sem impulso de pulo. No chão, termina agachada e só
  outro aperto de ↑ levanta; segurar o botão não conta como um novo aperto.
- Sair da bola no chão exige espaço para agachar, sem exigir a altura em pé.
  Teto baixo também impede um pulo agachado que colocaria a Samus dentro dele.
- Transições de abaixar/levantar passam a 3 ticks; morfar/desmorfar a 6.
  Pouso normal dura 7 ticks e pouso de giro 1, com quadros controlados pela
  simulação, conforme medição no original.

### Melhorado

- `AGENTS.md` registra a disponibilidade do Mesen 2, ROM e save state original,
  e exige medir o original antes de ajustar comportamentos de fidelidade.
- O teste pela API GDB informa uma máscara dos grupos que falharam.
- Documentação distingue as ações já implementadas dos ajustes de fidelidade;
  hitboxes originais continuam reservadas para a etapa 2.8.4.

**Validação:** sete cenários no Mesen, regressões do núcleo com gcc (tempos,
dois lados, tetos, botões segurados e mapas reais), build SGDK e teste da ROM
no BlastEm via API GDB.

## 2026-10-18 15:47:57 −03:00 — Virada da Samus (etapa 3.2.7)

### Adicionado

- Animação de virada original nos dois lados: `25/26` no chão e `2F/30` no ar.
  São três quadros de dois ticks, com a tira escolhida pelo lado inicial da
  Samus, conforme medição no Mesen. Depois, retorna à pose de movimento.
- Regressões de duração, orientação e cancelamento por giro/bola; teste na ROM
  verifica os três quadros, nos dois lados, no chão e durante o pulo.

### Melhorado

- A transição visual de direção acompanha a simulação sem alterar aceleração,
  frenagem ou velocidade. Mira e tiro mantêm suas poses; bola, giro e chute de
  parede mantêm suas animações próprias.
- `AGENTS.md` exige teste da ROM no BlastEm via API GDB, sem skills de controle
  do computador nem automação da interface, com sessão oculta e isolada.
- Concluída a sequência 3.2.1–3.2.7 de importação das animações atuais.

**Validação:** medição no Mesen (`turn`, `turn_moving`, `air_turn_rest`), geração
da folha, testes do núcleo com gcc, build SGDK e `SMOKE PASS` pela API do BlastEm.

## 2026-10-18 15:41:13 −03:00 — Descida do pulo sem giro

### Corrigido

- O pulo sem giro mantém a animação própria de pulo durante a descida,
  em vez de trocar no ápice para a pose de queda de borda.
- Os quadros deixam de repetir em loop: o quadro de subida fica até iniciar
  a descida; os três quadros seguintes duram quatro ticks cada, e o último
  permanece até pousar. O avanço segue os ticks da simulação também em PAL.

### Melhorado

- A medição do original no Mesen agora registra também quadro e contador da
  animação, permitindo reproduzir a comparação com o SNES.

**Validação:** sequência medida no Mesen (`jump_stand`), regressões do núcleo
para ambos os lados e pulos longos/curtos, build SGDK e teste da ROM pela API
GDB do BlastEm verificando a tira e os quadros renderizados para os dois lados.

## 2026-10-18 15:38:07 −03:00 — Pulo giratório em rampas

### Corrigido

- Pular girando enquanto sobe uma rampa de 45° deixa de zerar a velocidade
  horizontal e o bônus de corrida. A subida é resolvida antes da colisão
  horizontal, evitando interpretar a superfície sob os pés como uma parede.

### Adicionado

- Regressão para decolagem nas duas orientações de rampa, em 64 posições
  subpixel por orientação, caminhando e com corrida máxima.
- Teste da ROM por `scripts/smoke_test.py`, usando a API GDB do BlastEm e um
  resultado explícito em RAM. O emulador roda oculto, sem automação de interface;
  o script encerra somente o processo que iniciou e recusa uma porta já ocupada.
- Este histórico centralizado, com data, hora, categorias e validação; link no
  README e instrução de manutenção no AGENTS.md.

**Validação:** testes do núcleo com gcc (incluindo 40.000 ticks nos mapas reais),
build SGDK da ROM de teste e `SMOKE PASS` pela API GDB do BlastEm.

## 2026-10-18 15:30:43 −03:00 — Power Beam e impactos (`2dd0f52`)

### Melhorado

- Power Beam usa a arte original nas oito direções, com paleta compartilhada
  entre projétil e impacto, sem perda de cores.

### Adicionado

- Impacto de cinco quadros no contato com paredes, com duração de dez ticks.
- Geração reproduzível das tiras de tiro e impacto; testes de contato varrido,
  duração do efeito e saída da tela sem impacto.

### Removido

- Tile manual que representava o tiro.

**Validação registrada na entrega:** testes do núcleo, build SGDK e `SMOKE PASS`
no BlastEm. ROM padrão reconstruída após o commit.
# 2026-10-22 18:24:40 -03:00

## Corrigido
- Ao se aproximar da porta conectada do Landing Site, a tela agora mostra “A: SHOOT TO OPEN”. Isso explica por que caminhar até a porta fechada não troca de sala; depois de abrir, a travessia continua automática. Verificado no smoke do BlastEm pela API GDB.

