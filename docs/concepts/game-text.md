# The texts of the game

> In [Sango Studio](https://github.com/David-Darras/sango-studio), the page **Story Text** changes the texts of the story, and the tabs Text of the pages **Species**, **Move**, **Ability** and **Item** change the names and the descriptions, in every language.

This page gives the markers of the tags (colors, pauses) that the files of the
plugin accept, for example the texts of the [scripts without code](data-scripts.md).

## The markers

The text of the game has codes between the letters: a tag is the code `0x0010`,
the number of the next codes, the code of the tag, then its parameters. A
file of the plugin shows a tag as a marker between brackets.

| Marker | What it does |
|---|---|
| `[nl]` | A new line (the character 10). |
| `[line]` | Changes the page: the next text scrolls up by one line (tag `BE00`). |
| `[page]` | Changes the page: the box is cleared before the next text (tag `BE01`). |
| `[wait:N]` | Stops the text for N frames (tag `BE02`). |
| `[red]` `[green]` `[blue]` `[orange]` `[pink]` `[purple]` `[cyan]` `[yellow]` `[sky]` | Changes the color of the next letters (tag `BD00` and the number of the color, from 0 to 8). |
| `[/color]` | The next letters have the normal color (tag `BD01`). |
| `[tag:HHHH]` or `[tag:HHHH:N:N]` | Any other tag: 4 hexadecimal digits for the code, then the parameters in decimal. For example `[tag:0100:0]` is a name that the game puts in the text. |
| `[x:HHHH]` | A control character that is not a tag. |
| `[lb]` `[rb]` | The characters `[` and `]`. |

The nine colors are the ones of the message window of the game. A color needs
`[/color]` to stop.

A wrong marker is refused, and the text does not show.
