/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/* A stand-in for libg722, used when the library is not in the workspace.
 *
 * It is a small stateful DPCM codec with the interface of the library in its one byte per codeword
 * mode: a codeword of rate / 8000 bits for each pair of samples, and a predictor that carries
 * from one call to the next. It is not G.722 and does not give G.722 audio. It lets the codec
 * tests run the frame handling, the packers, consecutive frames and lost frames of the codec,
 * which do not depend on the coding itself.
 */

#include <stdlib.h>
#include "g722_compat.h"

struct fake_ctx {
	int bits;
	int pred;
};

/**
 * @brief Allocate a context for a bit rate.
 *
 * @param[in]	rate	Bit rate: 48000, 56000 or 64000.
 *
 * @return	Context, or NULL on failure or an unsupported bit rate.
 */
static struct fake_ctx *fake_new(int rate)
{
	struct fake_ctx *ctx;

	if (rate != 48000 && rate != 56000 && rate != 64000) {
		return NULL;
	}

	ctx = calloc(1, sizeof(*ctx));

	if (ctx != NULL) {
		ctx->bits = rate / 8000;
	}

	return ctx;
}

/**
 * @brief Step of the predictor for a context: the range of the codeword covers the 16 bit range.
 *
 * @param[in]	ctx	Context.
 *
 * @return	Step in sample units.
 */
static int fake_shift(const struct fake_ctx *ctx)
{
	return 16 - ctx->bits;
}

G722_ENC_CTX *g722_encoder_new(int rate, int options)
{
	(void)options;

	return fake_new(rate);
}

G722_DEC_CTX *g722_decoder_new(int rate, int options)
{
	(void)options;

	return fake_new(rate);
}

int g722_encoder_destroy(G722_ENC_CTX *ctx)
{
	free(ctx);

	return 0;
}

int g722_decoder_destroy(G722_DEC_CTX *ctx)
{
	free(ctx);

	return 0;
}

int g722_encode(G722_ENC_CTX *ctx, const int16_t samples[], int num_samples, uint8_t encoded[])
{
	struct fake_ctx *c = ctx;
	int shift = fake_shift(c);
	int half = 1 << (c->bits - 1);

	for (int i = 0; i < num_samples / 2; i++) {
		int avg = (samples[2 * i] + samples[2 * i + 1]) / 2;
		int code = (avg - c->pred) >> shift;

		if (code < -half) {
			code = -half;
		} else if (code > half - 1) {
			code = half - 1;
		}

		c->pred += code * (1 << shift);
		encoded[i] = code & ((1 << c->bits) - 1);
	}

	return num_samples / 2;
}

int g722_decode(G722_DEC_CTX *ctx, const uint8_t encoded[], int encoded_size, int16_t samples[])
{
	struct fake_ctx *c = ctx;
	int shift = fake_shift(c);
	int half = 1 << (c->bits - 1);

	for (int i = 0; i < encoded_size; i++) {
		int code = encoded[i] & ((1 << c->bits) - 1);

		if (code >= half) {
			code -= 2 * half;
		}

		c->pred += code * (1 << shift);
		samples[2 * i] = c->pred;
		samples[2 * i + 1] = c->pred;
	}

	return encoded_size * 2;
}
