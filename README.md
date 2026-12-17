![GitHub stars](https://img.shields.io/github/stars/princeshahgithub/C-Projects?style=social&v=1)
![GitHub forks](https://img.shields.io/github/forks/princeshahgithub/C-Projects?style=social)
![GitHub issues](https://img.shields.io/github/issues/princeshahgithub/C-Projects)
![GitHub pull requests](https://img.shields.io/github/issues-pr/princeshahgithub/C-Projects)
![GitHub license](https://img.shields.io/github/license/princeshahgithub/C-Projects)

# C Programming Projects

A complete collection of ten C programming projects in increasing difficulty,
from basic to expert: calculator and ATM basics, data structures, games, a
hash table, a graph path finder, a chess engine, and finally a neural network
built from scratch. Each project is a single self-contained `.c` file with no
dependencies beyond the C standard library.

**[Live demos](https://princeshahgithub.github.io/C-Projects/)** — try the
projects in your browser (JavaScript recreations that mirror the C programs).

## Projects Included

| File | Project | Level | What it does |
| --- | --- | --- | --- |
| `P1-Simple-calculator.c` | Calculator | Basic | Basic arithmetic operations (`+`, `-`, `*`, `/`) |
| `P2-ATM-System.c` | ATM System | Basic | Check balance, deposit, and withdraw money |
| `P3-Student-Record-System.c` | Student Record System | Intermediate | Add, display, search, and delete student details |
| `P4-Library-Management-System.c` | Library Management System | Intermediate | Add, display, search, and delete book records |
| `P5-Circular-Queue.c` | Circular Queue | Intermediate | Enqueue, dequeue, and display a circular queue |
| `P6-Hangman-Game.c` | Hangman Game | Intermediate+ | Guess the hidden word letter by letter across 4 categories — [play the demo](https://princeshahgithub.github.io/C-Projects/hangman.html) |
| `P7-Hash-Table.c` | Hash Table Key-Value Store | Advanced | Insert, search, and delete key-value pairs with chaining — [try the demo](https://princeshahgithub.github.io/C-Projects/hash-table.html) |
| `P8-Graph-Path-Finder.c` | Graph Path Finder | Advanced+ | Shortest route between cities with Dijkstra's algorithm, plus BFS and DFS — [try the demo](https://princeshahgithub.github.io/C-Projects/graph-path-finder.html) |
| `P9-Chess-Engine.c` | Chess Engine with Minimax | Expert | Play chess against the computer: full legal move generation (castling, en passant, promotion), minimax with alpha-beta pruning and piece-square evaluation, selectable depth 1–4, undo, and a perft test — [play the demo](https://princeshahgithub.github.io/C-Projects/chess-engine.html) |
| `P10-Neural-Network.c` | Neural Network from Scratch | Expert+ | A multilayer perceptron with backpropagation and gradient descent that learns XOR and recognizes handwritten-style digits on a 5x7 pixel grid, with a gradient check proving the learning math — [try the demo](https://princeshahgithub.github.io/C-Projects/neural-network.html) |

## How to Run

Clone the repository:

```bash
git clone https://github.com/princeshahgithub/C-Projects.git
cd C-Projects
```

Compile and run any project with GCC. For example, the calculator:

```bash
gcc -std=c11 -Wall -Wextra P1-Simple-calculator.c -o calculator
./calculator
```

Swap in another filename to run a different project, for example:

```bash
gcc -std=c11 -Wall -Wextra P5-Circular-Queue.c -o circular-queue
./circular-queue
```

> **Note:** In the Student Record and Library systems, names, titles, and
> author names are single words (no spaces), and records are kept in memory
> only — they are not saved when the program exits.

For the chess engine, enter moves in coordinate notation such as `e2e4`.
Castling is the king move (`e1g1`), and promotion defaults to a queen unless
you add `q`, `r`, `b`, or `n` (for example `e7e8n`). It also has a built-in
perft test, and command-line modes: `./P9-Chess-Engine perft 3`,
`./P9-Chess-Engine legal`, and `./P9-Chess-Engine bestmove 3`, each optionally
taking a FEN position.

The neural network uses the math library, so compile it with `-lm`:

```bash
gcc -std=c11 -Wall -Wextra P10-Neural-Network.c -o neural-network -lm
./neural-network
```

From its menu you can train XOR, train the digit recognizer, classify sample
or hand-typed 5x7 digit patterns with per-digit confidence, change the hidden
layer size and learning rate, and run a gradient check. Command-line modes
`./neural-network xor`, `./neural-network digits`,
`./neural-network gradcheck`, and `./neural-network test` run the same checks
without the menu. Training uses fixed seeds, so results reproduce exactly.

## Contributions

Want to improve the projects? Feel free to open an issue or create a pull
request!

## License

This project is licensed under the [MIT License](LICENSE).

If you like this repository, star it to support!
