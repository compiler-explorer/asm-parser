# ObjDumpParser: main loop and states

An overview of how `ObjDumpParser` (`src/objdump/`) reads objdump output, written in preparation for
[#21](https://github.com/compiler-explorer/asm-parser/issues/21) (an enum for the parser states). It describes the
shape of the parser, not every detail: the code is the reference.

## Input

The output of `objdump -d -l` (GNU) or `llvm-objdump -d -l`:

```
a.out:     file format elf64-x86-64                    <- file header

Disassembly of section .text:                          <- section header

0000000000401020 <main>:                               <- label
main():                                                <- function name
/app/example.cpp:7                                     <- source reference
  401020:	31 c0          	xor    eax,eax         <- instruction
  401022:	e8 00 00 00 00 	call   401027 <foo>    <- instruction with a label reference
			401023: R_X86_64_PLT32	foo-0x4          <- relocation
```

## The main loop

`fromStream` reads the input one character at a time. Each character is handled according to where in the line the
parser is, and is usually appended to the text collected for the current part of the line. A newline finishes the
line (`eol()`) and resets the per-line state, so every line starts in the Address state. The loop ends at the end of
the input or when the line limit is reached, after which `finishParsing()` cleans up.

The state is a set of booleans in `ObjDumpParserState`. They are tested in a fixed order, so more than one can be set
at a time, and the first one tested wins.

## States within a line

| State | Reads |
|---|---|
| Address | the first word of a line: an address, `Disassembly`, a source path or something to ignore |
| Label | `<name>:` after the address of a label line |
| Opcodes | the hex bytes after `address:` |
| Relocation | `R_...` and its symbol |
| SectionHeader / SectionName | `Disassembly of section <name>:` |
| SourceRefFile / SourceRefLine | `path:line` |
| Text | the instruction, until a ` # ` comment |
| Comment | the comment after the instruction |
| SkipRestOfLine | nothing: function name lines, file headers and the like |

```mermaid
stateDiagram-v2
    direction LR
    [*] --> Address: start of line

    Address --> SourceRefFile: a path
    Address --> Opcodes: hex address and colon
    Address --> Label: hex address and whitespace
    Address --> SectionHeader: Disassembly
    Address --> SkipRestOfLine: anything else

    Opcodes --> Text: end of the hex bytes
    Opcodes --> Relocation: R
    Text --> Comment: spaced hash

    SectionHeader --> SectionName
    SectionName --> SkipRestOfLine: colon

    SourceRefFile --> SourceRefLine: colon
    SourceRefLine --> SkipRestOfLine: whitespace

    Label --> [*]: newline
    Text --> [*]: newline
    Comment --> [*]: newline
    Relocation --> [*]: newline
    SourceRefLine --> [*]: newline
    SkipRestOfLine --> [*]: newline
```

Two flags last longer than a line: one skips every line until the next label (for functions that aren't shown), and
one stops the loop.

## End of a line

```mermaid
flowchart TD
    A[newline] --> B{label line?}
    B -- yes --> C[handle the label]
    B -- no --> D
    C --> D{skipping this function?}
    D -- yes --> R
    D -- no --> E{source reference?}
    E -- yes --> F[update the current source] --> R
    E -- no --> G{anything collected?}
    G -- no --> R
    G -- yes --> H[build the line with the current section and source]
    H --> J{line limit reached?}
    J -- yes --> K[stop parsing] --> R
    J -- no --> N[add the line] --> R
    R[reset to the Address state]
```

Source references and labels are not lines of their own in the output: a source reference sets the source of the
lines that follow it, a label becomes a label line and an entry in the label list. objdump only prints a source
reference when it changes, so the current source carries over within a function.

The line limit only counts lines that will be shown. Lines of a function that may still be removed (library code,
or a function that is hidden unless referenced) don't count yet.

## Labels and functions

A label that doesn't start with `.L` starts a new function, and is the point where the previous function is judged:

```mermaid
flowchart TD
    A[function label] --> B[previous function: remove it if it had no user code and library functions are filtered]
    B --> C[clear the current source]
    C --> D{visibility of the new function}
    D -- hidden --> E[skip until the next label]
    D -- hidden unless referenced --> F[parse it, decide at the end]
    D -- shown --> G[parse it]
```

## End of the input

`finishParsing()` judges the last function as a label would have, keeps the hidden functions that shown code refers
to (if they fit within the limit), removes the rest, and cuts the output to the line limit with a
`[truncated; too many lines]` marker.

## Character-level state machine

The loop in `fromStream` drawn as an automaton over single characters. The flags in `ObjDumpParserState` only say
which part of the line is being read; the rest of the state is in what has been collected so far (empty, all hex, a
trailing space, ...). Here those are drawn as states of their own.

Character classes:

- `ws`: a space or a tab (`\r` is dropped before anything else)
- `hex`: `0-9` and `a-f`, lowercase only
- `letter`: `A-Z` and `a-z`
- `any`: any character other than a newline
- `other`: any character that no other edge of the state matches
- a quoted string: that sequence of characters

A newline leads from every state back to `A0` (see [Actions](#actions)), so those edges aren't drawn.

```mermaid
stateDiagram-v2
    state "Address (empty)" as A0
    state "Address (all hex)" as AH
    state "Address (other word)" as AW
    state "Address (one letter)" as AL
    state "Address (Disassembly)" as ADis
    state "Label" as L
    state "Opcodes (empty)" as O0
    state "Opcodes (after hex)" as OH
    state "Opcodes (after space)" as OSp
    state "Opcodes (after tab)" as OTab
    state "Relocation" as Rel
    state "Section header" as S1
    state "Section header (no match)" as SDead
    state "Section header (matched)" as SSec
    state "Section name" as SN
    state "Source file" as SR
    state "Source line" as SRL
    state "Text (empty)" as T0
    state "Text" as T
    state "Text (after ws)" as TW
    state "Text (after spaced hash)" as TH
    state "Comment" as C
    state "Skip rest of line" as K

    [*] --> A0
    A0 --> A0 : ws, semicolon
    A0 --> T0 : colon
    A0 --> SR : slash
    A0 --> AH : hex
    A0 --> AL : letter
    A0 --> ADis : "Disassembly"
    A0 --> AW : other

    AL --> SR : colon, next is slash or backslash

    AH --> AH : hex, semicolon
    AH --> O0 : colon
    AH --> L : ws
    AH --> SR : slash
    AH --> AW : other

    AW --> AW : semicolon, other
    AW --> K : colon, ws
    AW --> SR : slash

    ADis --> S1 : space
    ADis --> SDead : tab

    L --> L : any

    O0 --> O0 : ws
    O0 --> OH : hex
    O0 --> Rel : R
    O0 --> T : other
    OH --> OH : hex
    OH --> OSp : space
    OH --> OTab : tab
    OH --> Rel : R
    OH --> T : other
    OSp --> T0 : ws
    OSp --> OH : hex
    OSp --> Rel : R
    OSp --> T : other
    OTab --> OSp : space
    OTab --> OTab : tab
    OTab --> OH : hex
    OTab --> Rel : R
    OTab --> T : other

    Rel --> Rel : any

    S1 --> SSec : "of section "
    S1 --> SDead : any
    SDead --> SDead : any
    SSec --> SN : any
    SN --> SN : other
    SN --> K : colon

    SR --> SR : other
    SR --> K : colon, Windows path and next is not a digit
    SR --> SRL : colon
    SRL --> SRL : colon, other
    SRL --> K : ws

    T0 --> T0 : ws
    T0 --> T : other
    T --> T : other
    T --> TW : ws
    TW --> TW : ws
    TW --> TH : hash
    TW --> T : other
    TH --> C : ws
    TH --> T : other
    C --> C : any

    K --> K : any
```

It is nondeterministic where the code decides with an `if`. When more than one path matches, the code takes:

- the Windows drive path (`AL`) over `AH` or `AW` at the colon, when it is followed by a slash or backslash;
- the `Disassembly` path over `AW` when the word is exactly `Disassembly`;
- `SSec` over `SDead` when the text is exactly `Disassembly of section `;
- the file header edge from `SR` to `K` over the one to `SRL`.

### Actions

| Transition | Action |
|---|---|
| `AH` to `O0` or `L` | `address()` stores the address |
| `AW` to `K` on ws | `inLabel` is set as well; `label()` sees empty text at the end of the line and does nothing |
| `OSp` to `T0` | `opcodes()` stores the bytes and clears the text |
| into `Rel` | three spaces are added before the `R`; tabs become spaces |
| `SSec` to `SN` | the character starts the section name |
| `SN` to `K` | the section is set |
| `SR` to `SRL` | the source file is set and checked for user code |
| `SRL` to `K`, or a newline in `SRL` | the line number is set |
| `TH` to `C` | `labelref()` runs on the text before the comment |
| newline | `labelref()` runs (except in `L` and `C`), then `eol()`; `commonReset()` goes back to `A0` |

While `ignoreUntilNextLabel` is set the transitions stay the same, but addresses, opcodes and label references aren't
parsed and `eol()` drops the line.

### Flags per state

| States | Flags |
|---|---|
| `A0`, `AH`, `AW`, `AL`, `ADis` | `inAddress` |
| `L` | `inLabel` and `inOpcodes`; `inLabel` is tested first |
| `O0`, `OH`, `OSp`, `OTab` | `inOpcodes` |
| `Rel` | `inRelocation` |
| `S1`, `SDead`, `SSec` | `inSectionStart` |
| `SN` | `inSectionStart`, `inSectionName` |
| `SR` | `inSourceRef` |
| `SRL` | `inSourceRef`, `inSourceRefLineNumber` |
| `T0`, `T`, `TW` | none |
| `TH` | `afterSpacedHash` |
| `C` | `inComment` |
| `K` | `skipRestOfTheLine` |
