# gspace

Escena espacial ASCII en **C puro** con **TrueColor (24-bit)** y paleta **Gruvbox Material** (`#282828`), sin dependencias externas ni flags.

![gspace](assets/preview.png)

## Compilar e instalar

```bash
make
make install   # instala en ~/.local/bin/gspace
```

## Uso

```bash
gspace
```

Incluye campo de **220 estrellas** en 3 capas con parallax y parpadeo, **nebulosas** sutiles, **planetas** (Saturno con anillos, rocoso con cráteres, gigante gaseoso, luna, planeta violeta anillado y mundo océano), **cometas** con cola degradada y **estrellas fugaces** diagonales.

## Controles en vivo

- `s`: lanzar estrella fugaz o cometa
- `Space` / `p`: pausar / reanudar
- `r`: regenerar universo
- `q` / `Esc` / `Ctrl+C`: salir
