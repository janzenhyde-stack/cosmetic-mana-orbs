<p align="center"><img src="logo.png" width="160" alt="Cosmetic Mana Orbs logo"></p>

<h1 align="center">Cosmetic Mana Orbs</h1>

<p align="center">
  The mana orb animation, on every new best and every completion. Even on unrated levels.<br>
  <b>Geometry Dash 2.2091 · Windows · Geode 6.1.0+</b>
</p>

<p align="center"><a href="../../releases/latest"><b>⬇ Download the latest version</b></a></p>

> **Just for looks.** This mod never gives you orbs, stars or diamonds, and never changes your balance.
> It only plays the game's own reward animation.

## Features

- **New bests:** orbs fly when you beat your best percent, even if you don't finish the level
- **Completions:** orbs, stars (or moons) and diamonds on the end screen, rated or unrated
- **Orb Studio:** an orb button on every level page, including your own created levels
  - **Rewards:** pick the amounts for that level, up to 9,999,999, with presets, Random, Copy and Paste
  - **Style:** orb color, size, speed, an extra sound, x10 jackpots, and orb bursts in the middle of a level
  - **Stats:** everything the mod has shown you so far, plus a rank
- **Stays out of the way:** if the game is already giving you real orbs, those are shown as they are

## Install

1. Install [Geode](https://geode-sdk.org/install) 6.1.0 or newer and start the game once.
2. Close the game.
3. Download `kathy.cosmetic-orbs.geode` from the [latest release](../../releases/latest).
4. Put it in `Geometry Dash\geode\mods`.
   On Steam: right-click Geometry Dash > Manage > Browse local files, then open `geode\mods`.
5. Start the game, and check that "Cosmetic Mana Orbs" is enabled in the Geode menu.

To uninstall, delete the file.

## Choosing amounts

Click the orb button near the back button on a level's page.

| You enter | What happens |
|---|---|
| Nothing | Automatic amount |
| 0 | That reward is turned off |
| Any number up to 9,999,999 | Exactly that many |

Automatic amounts: rated levels use the game's own value, and unrated levels use the mod's settings
(125 orbs and 4 stars by default). A new best shows 80% of the level's orbs, scaled to the percent you
gained, with a minimum of 10.

Created levels are recognised by name and revision, so renaming one resets its amounts.

## How it works

The game does two separate things when you earn orbs. `GameStatsManager::awardCurrencyForLevel` adds
them to your balance, then the game passes a number to its animation code. This mod never calls or
hooks the first part. It only changes the number passed to the second, and only when that number is 0.

<details>
<summary>What it hooks</summary>

| Hook | What it does |
|---|---|
| `PlayLayer::destroyPlayer` | Compares your saved best before and after a death |
| `PlayLayer::showNewBest` | Passes a display amount on a new best with 0 orbs |
| `PlayLayer::postUpdate` | Optional mid-level bursts |
| `EndLevelLayer::customSetup`, `showLayer` | Lends the end screen display amounts, then restores the old values |
| `EndLevelLayer::playStarEffect` | Shrinks a long star number to fit |
| `CurrencyRewardLayer::init` | Applies the style, and keeps the counter from starting below zero |
| `CurrencyRewardLayer::createObjectsFull` | Colors and sizes orbs, and draws huge amounts without freezing the game |
| `LevelInfoLayer::init`, `EditLevelLayer::init` | Add the orb button |

</details>

## Build it yourself

With the [Geode CLI](https://docs.geode-sdk.org/getting-started/geode-cli) and SDK 6.1.0 installed:

```
geode build
```

## Found a bug?

Open an [issue](../../issues) and say what you clicked. If the game crashed, attach the newest file from
`geode\crashlogs`. If it didn't, attach the newest one from `geode\logs`.

## Credits

Idea and testing by Kathy. The code was written with AI (Claude), so this mod isn't on the Geode index,
which doesn't accept mods made mostly with AI. Not affiliated with RobTop Games or the Geode team.
