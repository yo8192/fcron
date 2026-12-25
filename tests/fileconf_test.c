#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>             /* setjmp.h is needed by cmocka.h */
#include <cmocka.h>

#include "../fcrontab.h"
#include "../mem.h"
#include "../fileconf.h"
#include "../fileconf_priv.h"

static void
test_get_string_empty_quoted(void **state)
{
    char *s = strdup2("\"\"");
    char *res = get_string(s);

    assert_non_null(res);
    assert_string_equal(res, "");
    Free_safe(res);
    Free_safe(s);
}

static void
test_get_string_quoted_text(void **state)
{
    char *s = strdup2("\"hello world\"");
    char *res = get_string(s);

    assert_non_null(res);
    assert_string_equal(res, "hello world");
    Free_safe(res);
    Free_safe(s);
}

static void
test_get_string_unquoted_trailing_blanks(void **state)
{
    char *s = strdup2("hello world   \t ");
    char *res = get_string(s);

    assert_non_null(res);
    assert_string_equal(res, "hello world");
    Free_safe(res);
    Free_safe(s);
}

static void
test_get_string_quoted_trailing_blanks(void **state)
{
    char *s = strdup2("\"hello world\"   \t ");
    char *res = get_string(s);

    assert_non_null(res);
    assert_string_equal(res, "hello world");
    Free_safe(res);
    Free_safe(s);
}

static void
test_get_string_single_quoted_trailing_blanks(void **state)
{
    char *s = strdup2("'hello world'   ");
    char *res = get_string(s);

    assert_non_null(res);
    assert_string_equal(res, "hello world");
    Free_safe(res);
    Free_safe(s);
}

static void
test_get_string_mismatched_double_quote(void **state)
{
    char *s = strdup2("\"hello world");
    char *res = NULL;

    need_correction = 0;
    res = get_string(s);
    assert_null(res);
    assert_int_equal(need_correction, 1);
    Free_safe(s);
}

static void
test_get_string_mismatched_quote_types(void **state)
{
    char *s = strdup2("\"hello world'");
    char *res = NULL;

    need_correction = 0;
    res = get_string(s);
    assert_null(res);
    assert_int_equal(need_correction, 1);
    Free_safe(s);
}

static void
test_read_word_short(void **state)
{
    char input[] = "PATH=/bin";
    char word_buf[16];
    char *end = NULL;

    memset(word_buf, 'Z', sizeof(word_buf));
    end = read_word(input, word_buf, sizeof(word_buf));
    assert_string_equal(word_buf, "PATH");
    assert_ptr_equal(end, input + 4);
}

static void
test_read_word_exact_max_len(void **state)
{
    char input[] = "0123456=rest";
    char word_buf[8];
    char *end = NULL;

    memset(word_buf, 'Z', sizeof(word_buf));
    end = read_word(input, word_buf, sizeof(word_buf));
    assert_string_equal(word_buf, "0123456");
    assert_ptr_equal(end, input + 7);
}

static void
test_get_num_valid_integer(void **state)
{
    char input[] = "12 ";
    int num = 0;
    char *end = get_num(input, &num, 59, 0, NULL);

    assert_ptr_equal(end, input + 2);
    assert_int_equal(num, 12);
}

static void
test_get_num_exceeds_max(void **state)
{
    char input[] = "60 ";
    int num = 0;

    need_correction = 0;
    assert_null(get_num(input, &num, 59, 0, NULL));
    assert_int_equal(need_correction, 1);
}

static void
test_get_num_valid_decimal(void **state)
{
    char input[] = "2.5 ";
    int num = 0;
    char *end = get_num(input, &num, 255, 1, NULL);

    assert_ptr_equal(end, input + 3);
    assert_int_equal(num, 25);
}

static void
test_get_num_decimal_scaled_integer(void **state)
{
    char input[] = "2 ";
    int num = 0;
    char *end = get_num(input, &num, 255, 1, NULL);

    assert_ptr_equal(end, input + 1);
    assert_int_equal(num, 20);
}

static void
test_get_num_decimal_rounds_down(void **state)
{
    char input[] = "1.24 ";
    int num = 0;
    char *end = get_num(input, &num, 255, 1, NULL);

    assert_ptr_equal(end, input + 4);
    assert_int_equal(num, 12);
}

static void
test_get_num_decimal_rounds_up(void **state)
{
    char input[] = "1.25 ";
    int num = 0;
    char *end = get_num(input, &num, 255, 1, NULL);

    assert_ptr_equal(end, input + 4);
    assert_int_equal(num, 13);
}

static void
test_get_num_multiple_dots(void **state)
{
    char input[] = "1.2.3 ";
    int num = 0;

    assert_null(get_num(input, &num, 255, 1, NULL));
}

static void
test_get_num_alpha_without_names(void **state)
{
    char input[] = "jan ";
    int num = 0;

    need_correction = 0;
    assert_null(get_num(input, &num, 12, 0, NULL));
    assert_int_equal(need_correction, 1);
}

static void
test_get_num_dow_name_mixed_case(void **state)
{
    char input[] = "WeD ";
    int num = 0;
    char *end = get_num(input, &num, 7, 0, dows_ary);

    assert_ptr_equal(end, input + 3);
    assert_int_equal(num, 3);
}

static void
test_get_num_unknown_name(void **state)
{
    char input[] = "xyz ";
    int num = 0;

    need_correction = 0;
    assert_null(get_num(input, &num, 12, 0, mons_ary));
    assert_int_equal(need_correction, 1);
}

static void
test_read_arys_numeric_january(void **state)
{
    cf_t cf;
    char *input = strdup2("* * 1 1 * true");

    memset(&cf, 0, sizeof(cf));
    read_arys(input, &cf);
    assert_non_null(cf.cf_line_base);
    assert_true(bit_test(cf.cf_line_base->cl_mons, 0));
    free_line(cf.cf_line_base);
    Free_safe(input);
}

static void
test_read_arys_runfreq_and_remain(void **state)
{
    cf_t cf;
    char *input = strdup2("&5 * * * * * true");

    memset(&cf, 0, sizeof(cf));
    read_arys(input, &cf);
    assert_non_null(cf.cf_line_base);
    assert_int_equal(cf.cf_line_base->cl_runfreq, 5);
    assert_int_equal(cf.cf_line_base->cl_remain, 5);
    free_line(cf.cf_line_base);
    Free_safe(input);
}

static void
test_read_arys_option_runfreq_and_remain(void **state)
{
    cf_t cf;
    char *input = strdup2("&runfreq(4) * * * * * true");

    memset(&cf, 0, sizeof(cf));
    read_arys(input, &cf);
    assert_non_null(cf.cf_line_base);
    assert_int_equal(cf.cf_line_base->cl_runfreq, 4);
    assert_int_equal(cf.cf_line_base->cl_remain, 4);
    free_line(cf.cf_line_base);
    Free_safe(input);
}

static void
test_read_arys_rejects_runfreq_one(void **state)
{
    cf_t cf;
    char *input = strdup2("&1 * * * * * true");

    memset(&cf, 0, sizeof(cf));
    read_arys(input, &cf);
    assert_null(cf.cf_line_base);
    Free_safe(input);
}

int
main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_get_string_empty_quoted),
        cmocka_unit_test(test_get_string_quoted_text),
        cmocka_unit_test(test_get_string_unquoted_trailing_blanks),
        cmocka_unit_test(test_get_string_quoted_trailing_blanks),
        cmocka_unit_test(test_get_string_single_quoted_trailing_blanks),
        cmocka_unit_test(test_get_string_mismatched_double_quote),
        cmocka_unit_test(test_get_string_mismatched_quote_types),
        cmocka_unit_test(test_read_word_short),
        cmocka_unit_test(test_read_word_exact_max_len),
        cmocka_unit_test(test_get_num_valid_integer),
        cmocka_unit_test(test_get_num_exceeds_max),
        cmocka_unit_test(test_get_num_valid_decimal),
        cmocka_unit_test(test_get_num_decimal_scaled_integer),
        cmocka_unit_test(test_get_num_decimal_rounds_down),
        cmocka_unit_test(test_get_num_decimal_rounds_up),
        cmocka_unit_test(test_get_num_multiple_dots),
        cmocka_unit_test(test_get_num_alpha_without_names),
        cmocka_unit_test(test_get_num_dow_name_mixed_case),
        cmocka_unit_test(test_get_num_unknown_name),
        cmocka_unit_test(test_read_arys_numeric_january),
        cmocka_unit_test(test_read_arys_runfreq_and_remain),
        cmocka_unit_test(test_read_arys_option_runfreq_and_remain),
        cmocka_unit_test(test_read_arys_rejects_runfreq_one),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
