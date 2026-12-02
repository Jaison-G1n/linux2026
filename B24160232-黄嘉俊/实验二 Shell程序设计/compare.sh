#!/bin/bash
read -r -p "Enter the first integer: " first
read -r -p "Enter the second integer: " second
if ! [[ $first =~ ^-?[0-9]+$ && $second =~ ^-?[0-9]+$ ]]; then echo "Invalid integer" >&2; exit 1; fi
if (( first > second )); then echo "$first is greater than $second";
elif (( first < second )); then echo "$first is less than $second";
else echo "$first is equal to $second"; fi
