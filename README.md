# Cat Cursor no Linux

A versão para Linux do Cat Cursor, para **KDE Plasma em Wayland**. Testada no Bazzite (base Fedora 45) com o Plasma 6.8, uma tela e placa NVIDIA.

## Instalar

O Bazzite e o Silverblue não deixam instalar os pacotes de desenvolvimento direto no sistema, então a compilação é feita num contêiner. Crie-o uma vez, com a mesma versão do Fedora do computador:

```sh
distrobox create --name catcursor-dev --image registry.fedoraproject.org/fedora-toolbox:45
distrobox enter catcursor-dev -- sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtmultimedia-devel layer-shell-qt-devel wayland-devel wayland-protocols-devel
```

Num Fedora comum, dá para instalar os mesmos pacotes no próprio sistema e pular o contêiner.

Depois:

```sh
linux/install.sh
```

Tudo vai para `~/.local`, sem `sudo`: o programa, o ícone e a entrada **Cat Cursor** no menu de aplicativos. Para atualizar, rode o mesmo comando de novo e reabra o app.

## Usar

- Abra **Cat Cursor** pelo menu de aplicativos. O ícone fica perto do relógio.
- Clique no ícone, ou abra o programa de novo, para ver a janela de configurações.
- **Ctrl + Alt + Shift + C** liga e desliga o gato.
- Para que ele abra sozinho, marque **Iniciar com o sistema** no menu do ícone.

## Remover

```sh
linux/uninstall.sh
```

As configurações e os personagens que você criou ficam em `~/.config/catcursor`; apague a pasta se não quiser guardá-los. O atalho continua listado nas configurações de atalhos do KDE, sem efeito.

## No que o app mexe

- **Seta do sistema:** enquanto roda, troca o tema de cursor do KDE por um ponto (em `~/.icons/catcursor-*`) e devolve o seu ao sair, mesmo que o app trave. Se algo der errado: `catcursor --restore-pointer`.
- **Cliques:** o KWin não os entrega a programas, então o app os lê dos mouses em `/dev/input`. Ele pede ao sistema apenas os três botões e a roda, e não abre teclados.
- **Posição do ponteiro e atalho:** por scripts do KWin, carregados enquanto o app roda.
- Não acessa a internet.

## Se os cliques não fizerem nada

É preciso poder ler o mouse. No Bazzite isso já vem liberado. Em outros sistemas, esta regra libera só os mouses (não testada em outra distribuição):

```sh
echo 'KERNEL=="event*", SUBSYSTEM=="input", ENV{ID_INPUT_MOUSE}=="1", TAG+="uaccess"' | sudo tee /etc/udev/rules.d/70-catcursor-mouse.rules
```

Reinicie o computador depois. Saiba que, com ela, qualquer programa aberto por você passa a poder ler o mouse.

## Limites

- Funciona no KDE Plasma em Wayland. GNOME e sessões X11 não são atendidos.
- Toques de caneta em mesa digitalizadora (OpenTabletDriver), toques no touchpad e rolagem com dois dedos não contam como clique nem como roda.
- Várias telas e escala fracionada não foram testadas.
- Ainda faltam: personagem de emoji ou imagem, o visual "parts", a escolha de idioma (só há português) e "mostrar ossos".
- Diferente do original: "Esconder enquanto você digita" vem **desligado**.

## Para quem mexe no código

- `linux/build.sh` compila em `linux/build/`, sem instalar.
- `linux/tests/run.sh` compara o comportamento com o código da versão para Windows. Precisa também de `dotnet-sdk-10.0` no contêiner.
- `catcursor --sheet arquivo.png` desenha todos os personagens e movimentos numa imagem.
