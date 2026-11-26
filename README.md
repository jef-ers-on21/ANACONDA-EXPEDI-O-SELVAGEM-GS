# ANACONDA: EXPEDIÇÃO SELVAGEM GS — V0.1

Protótipo 3D inicial para PSP/PPSSPP, escrito em C com PSPSDK.

## O que já está implementado
- Cena 3D renderizada pela PSP GU.
- Terreno aberto de demonstração e rio.
- Árvores distribuídas pelo mapa.
- Personagem pesquisador provisório feito de blocos 3D.
- Câmera em terceira pessoa seguindo o jogador.
- Movimento pelo analógico.
- Quatro pontos de pesquisa; aproxime-se dos marcadores azuis e pressione X.
- Contador de descobertas e mensagens na tela.

## Controles
- Analógico: movimentar o pesquisador.
- X: investigar um ponto azul quando estiver próximo.
- START: sair do jogo.

## Requisitos para compilar
- Um computador com Linux (ou ambiente compatível).
- PSPSDK instalado e variável `PSPDEV` configurada.
- GNU Make e toolchain PSP.

O desenvolvimento/compilação de homebrew PSP é mais simples em um computador. O PPSSPP no Android executa o arquivo gerado, mas não substitui o toolchain de compilação.

## Compilar
No terminal, dentro desta pasta:

```bash
make
```

O arquivo de saída será `EBOOT.PBP`, normalmente em `build/` ou na pasta indicada pelo PSPSDK conforme a configuração do ambiente.

## Executar no PPSSPP
1. Copie a pasta do jogo para `PSP/GAME/ANACONDA_GS/` no armazenamento do dispositivo.
2. Coloque `EBOOT.PBP` dentro dessa pasta.
3. Abra o PPSSPP.
4. Entre em Jogos > Memory Stick > ANACONDA_GS.

## Limitações conhecidas da V0.1
- O personagem, as árvores e a anaconda são formas geométricas provisórias, não modelos artísticos finais.
- O cenário é uma área aberta de protótipo, não um mundo infinito nem um mapa com streaming.
- A água é uma superfície simples.
- Não há ainda sistema de save/load, inventário, áudio, animações, colisões detalhadas ou IA animal.
- A posição da anaconda é uma indicação visual de investigação, não um animal com comportamento autônomo.

## Próxima etapa sugerida — V0.2
- Modelo 3D do pesquisador e anaconda.
- Texturas de solo, água e vegetação.
- Colisão com árvores e margens do rio.
- Anaconda com movimento e comportamento básico.
- Diário de pesquisa e salvamento.
