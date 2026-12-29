**English** · [简体中文](./README.zh-CN.md)

# Minecrash

*A compact, classic Minesweeper game written in C++.*

> Will you crash the mines, or will the mines crash you? Either way, C++ crashed the developer first. 😾

## AI Usage

The GUI was written entirely by an LLM. The author handled the backend logic and playtesting.

## Preview

<p align="center">
  <a href="./static/preview-default.png"><img src="./static/preview-default.png" width="34%" alt="Default theme on a 16 × 16 Normal board with numbered cells, flags and question marks"></a>
  <a href="./static/preview-christmas.png"><img src="./static/preview-christmas.png" width="63%" alt="Christmas theme on Hard with trees, candy canes and the gift box hit at row 7, column 14 highlighted in red"></a>
</p>

The default theme is on the left and the [Christmas theme](https://github.com/KaguraNaku/minecrash-ext/tree/main/themes/christmas) is on the right.

## Build & Run

- A C++26 compiler and standard library with support for `std::inplace_vector`.
- CMake ≥ 3.25
- Ninja
- Qt 6 Widgets & LinguistTools
- Qt 6 Multimedia (only needed to build the audio plugin)

```bash
cmake --preset release
cmake --build --preset release
./build/release/minesweeper
```

You’ll find more themes in [Minecrash EXT](https://github.com/KaguraNaku/minecrash-ext). You can use any of them as a starting point for your own.

```bash
git submodule update --init -- ext
cmake --preset packages
cmake --build --preset packages
./build/packages/minesweeper
```

## How to Play

Gameplay is similar to that of Minesweeper on Windows or KMines on KDE.

## Memory Usage Compared with KMines

Tested on x86-64 with an Intel Core i5-12600KF running Arch Linux 7.3.8-zen1.

| Metric | Minecrash | KMines | Reduction |
|---|---:|---:|---:|
| RSS | **133.39 MiB** | 316.72 MiB | 57.88% |
| PSS | **34.88 MiB** | 210.46 MiB | 83.43% |
| USS | **16.34 MiB** | 186.92 MiB | 91.26% |

Data came from `/proc/<pid>/status`, `/proc/<pid>/smaps_rollup` and `/proc/<pid>/smaps`.

The difference in PSS was 175.58 MiB, with anonymous pages ([`Pss_Anon`](https://docs.kernel.org/filesystems/proc.html#:~:text=Pss_Anon)) accounting for about 96% of it.

## Behind the Mines

I’d been brushing up on Bayesian inference when something occurred to me. In Minesweeper, the mines are already in place by the time the board is generated. From the player’s point of view, though, whether there’s a mine under any given square is still random. So every time I open a square and get a new observation, what’s the posterior probability that each of its neighbors contains a mine? Then I thought, well, from an operations research perspective, I could formulate this as an integer linear program. And while I’m at it, I could even store the sparse constraint matrix in COO format.

Fine. I wanted to write a solver. But a solver needs a board, and hooking it up to KMines sounded like too much trouble, so I wrote my own.

I like implementing algorithms in C++ because I get to dig into how the underlying data structures actually work. I also get to squeeze more out of the hardware, both in memory and computation. Admittedly, I hadn’t written all that much C++ before this.

All told, I spent about a day figuring out the rules and working out the algorithms, then several more days wrestling with the assorted oddities of C++ containers and syntax. I remember [Robert Donner saying much the same thing about writing Microsoft Minesweeper](https://www.shacknews.com/article/120300/bet-on-black-how-microsoft-and-xbox-changed-pop-culture?page=4#:~:text=Donner%20got%20the%20idea). One night, he figured. Maybe a weekend. It took him a few days.

I’m more convinced than ever that Linus had C++ pegged. **HORRIBLE LANGUAGE.** Why on earth did I have to wait until C++26 for basic things I’d expect any modern language to support? The syntax I’m using spans decades, and the moment I finish writing something, somebody tells me there’s a newer way to write it. I finally gave in and set up clangd and clang-format. More homework. I tore the whole thing up and rewrote the internals several times before I got a version I was reasonably happy with.

The first thing I thought about was how to store the board. A square either has a mine or it doesn’t, so a bitmap will do. In came `std::bitset`. Then I found out I had to commit to the maximum board size at compile time, even if I never used it. Stupid. So I switched to `std::vector<bool>`. Incidentally, I think this whole `std::` business is stupid as hell too.

Originally I had separate bitsets for mines, flags, revealed squares and so on. With `maxRows * maxCols = 2500`, just those three took up 7,500 bits. Didn’t matter how low I set the difficulty or how few squares I needed. All I wanted was a little 9×9 game on Easy and you’re giving me 2,500 × 3 bits? Ridiculous.

I started wondering whether a square could be both Flagged and Revealed. They seemed mutually exclusive. Could I get away with a single bitset for the two? Then I remembered the left, right and middle mouse buttons, which brought question marks, chording and a whole bunch of other things into the picture.

So I’ve got three ways to click a square. What does each one do to it? Left-click a question mark and the square opens. Right-click it and the question mark goes away. Left-click a flag and nothing happens. Right-click it and you get a question mark. Writing an `if` for every single case felt stupid, looked ugly and was a pain to read.

Couldn’t I put the clicks down one side of a matrix and the states across the top? Draw a state transition diagram. Start at a flag, and a left click takes you right back to the flag. A right click takes you to a question mark.

What states can a square be in? Hidden, Flagged, Questioned or Revealed. Reveal a square with a mine under it and you’re dead. Put a flag on it and you can’t open it.

So I gave the left and right buttons a four-entry transition table each. Use the current state as the index, look up the next state and write it back.

| Action | Hidden | Flagged | Questioned | Revealed |
|---|---|---|---|---|
| Left Click | Revealed | Flagged | Revealed | Revealed |
| Right Click | Flagged | Questioned | Hidden | Revealed |

Middle click only does anything on a revealed number. That rules out the other three states, and I still have to count the flags next door. Hardly worth another table. I handled chording separately.

Of course, at the time I had no idea I’d just built a state machine. When I found out, all I could think was, damn those old guys for being born a hundred years before me.

Then I thought, four states, four bitsets? What a pain. And I’d still need another one for the mines.

$$
\log_2(4)=2
$$

Why couldn’t I map one logical square to two physical bits and cram all four states in there? I then spent half a day fiddling with binary.

I ended up writing a `SuperBitSet` with a configurable bit width. That became `SuperBoolVector` because of the fixed-length issue I mentioned earlier. And if I already know how many states the enum has, why am I specifying the bit width myself? I made the compiler figure it out.

```cpp
static constexpr auto bits_ =
    std::bit_width(static_cast<unsigned>(Cellstate::Count) - 1u);

SuperBoolVector<bits_> cellStates_;
```

Now I don’t even have to care how many more states I add.

Determined to save every last bit, I picked a fight with unsigned integers and ended up having to study implicit conversions and integer promotions. I explicitly asked for two `uint8_t`s. Why are you turning them into `int`s the moment I do arithmetic on them? What did I go to all that trouble picking the types for?

I wrote Chord and Flood Fill, tested them in isolation and discovered the cost of recursive stack frames. The actual data for a 50×50 board fits in under 1 KiB. In a simulated worst case, I estimated that recursively opening it could chew through over 350 KiB of stack space.

In pursuit of our grand ambition to fit this game into a smart door lock, I was forced to learn about lambdas and put together an explicit stack. It’s a little ugly, but it saves a lot of memory when Flood Fill opens a large area.

Then I realized I was scanning the entire board every time I wanted to know how many flags, mines or revealed squares there were. Why don’t I just keep a few counters? Of course, that’ll cost me a few more bytes.

I measured it. Before the counters, `Board` took up 88 bytes. After the counters, 88 bytes. Turns out the two `uint16_t`s I added fit perfectly into the four bytes of padding the compiler had left for alignment. I get those for free?

And then I found out that after all that work getting the board data down to under 1 KiB, the `std::random_device` and `std::mt19937` objects I used to scatter the mines at the start of a game took up 10,000 bytes between them on my machine.

So I outsourced random number generation to the operating system, then outsourced the implementation of that and the GUI to Codex. I think he’s picked up my penny-pinching habits. He even draws the little faces on the fly with Bézier curves and ellipses.

While he was at it, Codex improved mine placement with Floyd’s algorithm for sampling without replacement. I used to draw a random index and, if there was already a mine there, draw again. Now I don’t even have to reroll on a collision.

If I’m putting 2,400 mines on a board with 2,500 squares, why don’t I just pick 100 squares that don’t have mines?

$$
\binom{2500}{2400}=\binom{2500}{100}
$$

There’s still room to optimize the backend, but I’ve already paid for my satisfaction in hair. The rest can wait. Looking back at the backend I wrote, I’ll say it outright. **It’s a work of art.**

I went from C to Java to learn how to build business applications, then from Java to Python for web scraping and data science. Now I’m even vibe coding. I’d started to worry that if I kept going like this, I’d gradually lose my grip on my own code.

So I dug out my math books again and used an extremely abstract language to implement an extremely abstract science. It was torture. I’m very pleased with the result.

All I wanted to do was write a solver to play around with probabilistic inference. Somehow I’ve written the entire game and I haven’t even started on the solver.

Guess I’ll put in some overtime and ship it as an extension.

---

All editing courtesy of Dumbass,[^1] my full-time research assistant and part-time artificial intelligence. I was so pleased with the game that I got carried away admiring it, and the README I wrote was all over the place. The edited version still smells a little of AI, but I can live with it. So here it is.

## License

Minecrash is licensed under the [GNU General Public License, version 3 or later](./LICENSE) (`GPL-3.0-or-later`).

[^1]: Originally named Carl, he was awarded the honorary title of “Dumbass” after failing to prove the Riemann Hypothesis within the allotted time. Having since bet the author that he could prove it before the Year of the Cat, he will have his official name restored in said year.
