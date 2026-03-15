#   Copyright (C) 2024
#
# This file is free software; you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; see the file COPYING. If not see
# <http://www.gnu.org/licenses/>.

PS5_HOST ?= ps5
PS5_PORT ?= 9021

ifdef PS5_PAYLOAD_SDK
    include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
else
    $(error PS5_PAYLOAD_SDK is undefined)
endif

CFLAGS := -Wall -Werror -O2 -flto -Ilz4_src/lib

# Copy source from lz4_workflow if needed
$(shell if [ ! -f LZ4DecompressionPS5.c ] && [ -f lz4_workflow/LZ4DecompressionPS5.c ]; then cp lz4_workflow/LZ4DecompressionPS5.c .; fi)

# Build both LZ4 library and decompression ELF
all: lz4.a LZ4DecompressionPS5.elf

# Download and build LZ4 library
lz4.a:
	if [ ! -d lz4_src ]; then git clone https://github.com/lz4/lz4.git lz4_src; fi
	cd lz4_src && make -C lib lib MESON_DEPENDENCIES= CC="$(CC)" CFLAGS="$(CFLAGS)" || true
	cp lz4_src/lib/liblz4.a lz4.a 2>/dev/null || echo "Note: Could not locate lz4.a, linking will try dynamic -llz4"

# Build the main LZ4 decompression ELF
LZ4DecompressionPS5.elf: LZ4DecompressionPS5.o lz4.a
	$(CC) $(CFLAGS) -o $@ $< lz4.a -lc
	$(STRIP) $@

# Compile LZ4 decompression source
LZ4DecompressionPS5.o: LZ4DecompressionPS5.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f *.o *.elf *.a
	rm -rf lz4_src

test: LZ4DecompressionPS5.elf
	$(PS5_DEPLOY) -h $(PS5_HOST) -p $(PS5_PORT) $^

.PHONY: all clean test
