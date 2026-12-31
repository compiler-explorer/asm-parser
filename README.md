# asm-parser

Categorises and filters assembly in a way that's understood by Compiler Explorer.

Possible filters as command line parameters:

* `-binary` changes to the Binary mode filtering that's based on the assembly output from GNU Objdump. For WebAssembly this keeps `__original_main` visible alongside the main wrapper
* `-unused_labels` try to filter out functions that aren't strongly used
* `-directives` filter out .directives
* `-comment_only` filter out comments
* `-whitespace`
* `-library_functions` try to filter out functions that belong in other libraries that are used (filtering is based on filepaths)
* `-dont_mask_filenames` always output the filename if available

Other parameters:

* `-plt` Also leaves out labels that End with `@plt` (without this, only labels that Start with `.plt` are left out)
* `-nocompat` Leaves some experimental extra information
* `-stdin` Reads assembly from STDIN instead of from a given file
* `-outputtext` Instead of writing to JSON, output the filtered assemblys
* `-debugdump` Also writes the parser's internal state to `./asm-parser-debugdump.json` (only for assembly text, not with `-binary`, `-stdin` or `-objdump`)
* `-objdump <path> -- <objdump arguments>` Runs objdump itself (without a shell) and parses its output as it comes in, implies `-binary`. Everything after `--` is passed to objdump as-is. Exits with a non-zero code when objdump can't be started or fails


### Example usage

Feeding an objdump via stdin into asm-parser:

`objdump -d a.out -l --insn-width=16 | asm-parser -stdin -binary`

Or let asm-parser run objdump, which doesn't need a shell:

`asm-parser -binary -objdump /usr/bin/objdump -- -d a.out -l --insn-width=16`

### Building locally (debug build)

You'll need `gcc` 10 or later (or hack your settings to support your compiler).

1. `setup.sh` sets up a venv, installs conan2 in it and uses that to install packages (fmt needs to be explicitly built for some reason):
```
$ ./setup.sh
```

2. Then you can:
```
$ cd build
$ cmake .. -DCMAKE_BUILD_TYPE=Debug
$ make -j$(nproc)
$ make test
```

(see https://github.com/compiler-explorer/asm-parser/blob/main/build.sh for an example, you might need to configure PATH first before doing so)

The built executable should be found in the path `./build/src/asm-parser` .

### Building a release

`CC=gcc CXX=g++ scripts/build-release.sh` makes the optimised build that is shipped for Linux, in `build-release`. It needs GCC, and `conan` on your `PATH`.
