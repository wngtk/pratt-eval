#!/usr/bin/env bats

check() {
    res=0
    if [ "$status" != "$1" ]; then
        echo "FAIL: expected exit code $1, got $status"
        echo "output:"
        echo "$output"
        res=1
    fi
    got="$(echo $output | xargs)"
    if [ "$got" != "$2" ]; then
        echo "FAIL: unexpected output"
        echo "$got"
        echo ""
        echo "diff:"
        diff -Z -B -u <(echo "$2") <(echo "$got")
        res=2
    fi
    return "$res"
}

setup() {
    test -x eval || make
}

# ========== literals ==========

@test "literal: 42" {
  run ./eval "42"
  check 0 "42"
}

@test "literal: 0" {
  run ./eval "0"
  check 0 "0"
}

# ========== basic arithmetic (a op b) ==========

@test "add: 2 + 3" {
  run ./eval "2 + 3"
  check 0 "5"
}

@test "add: 0 + 0" {
  run ./eval "0 + 0"
  check 0 "0"
}

@test "add: 100 + 200" {
  run ./eval "100 + 200"
  check 0 "300"
}

@test "sub: 5 - 3" {
  run ./eval "5 - 3"
  check 0 "2"
}

@test "sub: 3 - 5" {
  run ./eval "3 - 5"
  check 0 "-2"
}

@test "sub: 10 - 0" {
  run ./eval "10 - 0"
  check 0 "10"
}

@test "mul: 4 * 3" {
  run ./eval "4 * 3"
  check 0 "12"
}

@test "mul: 0 * 100" {
  run ./eval "0 * 100"
  check 0 "0"
}

@test "mul: 7 * 8" {
  run ./eval "7 * 8"
  check 0 "56"
}

@test "div: 10 / 2" {
  run ./eval "10 / 2"
  check 0 "5"
}

@test "div: 7 / 2 (truncation)" {
  run ./eval "7 / 2"
  check 0 "3"
}

@test "div: 0 / 5" {
  run ./eval "0 / 5"
  check 0 "0"
}

@test "div by zero: 5 / 0" {
  run ./eval "5 / 0"
  check 1 "division by zero"
}

@test "div by zero: 0 / 0" {
  run ./eval "0 / 0"
  check 1 "division by zero"
}

@test "div by zero: (1 + 2) / (3 - 3)" {
  run ./eval "(1 + 2) / (3 - 3)"
  check 1 "division by zero"
}

# ========== unary operators (-a, +a) ==========

@test "unary minus: -5" {
  run ./eval "-5"
  check 0 "-5"
}

@test "unary plus: +5" {
  run ./eval "+5"
  check 0 "5"
}

@test "double negation: --5" {
  run ./eval "--5"
  check 0 "5"
}

@test "combined unary: -+-5" {
  run ./eval "-+-5"
  check 0 "5"
}

# ========== mixed (a op -b) ==========

@test "mixed: 3 + -2" {
  run ./eval "3 + -2"
  check 0 "1"
}

@test "mixed: 3 - -2" {
  run ./eval "3 - -2"
  check 0 "5"
}

@test "mixed: 3 * -2" {
  run ./eval "3 * -2"
  check 0 "-6"
}

@test "mixed: -10 + 3" {
  run ./eval "-10 + 3"
  check 0 "-7"
}

# ========== parenthesized expressions ==========

@test "parens: (2 + 3) * 4" {
  run ./eval "(2 + 3) * 4"
  check 0 "20"
}

@test "parens: 2 * (3 + 4)" {
  run ./eval "2 * (3 + 4)"
  check 0 "14"
}

@test "parens: (10 - 2) / (1 + 1)" {
  run ./eval "(10 - 2) / (1 + 1)"
  check 0 "4"
}

@test "parens: ((1 + 2) * (3 + 4))" {
  run ./eval "((1 + 2) * (3 + 4))"
  check 0 "21"
}

# ========== negated parenthesized expressions ==========
# -(expr)

@test "negated parens: -(3 + 4)" {
  run ./eval "-(3 + 4)"
  check 0 "-7"
}

@test "negated parens: -(10 - 2)" {
  run ./eval "-(10 - 2)"
  check 0 "-8"
}

@test "negated parens: -(-5)" {
  run ./eval "-(-5)"
  check 0 "5"
}

@test "negated parens: -(0)" {
  run ./eval "-(0)"
  check 0 "0"
}

@test "negated parens: +(3 + 4)" {
  run ./eval "+(3 + 4)"
  check 0 "7"
}

@test "negated parens: --(3 + 4)" {
  run ./eval "--(3 + 4)"
  check 0 "7"
}

@test "mixed negated parens: 10 + -(3 + 4)" {
  run ./eval "10 + -(3 + 4)"
  check 0 "3"
}

@test "mixed negated parens: 5 * -(2 + 3)" {
  run ./eval "5 * -(2 + 3)"
  check 0 "-25"
}

@test "mixed negated parens: -(1 + 2) * -(3 + 4)" {
  run ./eval "-(1 + 2) * -(3 + 4)"
  check 0 "21"
}

@test "nested negated parens: -(-(1 + 2))" {
  run ./eval "-(-(1 + 2))"
  check 0 "3"
}

# ========== hex literals ==========

@test "hex: 0xff" {
  run ./eval "0xff"
  check 0 "255"
}

@test "hex: 0xFF" {
  run ./eval "0xFF"
  check 0 "255"
}

@test "hex: 0x0" {
  run ./eval "0x0"
  check 0 "0"
}

@test "hex: 0x1a" {
  run ./eval "0x1a"
  check 0 "26"
}

@test "hex: 0xABCD" {
  run ./eval "0xABCD"
  check 0 "43981"
}

@test "hex in expression: 0xff + 1" {
  run ./eval "0xff + 1"
  check 0 "256"
}

@test "hex in expression: 0x10 * 0x10" {
  run ./eval "0x10 * 0x10"
  check 0 "256"
}

@test "hex in expression: 0xff - 0xa" {
  run ./eval "0xff - 0xa"
  check 0 "245"
}

@test "negated hex: -0xff" {
  run ./eval "-0xff"
  check 0 "-255"
}

@test "hex in parens: (0xf + 0xf) * 2" {
  run ./eval "(0xf + 0xf) * 2"
  check 0 "60"
}
