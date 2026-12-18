# Trilhos do Acaso

Jogo 3D em C++17 para Linux e Windows. Você é o maquinista: atende passageiros,
freia na hora certa, reage a imprevistos e desce do trem para espantar animais.
São 4 vidas. Atenda 8 estações para concluir o turno. Textos em português, inglês
e espanhol.


Não há arquivos de arte, som ou mapa: cenário, linha, estações, nomes, maquinista,
passageiros, animais, trem, clima, música e efeitos são gerados a partir de uma seed
de 64 bits obtida do gerador seguro do sistema na inicialização. A única exceção é a
fonte bitmap do texto, que é uma tabela fixa no código.

## Compilar e jogar no Linux

Dependências (Arch): `sudo pacman -S --needed base-devel sdl3 shaderc`
(`shaderc` fornece o `glslc`). Para usar Vulkan é preciso o driver da sua placa,
por exemplo `vulkan-intel` ou `vulkan-radeon`.

    make
    ./trilhos              # mundo novo a cada execução
    ./trilhos --seed 42    # repete um mundo
    ./trilhos --lang es    # pt, en ou es (padrão: idioma do sistema)
    ./trilhos --demo       # o jogo joga sozinho
    make test              # testes de regras e jogabilidade, sem janela

## Compilar para Windows (a partir do Linux)

Precisa de `mingw-w64-gcc` e `glslc`. O primeiro `make windows` baixa a SDL3 oficial
para `deps/`.

    make windows           # gera build/windows/dist/trilhos.exe e SDL3.dll

## Versão para navegador (WebAssembly + WebGL 2)

Usa o mesmo núcleo e o mesmo backend OpenGL. Precisa do Emscripten
(`sudo pacman -S emscripten`) e do Node.js. O `em++` compila o C++ e o Vite serve e
empacota a página.

    make serve    # servidor de desenvolvimento (o endereço aparece no terminal)
    make web      # site pronto em build/web

## Releases

Ao publicar uma release no GitHub, o workflow `.github/workflows/build.yml` compila
para Linux, Windows e web e anexa os pacotes a ela.
A versão web também é publicada no GitHub Pages: <https://ogudf.github.io/joguin/>
(fica disponível depois da primeira release).

## Renderizadores

Escolha com `--renderer`; o padrão (`auto`) tenta o nativo do sistema e, se não der,
usa OpenGL.

| Opção | Sistema | Situação |
|---|---|---|
| `opengl` | Linux, Windows | testado no Linux |
| `vulkan` | Linux, Windows | compila; **ainda não foi testado em execução** |
| `d3d12` | Windows | compila; **ainda não foi testado em execução** |
| `metal` | macOS | escrito, **nunca compilado nem testado**; não há alvo de build para macOS |

Vulkan, Direct3D 12 e Metal usam a API de GPU da SDL3 (`src/gfx/gfx_gpu.cpp`).

## Controles

| Tecla | No trem | A pé |
|---|---|---|
| W / S (ou setas) | um ponto a mais / a menos de tração ou freio | andar |
| A / D | | andar para os lados |
| ← / → | | girar a câmera |
| SHIFT | | correr |
| ESPAÇO | freio de emergência | gritar, cortar árvore, consertar |
| H | buzina | |
| F | abrir / fechar portas | |
| R | inverter marcha (parado) | |
| E | descer (parado) | subir na cabine |
| 1 2 3 | responder ao passageiro | responder |

C: câmera. Arrastar o mouse: girar. Roda: zoom. M: som.

**ESC (ou P)** abre o menu: continuar, ver os comandos, reiniciar no mesmo mapa,
gerar um mapa novo ou sair.

## Controle de videogame

| Botão | No trem | A pé |
|---|---|---|
| RB ou RT / LB | mais tração / mais freio | |
| LT (segurar) | freio de emergência | |
| A | portas | gritar, cortar, consertar |
| B (segurar) | buzina | |
| X | descer (parado) | subir |
| Y | câmera | câmera |
| Back | ré | |
| Direcional ← ↑ → | respostas 1, 2 e 3 | respostas |
| Analógicos | direito: câmera | esquerdo: andar; direito: câmera |
| Start | menu | menu |

No título, o direcional escolhe o modo, Y troca o idioma e A começa.

## Celular (versão web)

Abra o site com o aparelho deitado. Os botões aparecem no primeiro toque: `+` e `-`
(tração e freio), `!!` (emergência), `H`, `F`, `E`, `R`, `C`, `=` (menu) e 1 2 3 para
responder. A pé há uma alavanca à esquerda. Arraste o dedo na tela para girar a câmera.

## Modos

Escolha na tela inicial com W/S ou 1 a 4. Todos têm 4 vidas. L troca o idioma (também
no menu do ESC).

| Modo | Eventos | Folga na parada | Ajudas |
|---|---|---|---|
| Fácil | raros, avisados de longe | 22 m | sim |
| Médio | normais | 14 m | sim |
| Difícil | frequentes | 9 m | sim |
| Hardcore | muito frequentes, punição maior, pouco tempo | 5 m | sem distância de frenagem nem dos obstáculos |

## O que muda a cada partida

- **Trem:** velocidade máxima (cerca de 135 a 250 km/h), força do motor e dos freios.
- **Traçado:** quanto a linha curva e sobe.
- **Relevo:** planície, colinas, morros, penhasco, desfiladeiro, ponte sobre o vale
  e lago, em ordem sorteada a cada bloco de sete trechos.
- **Ambiente:** campos, serra, cerrado, outono, deserto ou neve; hora do dia e clima.

## O que acontece na linha

- **Estações:** pare com a frente no marco verde, abra as portas, espere o embarque
  e feche. Passar direto custa uma vida (dá para voltar de ré se passar pouco).
- **Animais:** freie e buzine. Os teimosos só saem se você descer e gritar. O boi
  bravo investe contra você.
- **Árvore caída:** pare, desça e corte.
- **Sinal vermelho:** pare antes dele e espere o verde.
- **Pane nos freios:** pare e conserte o vagão marcado.
- **Curvas:** respeite o limite de velocidade.
- **Passageiros:** responda às perguntas e socorra quem passar mal.
- **Professor de Matemática:** duas contas com um cronômetro só (30 s no Fácil, 24 no
  Médio, 18 no Difícil, 12 no Hardcore). Errar ou estourar o tempo corta pela metade a
  satisfação restante. Ele aparece uma vez a cada 2 estações atendidas, e só
  quando a satisfação passa de 70%.
- **Chuva e neblina:** menos freio e menos visão.

Perde-se uma vida por: atropelar um animal, bater na árvore, avançar o sinal,
passar direto por uma estação, correr demais em curva, ser atingido pelo boi, não
socorrer o passageiro doente ou deixar a satisfação zerar.

## Estrutura

    src/core/   núcleo, sem API gráfica: regras, mundo, modelos, cena, textos, som
    src/gfx/    interface gráfica, backends OpenGL e SDL_GPU, shaders
    src/app/    janela, teclado, áudio, testes e capturas
    tools/      geração dos shaders embutidos e download da SDL3 para Windows

`make help` lista os outros alvos (instalar, depurar, limpar).
