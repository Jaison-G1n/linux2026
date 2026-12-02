#!/bin/bash
prime() {
  local n=$1 i
  (( n >= 2 )) || return 1
  for ((i=2; i <= n/i; i++)); do (( n % i == 0 )) && return 1; done
  return 0
}
if ! [[ ${1-} =~ ^-?[0-9]+$ ]]; then echo "Usage: $0 integer" >&2; exit 1; fi
if prime "$1"; then echo "$1 is a prime!"; else echo "$1 is not a prime!"; fi
