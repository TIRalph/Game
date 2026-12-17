# Ninja Vila (Unreal Engine 5, C++)

Base de jogo ninja em terceira pessoa. Tudo é montado por código com as formas básicas da engine, então o projeto abre **sem nenhum asset importado**.

## O que já tem

- **Ninja em terceira pessoa** com câmera de ombro, corrida ninja (tronco inclinado e braços para trás), pulo duplo com mortal, escalada de parede gastando chakra, pulo de parede, investida e arremesso de kunai mirando no centro da tela.
- **Vila ninja original** (`AVillageGenerator`): muralha com portão ao sul, rua principal com lanternas, praça com árvore sagrada, pagode de 5 andares ao norte encostado num paredão de pedra, cerca de 40 casas com telhados de duas águas ou planos (dá pra correr por cima), campo de treino com lago (dá pra andar sobre a água), troncos e bonecos que balançam quando levam kunai, floresta e colinas em volta.
- **HUD**: mira, barra de chakra, recarga da investida, contador de alvos e ajuda dos controles.
- Sol, céu, luz do céu e neblina dinâmicos (Lumen).

É um *blockout*: a ideia é usar como base jogável e depois trocar pelo mapa definitivo.

## Como abrir

Precisa de **Unreal Engine 5.1 ou mais novo** e do **Visual Studio 2022** com a carga de trabalho "Desenvolvimento de jogos com C++" (a Unreal usa ele pra compilar).

1. Clique com o botão direito em `NinjaVila.uproject` → **Switch Unreal Engine version...** → escolha a sua versão.
2. Dê dois cliques no `NinjaVila.uproject`. Quando perguntar se quer compilar os módulos, diga **Sim**.
3. O editor abre num mapa vazio. Aperte **Play**: o modo de jogo cria a vila e o jogador nasce do lado de fora do portão.

Para ver a vila no editor sem dar Play: arraste **VillageGenerator** (Place Actors, procure pelo nome) para o nível. No painel Details dá pra mudar a **Seed** (outra disposição de casas), o número de árvores e desligar a iluminação própria se o nível já tiver uma.

Dica: crie um nível novo (File → New Level → Empty Level), salve como `Content/Maps/Vila` e coloque-o em Project Settings → Maps & Modes como mapa padrão.

## Controles

| Ação | Teclado/mouse | Controle |
|---|---|---|
| Mover / câmera | WASD / mouse | Analógicos |
| Pular (2x = pulo duplo) | Espaço | A |
| Corrida ninja | Shift | L3 ou LB |
| Escalar parede | Segure para frente contra a parede, correndo ou no ar | |
| Pulo de parede | Espaço enquanto escala | A |
| Investida | Q | B |
| Kunai | Botão esquerdo | RT |
| Voltar ao portão | R | Select |
| Mostrar/esconder ajuda | H | |

## Arquivos

| Arquivo | O que faz |
|---|---|
| `NinjaCharacter` | Movimento, escalada, investida, kunai, input (Enhanced Input criado por código) e animação procedural do corpo |
| `VillageGenerator` | Gera a vila; cada parte está numa função (`BuildHouse`, `BuildPagoda`, `BuildWallAndGate`...) |
| `KunaiProjectile` | Projétil que crava onde bate |
| `TrainingDummy` | Boneco de treino com balanço de mola |
| `NinjaGameMode` | Cria vila e PlayerStart se o nível não tiver |
| `NinjaHUD` | HUD desenhado no Canvas |

## Próximos passos sugeridos

- Trocar o corpo de formas por um personagem com esqueleto e animações (ex.: o Manny do template de terceira pessoa ou um modelo próprio).
- Converter a vila gerada em atores fixos e começar a esculpir o mapa definitivo com Landscape.
- Combate corpo a corpo, inimigos e técnicas (jutsus) gastando chakra.
