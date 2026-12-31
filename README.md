# Norland Family Mod

Unofficial mod for [Norland](https://store.steampowered.com/app/1857090/). Peasants and warriors court, marry, have children, grow old and die. Children walk around town, sleep at their parents' and start work at 18.

![The Mod window in the main menu](images/mod-window.jpg)

The picture shows it together with the [Population Mod](https://github.com/Shinebayr2005/norland-population-mod). Each works without the other.

Works only with game version **0.6157.10308.0** (Steam). On any other version it stays inactive.

Players: installation steps, rules and settings are in [README.txt](README.txt), in English and Mongolian.

## How it works

The mod is an `avrt.dll` placed next to `Norland.exe`. It passes the normal Windows calls on to the real `avrt.dll` and changes game functions in memory while the game runs. No game file is changed, and it does not connect to the internet. Family ties are kept in `%LOCALAPPDATA%\Strategy\family_mod`, so save files stay normal.

| File                  | Purpose                                               |
| --------------------- | ----------------------------------------------------- |
| `src/family.h`        | The rules: courting, marriage, birth, ageing, divorce |
| `src/town.h`          | Homes, work places, working hours and patrols         |
| `src/love.h`          | A couple's night at home: talk, embrace, sleep        |
| `src/anim.h`          | Newlyweds and guests greet, joy at a birth, mourning  |
| `src/play.h`          | Children play tag and visit parents at work           |
| `src/scene/`          | Censored bedtime scene of married adults              |
| `src/kin.h`           | The hint of the Family icon                           |
| `src/life.h`          | Growing up, dying, skills and moods                   |
| `src/mod.c`           | The game calls, settings, time, saving and hooks      |
| `src/common.h`        | Shared code: the Mod button and the window            |
| `src/icons.h`, `art/` | The trait icons and the scripts that draw them        |
| `src/test/`           | Runs the rules in made-up towns and checks them       |

## Build

You need `clang`, `ld.lld` and `llvm-dlltool` (LLVM), and a shell such as Git Bash.

```sh
cd src
LLVM=/path/to/llvm/bin sh build.sh
```

The result is `dist/avrt.dll`. To check the rules without the game:

```sh
LLVM=/path/to/llvm/bin sh build.sh test family_test
python test/town.py
```

## Two mods, one window

`common.h` is the same file as in the Population Mod. Keep both copies equal. Do not change `Hub` or `Row` in it without also raising the number in `HUB_NAME`.

## After a game update

The addresses in the code are for one exact game version. After an update they have to be found again, and the version check in `supported()` changed. Do not just remove the check: the game could crash.

## License

[MIT](LICENSE)
