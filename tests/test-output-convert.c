#include <glib.h>
#include <string.h>

#include "output_core.h"

static OutputCoreFormat fmt16(int rate, int channels)
{
	OutputCoreFormat f;

	memset(&f, 0, sizeof(f));
	f.platform_tag = 0;
	f.frequency = rate;
	f.channels = channels;
	f.bps = rate * channels * 2;
	f.kind = OUTPUT_SAMPLE_S16;
	f.native_endian = TRUE;

	return f;
}

static void test_bytes_per_second(void)
{
	g_assert_cmpint(output_core_bytes_per_second(OUTPUT_SAMPLE_S16,
						     44100, 2), ==, 176400);
	g_assert_cmpint(output_core_bytes_per_second(OUTPUT_SAMPLE_U8,
						     8000, 1), ==, 8000);
}

static void test_byte_conversion(void)
{
	guint16 data16[2] = {0x0102, 0x0304};
	guint8 data8[2] = {0x00, 0x80};
	guint8 swapped[4];

	output_core_bswap16(data16, sizeof(data16));
	g_assert_cmphex(data16[0], ==, 0x0201);
	g_assert_cmphex(data16[1], ==, 0x0403);

	output_core_swap_sign(data8, sizeof(data8), 8);
	g_assert_cmphex(data8[0], ==, 0x80);
	g_assert_cmphex(data8[1], ==, 0x00);

	output_core_copy_convert(swapped, data16, 2, TRUE, TRUE, 16);
	g_assert_cmphex(swapped[0], ==, 0x01);
	g_assert_cmphex(swapped[1], ==, 0x02);
}

static void test_core_convert(void)
{
	OutputCoreFormat s8 = fmt16(44100, 2);
	OutputCoreFormat u8 = fmt16(44100, 2);
	OutputCoreFormat u16 = fmt16(44100, 2);
	OutputCoreFormat s16 = fmt16(44100, 2);
	OutputCoreFormat be = fmt16(44100, 2);
	guint8 samples8[2] = {0x00, 0x7f};
	guint16 samples16[2] = {0x0000, 0x7fff};
	guint16 raw[1] = {0x0102};

	s8.kind = OUTPUT_SAMPLE_S8;
	u8.kind = OUTPUT_SAMPLE_U8;
	u16.kind = OUTPUT_SAMPLE_U16;
	s16.kind = OUTPUT_SAMPLE_S16;
	be.kind = OUTPUT_SAMPLE_S16;
	be.native_endian = FALSE;

	output_core_convert(samples8, sizeof(samples8), &s8, &u8);
	g_assert_cmphex(samples8[0], ==, 0x80);
	g_assert_cmphex(samples8[1], ==, 0xff);

	output_core_convert(samples16, sizeof(samples16), &u16, &s16);
	g_assert_cmphex(samples16[0], ==, 0x8000);
	g_assert_cmphex(samples16[1], ==, 0xffff);

	output_core_convert(raw, sizeof(raw), &be, &s16);
	g_assert_cmphex(raw[0], ==, GUINT16_SWAP_LE_BE(0x0102));
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	g_test_add_func("/output-convert/bytes-per-second",
			test_bytes_per_second);
	g_test_add_func("/output-convert/byte-conversion",
			test_byte_conversion);
	g_test_add_func("/output-convert/core-convert", test_core_convert);

	return g_test_run();
}
