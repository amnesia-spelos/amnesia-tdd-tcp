# Real-game sessions

How to run a verification session in the real game with the maintainer, as "Manual verification" in `docs/agents/domain.md` describes.

## Fixture

Use an Amnesia 1.5 installation the maintainer names, and set it up once:

1. Copy `artifacts\Release\Amnesia.exe` into the installation under its own name, such as `AmnesiaTddTcp.exe`, and copy it again after every build. Keep the installation's own `Amnesia.exe` untouched.
2. Write a fixture Custom Story under `custom_stories/<story>/`: a `custom_story_settings.cfg`, a map (copying one from an existing story is enough), and a Map Script that writes what the check needs to the log with `Print("<Marker>: ...\n")`. A fixed prefix keeps the lines easy to find.
3. Write an init config, `config/<fixture>_init.cfg`, copied from `config/main_init.cfg`, that starts straight in the fixture map:
   - `MainSaveFolder`: a folder of its own, so the logs and saves of each fixture stay apart.
   - `StartMap`: the fixture map, its folder, and a start position.
   - `Resources`: a copy of `resources.cfg` that adds `/custom_stories/<story>`. Without it, the start map is not found.
   - `DefaultMainSettingsSDL2`: a settings file with `<Main ShowMenu="false" ...>` and a windowed `Screen`.
   - `DefaultUserSettings`: a copy of `config/default_user_settings.cfg` with `AllowQuickSave="true"` on `Debug`, when a check needs F5 to quick-load the newest save.
4. Run it from the installation folder: `AmnesiaTddTcp.exe config/<fixture>_init.cfg`. The log is `Documents/Amnesia/<MainSaveFolder>/hpl-<timestamp>.log`. Delete old logs and saves first, so a session starts clean.

Before handing the game to the maintainer, run the fixture once yourself and close it, so that setup mistakes do not cost their time.

## Pitfalls

- The engine stops updating while its window lacks input focus, and so do `exec:` lines, which wait until focus returns. Whenever the maintainer switches to the chat, the game pauses. Run a timed sequence as one script: send each line on schedule, and cue the maintainer's actions with distinct beeps, such as `[console]::Beep`.
- Send lines with `scripts/send-game-lines.ps1`. It opens one Session per call, sends each line, and prints what it receives up to each line's `RESPONSE`. A Session negotiates a Protocol Version only before its first Command, so send a `protocol` line first, in the same call.
- A Map Script build failure opens a fatal message box, and the process stays open until you stop it.
- A save made inside a timer callback still contains that timer, which then fires again after loading.
- Quick-loading reuses the compiled script, so script globals keep their values. To mark state that only a loaded save has, use a Local Variable, for example by setting it just before `AutoSave()` and clearing it just after.
- The log can arrive in batches. To time something, compare values the script prints, such as an accumulated time step, against when you sent each line, rather than against when lines appeared in the log.
