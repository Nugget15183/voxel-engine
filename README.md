# Minecraft Clone

A Minecraft-inspired terrain generator and sandbox, built from scratch.

![Screenshot 1](https://github.com/user-attachments/assets/b579d910-af0e-486f-a2f3-f356a1bc936c)

## About

Why did i make this? Minecraft was the first game I ever played, and it has inspired me in game development ever since. This is my second attempt at recreating it, and my most accurate one so far.
How did i make this? I made it in C++ using OpenGL for rendering and using methods the real game used for things like drawing chunks and the day/night cycle.

## Download & Run

1. Go to the [Releases](../../releases) page.
2. Download the latest `.exe`.
3. Run it. That's it, no install needed! :)

> **Note:** Windows may show a SmartScreen warning for unsigned apps. Click "More info" → "Run anyway" if it does.

## Features

- **Terrain generation:** procedurally generated land, sand, and water.
- **Caves:** randomly generated cave systems to explore underground.
- **Minecraft-style movement:** walking, jumping, and physics modeled on the real game. It's close, but not perfect yet.
- **Day/night cycle:** 1 second of real time equals 1 minute in game, so a full day lasts 24 real minutes.

![Screenshot 2](https://github.com/user-attachments/assets/489465a1-4a9e-4c93-97ee-d648f5d051ab)

## Controls

| Key | Action |
|-----|--------|
| `W` `A` `S` `D` | Move |
| `Space` | Jump |
| `[key]` | Sprint |
| `Mouse` | Look around |
| `Esc` | `[Pause / quit]` |

## Roadmap

- [ ] More biomes
- [ ] `[Block placing / breaking]`
- [ ] `[Trees, structures, etc.]`
- [x] Land, sand, and water terrain
- [x] Cave generation
- [x] Minecraft-style movement
- [x] Day/night cycle

![Screenshot 3](https://github.com/user-attachments/assets/7986e28e-a364-4907-a7cf-ae10e644614f)

## Known Issues

- Movement doesn't perfectly match the real game yet.

## Reporting Bugs

Found something broken? Please [open an issue](../../issues) with:

- What happened and what you expected
- Steps to reproduce it
- Your system specs (OS, GPU)

## Acknowledgements

Inspired by Minecraft by Mojang Studios. This project is not affiliated with or endorsed by Mojang or Microsoft.
