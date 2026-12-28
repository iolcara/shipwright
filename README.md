# Shipwright

A small pixel-art Mac app, written in C++, that shows when more workers help a program and when they get in each other's way.

The Argonauts are home, but their old ship won't sail again. So two crews are building new ones, side by side at the port. One sailor insists he's faster alone. The other ship has a crew of eight.

![Two ships being built at a port at sunset. One worker has part of a hull done, while a crew of eight cheers under a finished ship with a striped sail.](screenshot.png)

**Every plank is real.** Shipwright cuts a job into 48 pieces and has your Mac really do them, first with one worker and then with eight. The workers write down when each piece was finished and by whom. The app then plays that recording back, slowed down enough to watch. The two pegs in each plank are the color of the tunic of whoever laid it.

A program's workers are called **threads**. A chip has several cores, and one thread can only keep one core busy.

## The three jobs

| Job | What the workers do | What to watch for |
|---|---|---|
| **The Planks** | Multiply two big tables of numbers. Each plank is a few rows of the answer. | Nobody needs anything from anybody else. |
| **One Hammer** | Drive in nearly 2 million nails, and share one hammer | Everyone waits their turn for it, for every single nail. |
| **Own Hammers** | Drive in the same nails, with a hammer each | Each worker keeps count alone and reports once at the end. |

The hammer is a **lock**, which programmers call a mutex. It keeps two workers from changing the same number at the same moment. One Hammer and Own Hammers get exactly the same answer, and the code differs by only a few lines.

## Use it

Press **Space** to start or stop, **1**, **2** or **3** to pick a job, and **R** to watch the replay again. The buttons do the same.

| On the dashboard | Meaning |
|---|---|
| Clock | How long the job took, including the time to start the workers |
| Processor | How long the cores were busy, all added together. Eight busy workers can use more of this than the clock shows. |
| Energy | What the job used, in millijoules (thousandths of a joule) |
| Steady within | How far the rounds were from the middle one. Smaller is better. |
| Planks per worker | The fewest and the most any one worker laid. Some cores are faster than others. |
| Planks at first finish | How far along each ship was when the faster one was done |

**How it stays fair:** the two crews take turns for five rounds and swap who goes first. The chip is brought up to speed before each turn. Each number is the middle one of the five, and so is the recording you watch. If any round comes to a different answer, there's no result at all.

## Build it

You need Apple's command line tools (`xcode-select --install`). Nothing else to download. Tested on an M2 Mac with macOS 27.3.1.

    cd app
    ./build.sh && open Shipwright.app

## What we found on one Mac

Measured on an M2 Mac running macOS 27.3.1 on battery. The whole report ran five times, and these are the middle values.

| Job | Workers | Clock | Energy (estimate) | Compared with one worker |
|---|---|---|---|---|
| The Planks | 1 | 36.3 ms | 221 mJ | |
| | 2 | 18.2 ms | 221 mJ | 2.0x as fast, same energy |
| | 4 | 10.3 ms | 222 mJ | 3.5x as fast, same energy |
| | 8 | 7.1 ms | 171 mJ | **5.1x as fast, 23% less energy** |
| One Hammer | 1 | 10.9 ms | 55 mJ | |
| | 2 | 58.6 ms | 235 mJ | 5.4x as long, 4.3x the energy |
| | 4 | 45.6 ms | 328 mJ | 4.2x as long, 5.9x the energy |
| | 8 | 45.9 ms | 266 mJ | **4.2x as long, 4.8x the energy** |
| Own Hammers | 1 | 3.5 ms | 11.7 mJ | |
| | 8 | 0.85 ms | 9.6 mJ | 4.1x as fast, 18% less energy |

With two workers, One Hammer varied a lot, from 41 to 62 ms. With two and four, Own Hammers went the way The Planks did: faster, for the same energy.

- **In The Planks and Own Hammers, more workers always saved time, but not always energy.** Two or four of them used as much as one, because the same work still had to be done. Only the crew of eight used less.
- **We think that's because of this chip.** It has four fast cores and four slower ones made to save power, and eight workers are enough to use them all. We haven't tested that explanation.
- **Sharing cost more than anything else here.** Eight workers with one hammer were busy for 284 ms to do what one worker did in 11.

This is one computer. Yours will give different numbers, so try it.

## Try other crews

The Terminal version does all three jobs with 1, 2, 4 and 8 workers:

    c++ -std=c++17 -O2 -pthread meter.cpp crew.cpp contest.cpp main.cpp -o shipwright
    ./shipwright
    ./shipwright --csv > report.csv

## What it can't tell you

- Energy is **your Mac's own estimate**, and only for the processor. It leaves out the screen, memory, graphics and fans, so it isn't what your electric meter would show.
- Only Macs share an energy count. On other computers the dashboard leaves it out.
- The crew always has eight workers. On a computer with fewer than eight cores, some of them have to share a core.
- In One Hammer, the hammer is drawn with whoever finishes the next plank. Really it changes hands far too often to draw.
- The replay shows when each plank was finished, not when it was started.

## How it's laid out

| File | Job |
|---|---|
| `crew.cpp` | The three jobs, and the threads that do them. **Start reading here.** |
| `contest.cpp` | The fair way of measuring |
| `meter.cpp` | Reads the energy and time this program has used. The only part that depends on the system. |
| `main.cpp` | The Terminal version |
| `test.cpp` | Checks all of that |
| `app/scene.cpp` | The port, the ships and the crews at work |
| `app/art.cpp`, `app/canvas.cpp` | People, shapes, letters and pixels |
| `app/app.cpp` | The buttons, the replay and the dashboard |
| `app/main.mm` | The Mac window |
| `app/test_app.cpp` | Checks the app without opening a window |

## Privacy

Shipwright runs only on your computer. It has no internet code, saves nothing itself, and quits when you close its window. macOS may keep a small graphics cache for it, as it does for other apps. It draws 15 pictures a second, like an old video game, and stops completely when the replay is over or its window is hidden.

## Limits

- The Planks uses about 7 MB of memory while it's measured, and gives it back at the end.
- Everything pauses for a moment during each turn. That keeps the drawing out of the measurement.
- VoiceOver can't read the screen.

If your Mac is set to **Reduce motion**, Shipwright shows one still picture instead of the replay: the moment the first ship is finished.

A companion to [Thaw](https://github.com/iolcara/thaw), [Knots](https://github.com/iolcara/knots), [Furrows](https://github.com/iolcara/furrows) and [Lamplighter](https://github.com/iolcara/lamplighter), whose meter it borrows. Built with help from Claude. The code is under the MIT license.
