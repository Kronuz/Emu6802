# Emu6802

![Emu6802 tracing a program, with registers, memory and disassembly](screenshot.png)

An emulator for the Motorola 6802 that the Instituto Tecnológico de Morelia used to teach
Computer Architecture I and Digital Systems II from 1999, to more than a thousand students.
It emulates all 197 opcodes, has a built-in assembler and disassembler, single-step and
animated tracing, breakpoints and memory editing, and emulates a Motorola 6821 PIA whose
ports drive the PC's real parallel port. The interface is in Spanish: *Ayuda* (help), *Ejecuta*
(run), *Animar* (animate), *Guardar* (save).

Written in C++ with Watcom C/C++ 11.0 and the PMODE/W DOS extender; `run.bat` builds it with
[Open Watcom](https://github.com/open-watcom/open-watcom-v2). `license.txt` is Open Watcom's.

## Run it

With [DOSBox Staging](https://www.dosbox-staging.org): `dosbox Emu6802.exe`. Press `F1` for help.

## Read more

- [How to Emulate a 6802](https://kronuz.github.io/blog/how-to-emulate-a-6802/): the real code,
  and the bugs a test harness found in it 27 years later.
- [Emu6802](https://kronuz.github.io/projects/early-work/emu6802/) on my blog.

Part of my [early work](https://kronuz.github.io/projects/early-work/), the projects from my first website, recovered from an old backup.

Released under the MIT license, see `LICENSE`.
