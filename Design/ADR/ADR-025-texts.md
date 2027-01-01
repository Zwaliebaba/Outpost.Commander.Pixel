# ADR-025: The texts are in one JSON file per language

1 January 2027. Accepted. Stefan chose to move the texts and the scenes of the story out of the code now, and the steps of the story later, with question 2. How it works is chosen by Claude.

## Context

Every text was in the code, so a better sentence was a change in C++, and another language was impossible. Some sentences were put together from pieces, which works in one language only. And `commander.json` used the names on the screen as its keys, so a translated name would have lost a find.

## Decision

- **`Assets/Texts/en.json` holds the texts.** Another language is another file with the same ids. An id is the way to the text: `skill.lance.name`.
- **`TextTable` in `NeuronClient` reads the file and knows nothing of the game.** `GameTexts` in `GameApp` says which texts there are. The server has none, and no message carries one, so everybody can play in their own language.
- **A missing text, an empty one and one that the game does not know stop the game at the start,** with the name of the text. That is how `Audio.json` works as well ([ADR-009](ADR-009-sound.md)).
- **A text is a whole sentence.** What changes has a place with a name, such as `{count}`, and every language puts it where it belongs.
- **A scene is a list of lines, and each line says who speaks:** `{ "ines": "Put it in." }`, or `nobody` for what the commander sees. So a line can be added, or given to somebody else, without touching the code. The code still decides when a scene plays.
- **A line of the Raiders has a number behind each word:** `The/20 prisoners/30`. That is how much Raider speech it takes, and every language divides it over its own words.
- **The texts in use are one global value,** set at the start by the thread that draws. Nearly every function that shows something needs them, and passing them along everywhere says nothing.
- **Files and the log have names of their own** (`RecordNameOf`). They are the English names of today and never change, so an existing `commander.json` still works. The log stays English, because developers read it.

## Consequences

- **Everything that a player reads is in the file.** The code keeps the log, the boxes that say why the game cannot start, and the viewer for the art, because only developers read those. The reasons why a connection or the sound fails are in English as well.
- A new text needs a line in `TextId`, its id in `GameTexts.cpp`, and a line in every language. The tests load every file, compare the places and the speakers, and check that the story fits its boxes. A new language file has to be in the project files of the game and of `GameAppTests`.
- A text is UTF-8, and the alphabets have the letters of Western Europe ([ADR-010](ADR-010-two-alphabets.md)). The tests refuse a text with a character that was not drawn, and one that is wider than its place. The widths are listed in `GameTextsTests.cpp`, because the tests do not see what a screen really does with a text.
- **Conditions do not go into the JSON.** Which text is shown is decided in the code. A file with conditions would be a programming language without a compiler.
- Changing the language while playing is possible only between two frames.
