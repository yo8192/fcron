#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>             /* setjmp.h is needed by cmocka.h */
#include <cmocka.h>

#include "../bitstring.h"

static void
test_bitstr_size_0_bits(void **state)
{
    assert_int_equal(bitstr_size(0), 0);
}

static void
test_bitstr_size_1_bit(void **state)
{
    assert_int_equal(bitstr_size(1), 1);
}

static void
test_bitstr_size_16_bits(void **state)
{
    assert_int_equal(bitstr_size(16), 2);
}

static void
test_bit_set_and_clear_first_bit(void **state)
{
    bitstr_t bit_decl(bits, 8) = { 0x00 };

    bit_set(bits, 0);
    assert_true(bit_test(bits, 0));
    assert_int_equal(bits[0], 0x01);
    bit_clear(bits, 0);
    assert_false(bit_test(bits, 0));
    assert_int_equal(bits[0], 0x00);
}

static void
test_bit_set_and_clear_last_bit(void **state)
{
    bitstr_t bit_decl(bits, 8) = { 0x00 };

    bit_set(bits, 7);
    assert_true(bit_test(bits, 7));
    assert_int_equal(bits[0], 0x80);
    bit_clear(bits, 7);
    assert_false(bit_test(bits, 7));
    assert_int_equal(bits[0], 0x00);
}

static void
test_bit_ffc_first_bit_clear(void **state)
{
    bitstr_t bits[1] = { 0xfe };
    int bit_val = -1;

    bit_ffc(bits, 8, &bit_val);
    assert_int_equal(bit_val, 0);
}

static void
test_bit_ffc_finds_clear_bit(void **state)
{
    bitstr_t bits[1] = { 0xfb };
    int bit_val = -1;

    bit_ffc(bits, 8, &bit_val);
    assert_int_equal(bit_val, 2);
}

static void
test_bit_ffc_last_bit_clear(void **state)
{
    bitstr_t bits[1] = { 0x7f };
    int bit_val = -1;

    bit_ffc(bits, 8, &bit_val);
    assert_int_equal(bit_val, 7);
}

static void
test_bit_ffs_first_bit_set(void **state)
{
    bitstr_t bits[1] = { 0x01 };
    int bit_val = -1;

    bit_ffs(bits, 8, &bit_val);
    assert_int_equal(bit_val, 0);
}

static void
test_bit_ffs_finds_set_bit(void **state)
{
    bitstr_t bits[1] = { 0x08 };
    int bit_val = -1;

    bit_ffs(bits, 8, &bit_val);
    assert_int_equal(bit_val, 3);
}

static void
test_bit_ffs_last_bit_set(void **state)
{
    bitstr_t bits[1] = { 0x80 };
    int bit_val = -1;

    bit_ffs(bits, 8, &bit_val);
    assert_int_equal(bit_val, 7);
}

static void
test_bit_ffc_multibyte_first_bit_of_second_byte(void **state)
{
    bitstr_t bits[2] = { 0xff, 0xfe };
    int bit_val = -1;

    bit_ffc(bits, 16, &bit_val);
    assert_int_equal(bit_val, 8);
}

static void
test_bit_ffc_multibyte_last_bit(void **state)
{
    bitstr_t bits[2] = { 0xff, 0x7f };
    int bit_val = -1;

    bit_ffc(bits, 16, &bit_val);
    assert_int_equal(bit_val, 15);
}

static void
test_bit_ffc_multibyte_third_byte(void **state)
{
    bitstr_t bits[3] = { 0xff, 0xff, 0xfb };
    int bit_val = -1;

    bit_ffc(bits, 24, &bit_val);
    assert_int_equal(bit_val, 18);
}

static void
test_bit_ffs_multibyte_first_bit_of_second_byte(void **state)
{
    bitstr_t bits[2] = { 0x00, 0x01 };
    int bit_val = -1;

    bit_ffs(bits, 16, &bit_val);
    assert_int_equal(bit_val, 8);
}

static void
test_bit_ffs_multibyte_last_bit(void **state)
{
    bitstr_t bits[2] = { 0x00, 0x80 };
    int bit_val = -1;

    bit_ffs(bits, 16, &bit_val);
    assert_int_equal(bit_val, 15);
}

static void
test_bit_ffs_multibyte_third_byte(void **state)
{
    bitstr_t bits[3] = { 0x00, 0x00, 0x08 };
    int bit_val = -1;

    bit_ffs(bits, 24, &bit_val);
    assert_int_equal(bit_val, 19);
}

static void
test_bit_nset_first_bits(void **state)
{
    bitstr_t bits[2] = { 0x00, 0x00 };

    bit_nset(bits, 0, 3);
    assert_int_equal(bits[0], 0x0f);
    assert_int_equal(bits[1], 0x00);
}

static void
test_bit_nset_last_bits(void **state)
{
    bitstr_t bits[2] = { 0x00, 0x00 };

    bit_nset(bits, 12, 15);
    assert_int_equal(bits[0], 0x00);
    assert_int_equal(bits[1], 0xf0);
}

static void
test_bit_nset_middle_of_two_bytes(void **state)
{
    bitstr_t bits[2] = { 0x00, 0x00 };

    bit_nset(bits, 5, 10);
    assert_int_equal(bits[0], 0xe0);
    assert_int_equal(bits[1], 0x07);
}

static void
test_bit_nset_across_three_bytes(void **state)
{
    bitstr_t bits[3] = { 0x00, 0x00, 0x00 };

    bit_nset(bits, 6, 17);
    assert_int_equal(bits[0], 0xc0);
    assert_int_equal(bits[1], 0xff);
    assert_int_equal(bits[2], 0x03);
}

static void
test_bit_nset_all_bits(void **state)
{
    bitstr_t bits[2] = { 0x00, 0x00 };

    bit_nset(bits, 0, 15);
    assert_int_equal(bits[0], 0xff);
    assert_int_equal(bits[1], 0xff);
}

static void
test_bit_nclear_first_bits(void **state)
{
    bitstr_t bits[2] = { 0xff, 0xff };

    bit_nclear(bits, 0, 3);
    assert_int_equal(bits[0], 0xf0);
    assert_int_equal(bits[1], 0xff);
}

static void
test_bit_nclear_last_bits(void **state)
{
    bitstr_t bits[2] = { 0xff, 0xff };

    bit_nclear(bits, 12, 15);
    assert_int_equal(bits[0], 0xff);
    assert_int_equal(bits[1], 0x0f);
}

static void
test_bit_nclear_middle_of_two_bytes(void **state)
{
    bitstr_t bits[2] = { 0xff, 0xff };

    bit_nclear(bits, 5, 10);
    assert_int_equal(bits[0], 0x1f);
    assert_int_equal(bits[1], 0xf8);
}

static void
test_bit_nclear_across_three_bytes(void **state)
{
    bitstr_t bits[3] = { 0xff, 0xff, 0xff };

    bit_nclear(bits, 6, 17);
    assert_int_equal(bits[0], 0x3f);
    assert_int_equal(bits[1], 0x00);
    assert_int_equal(bits[2], 0xfc);
}

static void
test_bit_nclear_all_bits(void **state)
{
    bitstr_t bits[2] = { 0xff, 0xff };

    bit_nclear(bits, 0, 15);
    assert_int_equal(bits[0], 0x00);
    assert_int_equal(bits[1], 0x00);
}

int
main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_bitstr_size_0_bits),
        cmocka_unit_test(test_bitstr_size_1_bit),
        cmocka_unit_test(test_bitstr_size_16_bits),
        cmocka_unit_test(test_bit_set_and_clear_first_bit),
        cmocka_unit_test(test_bit_set_and_clear_last_bit),
        cmocka_unit_test(test_bit_ffc_first_bit_clear),
        cmocka_unit_test(test_bit_ffc_finds_clear_bit),
        cmocka_unit_test(test_bit_ffc_last_bit_clear),
        cmocka_unit_test(test_bit_ffs_first_bit_set),
        cmocka_unit_test(test_bit_ffs_finds_set_bit),
        cmocka_unit_test(test_bit_ffs_last_bit_set),
        cmocka_unit_test(test_bit_ffc_multibyte_first_bit_of_second_byte),
        cmocka_unit_test(test_bit_ffc_multibyte_last_bit),
        cmocka_unit_test(test_bit_ffc_multibyte_third_byte),
        cmocka_unit_test(test_bit_ffs_multibyte_first_bit_of_second_byte),
        cmocka_unit_test(test_bit_ffs_multibyte_last_bit),
        cmocka_unit_test(test_bit_ffs_multibyte_third_byte),
        cmocka_unit_test(test_bit_nset_first_bits),
        cmocka_unit_test(test_bit_nset_last_bits),
        cmocka_unit_test(test_bit_nset_middle_of_two_bytes),
        cmocka_unit_test(test_bit_nset_across_three_bytes),
        cmocka_unit_test(test_bit_nset_all_bits),
        cmocka_unit_test(test_bit_nclear_first_bits),
        cmocka_unit_test(test_bit_nclear_last_bits),
        cmocka_unit_test(test_bit_nclear_middle_of_two_bytes),
        cmocka_unit_test(test_bit_nclear_across_three_bytes),
        cmocka_unit_test(test_bit_nclear_all_bits),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
