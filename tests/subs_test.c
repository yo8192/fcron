#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>             /* setjmp.h is needed by cmocka.h */
#include <cmocka.h>

#include "../fcron.h"
#include "../subs.h"

static void
test_remove_blanks_trailing_spaces(void **state)
{
    char buf[] = "hello   ";

    assert_int_equal(remove_blanks(buf), 5);
    assert_string_equal(buf, "hello");
}

static void
test_remove_blanks_no_trailing_blanks(void **state)
{
    char buf[] = "hello";

    assert_int_equal(remove_blanks(buf), 5);
    assert_string_equal(buf, "hello");
}

int
main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_remove_blanks_trailing_spaces),
        cmocka_unit_test(test_remove_blanks_no_trailing_blanks),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
