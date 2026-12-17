# NinjaBase (Unreal Engine 5)

Base de um jogo de ninja em terceira pessoa. O mapa é a **Vila Oculta de Kazehara**, uma vila original
montada com blocos (blockout): vale com rio, cachoeira, Torre do Conselho, portão, campo de treino e
casas coladas umas nas outras para correr pelos telhados. A ideia é trocar os blocos por modelos de
verdade mais pra frente.

## O que já tem

| Tecla (teclado / controle) | Ação |
|---|---|
| WASD / analógico esquerdo | Andar |
| Mouse / analógico direito | Câmera |
| Espaço / A (Xbox) | Pulo (aperte de novo no ar para o **pulo duplo**) |
| Shift / clique no analógico esquerdo | Correr |
| Q / B (Xbox) | **Dash** (um no chão a cada 0,5 s, um no ar por pulo) |
| Shift + W contra uma parede | **Correr parede acima** (até 1,2 s, recarrega ao tocar o chão) |

Os valores (velocidade, força do dash, tempo na parede...) ficam no painel *Details* do personagem,
na categoria **Ninja**.

## Como abrir (Windows)

1. Instale o **Unreal Engine 5** pelo Epic Games Launcher (aba Unreal Engine > Library).
2. Instale o **Visual Studio 2022** com a carga de trabalho *Desenvolvimento de jogos com C++*
   (inclua o *Unreal Engine installer* e um *Windows SDK*).
3. Clique com o botão direito em `NinjaBase.uproject` > **Switch Unreal Engine version** e escolha a
   versão instalada. Depois abra o `.uproject` e aceite compilar os módulos.
4. No editor: **Tools > Execute Python Script...** e escolha `Content/Python/build_village.py`.
   O script cria os materiais, monta a vila e salva o mapa em `/Game/Maps/Vila_Kazehara`.
   Pode rodar de novo quando quiser: ele apaga só a pasta *Kazehara* do mapa e remonta.
5. Aperte **Play**.

### Personagem com animação

Sem nada extra, o ninja aparece como um cilindro (com um "nariz" mostrando a frente).
Para usar o manequim animado da Epic: **Add (botão verde do Content Browser) > Add Feature or Content
Pack > Third Person**. O código encontra o manequim sozinho no próximo Play.

## Arquivos

- `Source/NinjaBase/NinjaCharacter.*`: personagem, câmera, controles e movimentação ninja.
- `Source/NinjaBase/NinjaGameMode.*`: usa o `NinjaCharacter` como jogador.
- `Content/Python/build_village.py`: gera o blockout da vila (seed fixa, sempre igual).
- `Config/`: mapa inicial, game mode padrão e Lumen ligado.

## Próximos passos sugeridos

- Combate (combo de kunai/taijutsu, mira em inimigo próximo).
- Arremesso de shuriken e técnicas com barra de energia.
- Trocar o blockout por modelos (Megascans/Fab ou modelos próprios).
