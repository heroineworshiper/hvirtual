#!/bin/sh

# bash
#cd -- "$(dirname -- "${BASH_SOURCE[0]}")" || exit
# dash
cd -- "$(dirname -- "$0")" || exit 1
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:.
./cinelerra.bin

