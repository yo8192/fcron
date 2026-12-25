#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>             /* setjmp.h is needed by cmocka.h */
#include <cmocka.h>

#include "../fcron.h"
#include "../log.h"
#include "../log_priv.h"

static char *
call_make_msg(const char *append, char *fmt, ...)
{
    va_list args;
    char *res = NULL;

    va_start(args, fmt);
    res = make_msg(append, fmt, args);
    va_end(args);
    return res;
}

static void
test_make_msg_short(void **state)
{
    char *msg = call_make_msg(NULL, "hello %s", "world");

    assert_non_null(msg);
    assert_string_equal(msg, "hello world");
    Free_safe(msg);
}

static void
test_make_msg_short_with_append(void **state)
{
    char *msg = call_make_msg("Permission denied", "open %s", "/etc/fcron");

    assert_non_null(msg);
    assert_string_equal(msg, "open /etc/fcron: Permission denied");
    Free_safe(msg);
}

int
main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_make_msg_short),
        cmocka_unit_test(test_make_msg_short_with_append),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
