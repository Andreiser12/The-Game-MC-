# The Game

An online version of the cooperative card game The Game, written in C++20 with an SFML and TGUI client and a Crow server. Two to five players share four piles and win together only if all 98 cards are placed. When someone runs out of time, a small AI plays for them.

## Preview

![The Game preview](media/the_game_preview.gif)

## How It Works

The deck holds the cards from 2 to 99. Two of the piles go up from 1 and the other two go down from 100. On their turn, a player places at least two cards, or one once the draw pile is empty, then draws back as many. The only way to win back room on a pile is the **backwards trick**: a card that is exactly 10 lower on an ascending pile, or exactly 10 higher on a descending one.

![Piles highlighted while a card is dragged](media/images/pile_highlight.png)

*Dragging the 99. Piles with a gold frame accept the card, the blue one accepts it as a backwards trick (99 on 89), and the darkened one refuses it.*

The project has three parts: the client, the server and the AI. The **server** holds the real state of every match and exposes it as a REST API built with **Crow**. A client only asks for a move. The server checks that it is the player's turn, that the card is in their hand and that the pile accepts it. After each move it also searches every order in which the current player could place the cards they still owe, and the match is lost when none works.

The **client** draws the interface with **SFML** and **TGUI**. A background thread polls the server and keeps the latest state in a cache protected by a mutex, and the interface reads from that cache, so drawing does not wait for the polling. The same thread sends a ping every 10 seconds. A player who has been silent for 30 seconds is taken out of the match, their cards are shuffled back into the draw pile and the others play on.

Each turn lasts 60 seconds. When the time is up, **AssistantAI**, a separate DLL used by the server, plays the cards the player still has to place. It is a **greedy** bot: it scores every card on every pile that accepts it and picks the best one. A score takes into account the distance to the top card, a bonus for the backwards trick and how many cards from the hand could still be placed afterwards. If the greedy choice leads to a dead end, the server falls back on the full search.

Players may talk in the chat, but the rules forbid telling the exact number on a card, so the server replaces card numbers with `***` before a message reaches anyone.

Accounts, statistics and avatar paths are stored in **SQLite** through sqlite_orm. The code is split into **C++20 modules**, and the rules, the lobby, the sessions and the AI are covered by 52 unit tests.

## Key Features

* Lobbies for two to five players, joined with a six character code that is copied with one click;
* Cards placed by drag and drop, with the piles that accept them highlighted;
* A 60 second turn timer, with the AI playing for whoever runs out of time;
* A night sky that lights one star for each card placed;
* In-game chat that hides card numbers;
* Matches that go on when a player leaves or loses connection, as long as two are left;
* Player profile with avatar, games played, games won, hours played and a performance score;
* Settings for resolution, frame rate and volume, plus a short illustrated tutorial.

## Tech Stack

* Language: C++20
* Interface and audio: SFML 3, TGUI
* Server: Crow
* HTTP client: cpr
* Database: SQLite with sqlite_orm
* Tests: Microsoft C++ Unit Test Framework
* Build: CMake, vcpkg, Visual Studio 2026

## How To Run The Application

### Prerequisites

- Windows, with Visual Studio 2026, the Desktop development with C++ workload and the MSVC v143 build tools
- CMake 4.2 or newer
- [vcpkg](https://github.com/microsoft/vcpkg), with the `VCPKG_ROOT` environment variable set to its folder

### Installation

Run these commands in Developer PowerShell for Visual Studio.

1. Clone the repository
```bash
git clone https://github.com/Andreiser12/The-Game-MC-
cd The-Game-MC-
```
2. Configure the project. vcpkg downloads and builds the libraries during this step, so the first run takes longer.
```bash
cmake --preset x64
```
3. Build
```bash
cmake --build --preset release
```

### Running the game

1. Start the server
```bash
cd build/bin/Release
./Server.exe
```
2. In another terminal, start the client from the same folder, once for each player
```bash
./TheGame.exe
```

To play from another computer, give the client the address of the server, which listens on port 18080:
```bash
./TheGame.exe 192.168.1.5
```

### Running the tests

```bash
ctest --preset release
```

## Project Background

This game was developed by [Spătaru Răzvan-Gabriel](https://github.com/RazvanSpataru05), [Șerbănescu Andrei](https://github.com/Andreiser12) and [Vișan Antonio-Valentin](https://github.com/AntonioVisan) as the project for **Modern C++ (MC)**, a 2nd year, 1st semester course at **Transilvania University of Brașov (UNITBV)**.

The sounds are edited from public domain recordings: a [summer night](https://archive.org/details/aporee_61465_70804) by Flavien Gillié, a [campfire](https://archive.org/details/aporee_44529_50624) by byewokko, [guitar music](https://archive.org/details/komiku-animal-summer-music-camp) by Komiku, [kalimba samples](https://archive.org/details/kalimba-01-001) by Paisley Computer, [cards](https://archive.org/details/Red_Library_Foley_Props_4) and [knocks](https://archive.org/details/Red_Library_Doors) from the USC sound effects library, and [wood impacts](https://kenney.nl/assets/impact-sounds) by Kenney.

The project is licensed under the [GNU General Public License v3.0](LICENSE).
