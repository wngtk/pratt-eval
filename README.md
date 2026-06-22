# eval

A small command-line arithmetic expression evaluator written in C.

## Build

```sh
make
```

## Run

Evaluate a single expression:

```sh
./eval "2 + 3 * 4"
```

Start the interactive REPL:

```sh
./eval
```

## Test

```sh
make test
```

Tests use [BATS](https://github.com/bats-core/bats-core) and are in `test-1.bats`.

## Examples

```sh
./eval "42"                 # 42
./eval "2 + 3 * 4"          # 14
./eval "(2 + 3) * 4"        # 20
./eval "-5 + 3"             # -2
./eval "0xff + 1"           # 256
./eval "5 / 0"              # exits with code 1: division by zero
```

## Clean

```sh
make clean
```
