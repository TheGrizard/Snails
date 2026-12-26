# SPDX-License-Identifier: MPL-2.0
# desktop renderer: make -C app/tools, then app/tools/render SEED SECONDS out.wav (fm1-base in base/, or set FM1_BASE)
FM1_BASE ?= ../../base
CFLAGS = $(WERROR) -O2 -std=gnu11 -Wall -Wextra -Wdouble-promotion -Wshadow -ffp-contract=off -DSNAIL_TOOL -I$(FM1_BASE)/include
SRC = ../dsp/snail.c ../dsp/trip.c
render: ../dsp/*.c ../dsp/*.h render.c
	$(CC) $(CFLAGS) -o render render.c $(SRC) -lm
clean-render:
	rm -f render
.PHONY: clean-render
