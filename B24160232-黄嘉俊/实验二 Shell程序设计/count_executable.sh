#!/bin/bash
count=0
for file in *; do
  if [[ -f $file && -x $file ]]; then ((count+=1)); fi
done
echo "Total of $count files executable"
