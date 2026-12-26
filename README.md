# Hamming (7,4) Error-Correcting Code in C

[![CI](https://github.com/iDevelopp/CodeCorrecteurs/actions/workflows/ci.yml/badge.svg)](https://github.com/iDevelopp/CodeCorrecteurs/actions/workflows/ci.yml)

A small C implementation of a binary linear block code. It encodes 4-bit
messages into 7-bit codewords, simulates a bit flip during transmission, then
locates and corrects the error with syndrome decoding.

The project started as coursework for the
[information theory course](http://web.seinturier.fr/teaching/information-theory)
at the University of Toulon. Code identifiers and comments are in French.

## How it works

```mermaid
flowchart LR
    M["Message<br/>4 bits"] -->|"encode (G)"| C["Codeword<br/>7 bits"]
    C -->|"bruite: flip one bit"| R[Received word]
    R -->|"syndrome (H)"| S["Syndrome<br/>3 bits"]
    S -->|"indice_colonne: match a column of H"| E[Error position]
    E -->|corrige| F[Corrected codeword]
    F -->|decode| D["Message<br/>4 bits"]
```

- `G` is the 4×7 generator matrix. The code is systematic: the message sits in
  the four low bits of the codeword.
- `H` is the 3×7 parity-check matrix. A valid codeword has a zero syndrome.
- After a single-bit error, the syndrome equals the column of `H` at the
  position of the error. Flipping that bit restores the codeword.
- The minimum distance is 3, so the code corrects `(3 - 1) / 2 = 1` error.

Vectors are stored in one `unsigned char`, with bit 0 as the first component.
Printed vectors therefore show the least significant bit on the left.

## Getting started

You need `make` and a C compiler (GCC or Clang).

```bash
git clone https://github.com/iDevelopp/CodeCorrecteurs.git
cd CodeCorrecteurs
make run
```

The demo prints the 16 codewords, the minimum distance and the syndromes. It
then corrupts seven words and repairs them. One line of its output, wrapped
here for readability:

```text
vecteur original: (0, 1, 0, 0, 1, 1, 1)- syndrome original: (0, 0, 0)
- vecteur bruité: (0, 0, 0, 0, 1, 1, 1) syndrome : (1, 1, 1)
Après correction: (0, 1, 0, 0, 1, 1, 1)décodé : (0, 1, 0, 0)
```

### Using the functions

```c
#include "code_correcteur.h"

VECTEUR G[4] = {0x51, 0x72, 0x34, 0x68};
VECTEUR H[3] = {0x17, 0x2E, 0x4B};

VECTEUR word = encode(G, 5, 4, 7);          /* message 5, k = 4, n = 7 */
bruite(&word, 7, 2);                        /* flip bit 2 */
VECTEUR fixed = corrige(word, H, 4, 7);
VECTEUR message = decode(fixed, 4, 7);      /* 5 again */
```

## Project structure

| File | Role |
|---|---|
| `vecteurs.c` | Bit vectors: creation, conversion, display |
| `mots.c` | Word enumeration, weight, Hamming distance |
| `codage.c` | Encoding, minimum distance, correction capacity |
| `controle.c` | Syndrome computation |
| `bruitage.c` | Error injection |
| `correction_decodage.c` | Error location, correction, decoding |
| `main.c` | Demo program |
| `tests/` | Test suite |

## Testing and code quality

| Command | What it does |
|---|---|
| `make test` | Runs the test suite |
| `make sanitize` | Runs the tests and the demo with AddressSanitizer and UBSan |
| `make coverage` | Measures coverage, fails under 90 % of lines (needs `gcovr`) |
| `make lint` | Runs `clang-tidy` (bug-finding checks) |

The input space is small enough to be tested exhaustively: all 16 messages are
encoded, corrupted at each of the 7 positions, corrected and decoded. Line
coverage of the library is 100 %; the demo program `main.c` is not measured.

GitHub Actions runs all of these commands on every push to `main` and on every
pull request, with GCC and Clang on Linux and Clang on macOS.

## Known limitations

- Two errors in the same codeword are miscorrected. This follows from the
  minimum distance of 3, and a test documents it.
- Vectors hold at most 8 bits, so longer codes are not supported.
- `decode` assumes a systematic code with the message in the low bits.
- The demo uses fixed matrices and takes no command-line arguments.

## Possible improvements

- Extended Hamming (8,4) code, to detect double errors.
- Wider vectors, to support codes such as Hamming (15,11).
- Encoding and decoding of files through a noisy channel simulation.

## License

No license has been chosen yet, so all rights are reserved by default.
