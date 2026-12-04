# Avibe Coder

[Deutsch](README.md) | **English**

Development environment for **AmigaOS 4.1**: editor, project management, build,
debugging and look-up in one MUI window. Written in C for the Amiga, with a
German and English user interface.

## What Avibe Coder can do

**Editor**
- Several documents in tabs; open files are remembered when you quit
- Syntax highlighting, line numbers, visible spaces and tabs
- Code folding by clicking in the margin, "Collapse All / Expand All"
- Auto indent (also after `{`, with dedent at `}`), indent and unindent whole
  lines with Tab and Shift-Tab
- Comment and uncomment (Amiga-/), undone with a single Undo step
- Bracket pairs are framed, jump to the matching bracket
- Three bookmarks, Go to Line, multi-step Undo and Redo
- Jump history: Amiga-U back, Amiga-I forward (after look-up, Go to Line, search hits, build messages)
- Auto save with recovery after a crash, `.bak` copies

**Search**
- Find and replace in the document, in all open documents and in files on disk;
  modes Normal, Regular Expression and DOS pattern
- Find next with F3 and Shift-F3, find the word at the cursor
- Double-click a hit to jump to it
- The lists **Fct**, **Str** and **Sym** show the functions, strings and symbols
  of the current file

**Projects**
- Project tree with context menu (new file, new folder, rename, delete)
- Wizard for new projects (also for an AmigaOS library), import of existing
  folders
- Project settings: name, target, make command, compiler and options
- Recent files and projects, drag & drop from Workbench

**Build and debug**
- Build with `make`, live output in the Build tab; errors and warnings are
  coloured and can be double-clicked to jump to the line
- Run the program, cancel a run, clean
- Debug with gdb: backtrace and registers of a crash
- Load crash and Enforcer logs: lines with `file.c:line` are clickable
- Built-in shell in the "Terminal" tab with command history

**Developing on AmigaOS**
- **Look up definition** (Amiga-D) in the project and in the SDK headers
- **Show AutoDoc** (Amiga-H) for the name under the cursor
- **Complete word** (Ctrl-Space) from open documents, the project and the SDK
  headers

**User interface**
- Toolbar with tooltips; icons without effect are ghosted
- German and English, the language follows the Locale preferences
- Preferences for editor, syntax colours, shell and development
- Built-in help (AmigaGuide) and a full user guide in German and English;
  overview of all keyboard shortcuts in the Help menu

## Syntax highlighting

| Language | Files |
|---|---|
| C / C++ | `.c` `.h` `.cc` `.cpp` `.cxx` `.hh` `.hpp` `.inl` … |
| AmigaShell | `.script`, `Startup-Sequence`, `User-Startup` |
| ARexx | `.rexx` `.rx` |
| Makefile | `Makefile`, `.mk` `.make` |
| Assembler (68k and PowerPC) | `.s` `.asm` `.i` |
| Lua | `.lua` |
| Python 2.5 | `.py` `.pyw` |
| AmigaGuide | `.guide` `.amigaguide` |
| HTML / XML | `.html` `.htm` `.xhtml` `.xml` |
| Hollywood | `.hws` |

The language is chosen by file extension and can be changed by hand in
View > Syntax Language. In C/C++, AmigaOS types (`Node`, `Window`, `…IFace`), tag
names such as `MUIA_Window_Title` or `WA_Title` and the MUI builder macros
(`VGroup`, `Child`, `End` …) get their own colours. The colours are only a
display; plain text is saved.

## Requirements

- AmigaOS 4.1 with MUI 5
- MUI classes NList, NListview, NListtree, TheBar and TheBarVirt
  (OS4Depot: MCC_NList, MCC_NListtree, MCC_TheBar)
- `AvibeEditor.mcc` and `avibe.library` (included in the archive)
- Multiview for the help
- To build and debug your own programs: the AmigaOS 4 SDK with `make` and `gcc`,
  optionally `gdb`

## Installation

1. Copy `AvibeEditor.mcc` to `MUI:Libs/MUI/`
2. Copy `avibe.library` to `LIBS:`, then run `Avail FLUSH` in a shell
3. Put the drawer with `Avibe_Coder`, `Catalogs` and `Help` anywhere and start
   the program

If an MUI class is missing, Avibe Coder tells you at start what to install.
More notes are in `LIESMICH.txt` in the archive (German).

## Help

In the program: **Help** menu > "Help (AmigaGuide)…" (quick help, with a link to
the user guide) and "Keyboard Shortcuts…". The guides are in
[`dist/Help/english`](dist/Help/english) and [`dist/Help/deutsch`](dist/Help/deutsch).

## For developers

Structure, technical notes and development history are in
[`ENTWICKLUNG.md`](ENTWICKLUNG.md) and the [`Tagebuch.md`](Tagebuch.md) (both in
German). The editor is a modified copy of TextEditor.mcc, see
[`editor_mcc/README.md`](editor_mcc/README.md) (German).

## License and contact

Avibe Coder © 2026 Christian Foltin. All rights reserved.

The editor class `AvibeEditor.mcc` is a derived version of TextEditor.mcc
(© 1997–2000 Allan Odgaard, © 2005–2021 TextEditor.mcc Open Source Team) and is
released under the GNU Lesser General Public License 2.1 or later (see
[`editor_mcc/COPYING`](editor_mcc/COPYING)).

Contact: cfoltin@t-online.de
