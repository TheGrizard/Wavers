# SPDX-License-Identifier: MPL-2.0
# desktop renderer: make -C app/tools, then app/tools/render SCENE SECONDS OUT.wav (fm1-base in base/, or set FM1_BASE)
FM1_BASE ?= ../../base
WERROR ?=
CFLAGS = -O2 -g -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Wdouble-promotion -ffp-contract=off $(WERROR) -I$(FM1_BASE)/include -I../dsp
SRC = ../dsp/voice.c ../dsp/drums.c ../dsp/kick.c ../dsp/space.c ../dsp/tape.c ../dsp/patch.c ../dsp/engine.c
render: ../dsp/*.c ../dsp/*.h render.c
	$(CC) $(CFLAGS) -o render render.c $(SRC) -lm
clean-render:
	rm -f render
