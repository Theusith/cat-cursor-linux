# Cat Cursor para Linux

Um gatinho que corre atrás do ponteiro do mouse. Ou uma raposa, um coelho, um urso, um cachorro. Ele bate a pata quando você clica, se enrola quando você rola a página, ronrona quando você sacode o mouse de leve, brinca quando você sai e cochila se você demora.

Para **KDE Plasma 6 em Wayland**.

![Os personagens](docs/personagens.png)

![A janela de configurações](docs/janela.png)

Esta é uma adaptação **não oficial** do [Cat Cursor](https://github.com/brocketdesign/cat-cursor), de brocketdesign, feito para macOS e Windows. Veja [Créditos e direitos](#créditos-e-direitos).

## Instalação

### Antes de começar

Rode no terminal:

```sh
echo "$XDG_CURRENT_DESKTOP $XDG_SESSION_TYPE"
```

A resposta precisa ser `KDE wayland`. Em GNOME, XFCE ou numa sessão X11 o app não funciona.

| Sistema | Situação |
|---|---|
| Bazzite (Fedora 45) com Plasma 6.8 | usado no dia a dia, com placa NVIDIA e uma tela |
| Arch, Debian 13, Ubuntu 26.04, openSUSE Tumbleweed | compila e abre num contêiner; **ainda não usado numa área de trabalho real** |

### 1. Baixe o código

```sh
git clone https://github.com/Theusith/cat-cursor-linux
cd cat-cursor-linux
```

### 2. Instale o que é preciso para compilar

Siga só o bloco do seu sistema.

<details open>
<summary><b>Bazzite, Kinoite e outros Fedora imutáveis</b></summary>

Esses sistemas não deixam instalar pacotes de desenvolvimento direto, então a compilação é feita num contêiner. Não precisa de `sudo` no sistema, e o app instalado roda fora do contêiner.

```sh
distrobox create --name catcursor-dev --image registry.fedoraproject.org/fedora-toolbox:$(rpm -E %fedora)
distrobox enter catcursor-dev -- sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtmultimedia-devel layer-shell-qt-devel wayland-devel wayland-protocols-devel
```
</details>

<details>
<summary><b>Fedora KDE</b></summary>

```sh
sudo dnf install git gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtmultimedia-devel layer-shell-qt-devel wayland-devel wayland-protocols-devel pulseaudio-utils wireplumber
```
</details>

<details>
<summary><b>Arch, Manjaro, EndeavourOS</b></summary>

```sh
sudo pacman -S --needed git base-devel cmake ninja qt6-base qt6-multimedia layer-shell-qt wayland wayland-protocols libpulse wireplumber
```
</details>

<details>
<summary><b>Kubuntu 26.04, Debian 13 com KDE</b></summary>

```sh
sudo apt install git g++ cmake ninja-build pkg-config qt6-base-dev qt6-multimedia-dev liblayershellqtinterface-dev libwayland-dev wayland-protocols pulseaudio-utils wireplumber
```
</details>

<details>
<summary><b>openSUSE Tumbleweed</b></summary>

```sh
sudo zypper install git gcc-c++ cmake ninja pkgconf qt6-base-devel qt6-gui-devel qt6-widgets-devel qt6-dbus-devel qt6-opengl-devel qt6-multimedia-devel layer-shell-qt6-devel wayland-devel wayland-protocols-devel pulseaudio-utils wireplumber
```
</details>

### 3. Instale o app

```sh
./install.sh
```

Ele compila e copia tudo para `~/.local`, só para o seu usuário: o programa, o ícone e a entrada no menu.

### 4. Abra

Procure **Cat Cursor** no menu de aplicativos. O gato aparece junto ao ponteiro e o ícone dele fica perto do relógio.

## Usar

- **Configurar:** clique no ícone perto do relógio, ou abra o app de novo. Dá para escolher o personagem, criar o seu, mudar o tamanho, o brinquedo e o resto. Os sons podem ser desligados todos de uma vez ou um por um (cliques, miado, ronrom, rolagem e queda).
- **Ligar e desligar:** **Ctrl + Alt + Shift + C**, ou o menu do ícone.
- **Abrir ao ligar o computador:** marque **Iniciar com o sistema** no menu do ícone.
- **Sair:** **Sair do Cat Cursor** no menu do ícone. A sua seta volta.

## Atualizar

```sh
git pull
./install.sh
```

Depois saia do app e abra de novo.

## Remover

```sh
./uninstall.sh
```

As configurações e os personagens que você criou ficam em `~/.config/catcursor`; apague a pasta se não quiser guardá-los.

## Problemas comuns

**Os cliques e a roda não fazem nada.** O app precisa poder ler o mouse. No Bazzite isso já vem liberado. Em outros sistemas, esta regra libera só os mouses (ainda não testada fora do Bazzite):

```sh
echo 'KERNEL=="event*", SUBSYSTEM=="input", ENV{ID_INPUT_MOUSE}=="1", TAG+="uaccess"' | sudo tee /etc/udev/rules.d/70-catcursor-mouse.rules
```

Reinicie o computador depois. Saiba que, com ela, qualquer programa aberto por você passa a poder ler o mouse.

**A seta continuou sendo um ponto.** Rode `catcursor --restore-pointer`.

**`catcursor: comando não encontrado`.** Use `~/.local/bin/catcursor`, ou abra pelo menu.

**Parou de abrir depois de atualizar o sistema.** Rode `./install.sh` de novo. Com contêiner, se a versão do Fedora mudou, apague o antigo (`distrobox rm catcursor-dev`) e refaça o passo 2.

**O gato sumiu.** Ele sai de cena quando um programa está em tela cheia.

## No que o app mexe

- **Seta do sistema:** enquanto roda, troca o tema de cursor do KDE por um ponto (em `~/.icons/catcursor-*`) e devolve o seu ao sair, mesmo que o app trave.
- **Cliques:** o KWin não os entrega a programas, então o app os lê dos mouses em `/dev/input`. Ele pede ao sistema apenas os três botões e a roda, e não abre teclados.
- **Posição do ponteiro e atalho:** por scripts do KWin, carregados enquanto o app roda.
- Não acessa a internet.

## Limites

- Só KDE Plasma em Wayland.
- Toques de caneta em mesa digitalizadora (OpenTabletDriver), toques no touchpad e rolagem com dois dedos não contam como clique nem como roda.
- Várias telas e escala fracionada não foram testadas.
- Ainda faltam, em relação ao original: personagem de emoji ou imagem, o visual "parts", a escolha de idioma (só há português) e "mostrar ossos".
- Diferente do original: "Esconder enquanto você digita" vem **desligado**.

## Para quem mexe no código

- C++ com Qt 6 e LayerShellQt. `src/core/` é o gato em si (movimentos e formas), sem nada de Qt nem de Linux.
- `./build.sh` compila em `build/`, sem instalar.
- `tests/run.sh` confere a leitura do mouse e, dada uma cópia do projeto original, compara o comportamento quadro a quadro com a versão para Windows. As instruções estão no começo do arquivo.
- `catcursor --sheet arquivo.png` desenha todos os personagens e movimentos numa imagem.
- Comentários como `windows/Studio.cs` apontam para arquivos do [projeto original](https://github.com/brocketdesign/cat-cursor).

## Créditos e direitos

O Cat Cursor, seus personagens, movimentos e sons são de [brocketdesign](https://github.com/brocketdesign/cat-cursor). Este repositório é uma adaptação para Linux feita a partir daquele código.

O projeto original não publica uma licença, e por isso este repositório também não concede nenhuma: os direitos sobre o que veio de lá continuam com o autor.
