# The Great Escape Enhancer

The Spectrum game The Great Escape, by Denton Designs for Ocean, on the ZX Spectrum Next. The camp, the rooms and the people have 256 colours, the camp scrolls by single pixels, and the picture is new on almost every frame. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="The title"> <img src="docs/screenshots/camp.png" width="256" height="192" alt="Prisoners and guards in the camp"> <img src="docs/screenshots/night.png" width="256" height="192" alt="A searchlight has the hero">

The game reads the camp, the rooms, the people, the texts and the tune from the original tape file, `The Great Escape.tap`. It downloads the file when it is not on the card and the Next has WiFi. Without WiFi, put the file beside the program.

You are a prisoner of war in a castle by the sea. Follow the day of the camp, find things that help, and get out with a compass and either papers or a purse. The rules, the people and their ways through the day are those of the original, at its speed.

## Get the game

The game is on SPUN, the Next's package manager: [The Great Escape Enhancer](https://spun.nextbestnetwork.com/catalogue/fajfhw). On a Next with SPUN:

```
.spun get fajfhw
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/fajfhw/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/the_great_escape](https://www.stalepixels.com/dev/spooge/the_great_escape/).

## Play

Open `TheGreatEscape.nex` in the NextZXOS Browser. The game needs a Next with 2 MB.

At the menu, 1 to 4 choose the keyboard, a Kempston, a Sinclair or a Protek joystick, and 0 starts. With the keyboard, you then choose five keys.

| | |
|---|---|
| The four directions | walk. They are the slanted ones of the picture |
| Fire and up | take a thing |
| Fire and down | drop the first thing |
| Fire and left, fire and right | use the first thing, use the second |
| CAPS SHIFT and SPACE | a new game, after a question |

You can carry two things. When you do nothing for a while, the hero goes with the others by himself, as long as the flag is green. A red flag means that you are where you may not be, and the guards take you to the cell if they see you. The height of the flag is your morale. At the bottom the game loses you.

At night searchlights look for you. Something between you and the light hides you.

## Build

You need Docker, git, make and Python 3.9 or later.

```
git submodule update --init
make release
```

This gives `build/release/TheGreatEscape.nex`. The build does not need the tape file. The tools for the pictures do: they read it in `original/`, and need Pillow.

## How it is made

- [docs/map.md](docs/map.md): what is in the original, and how the game plays.
- [AGENTS.md](AGENTS.md): how this program works, for a change.
- [test/README.md](test/README.md): the tests.

Nothing of the original is in this repository or in the program.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
