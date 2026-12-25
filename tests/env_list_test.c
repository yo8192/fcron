#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>             /* setjmp.h is needed by cmocka.h */
#include <cmocka.h>

#include "../fcron.h"
#include "../env_list.h"

static void
test_env_list_putenv_and_getenv(void **state)
{
    env_list_t *list = env_list_init();

    assert_non_null(list);
    assert_non_null(env_list_putenv(list, "FOO=bar", 1));
    assert_string_equal(env_list_getenv(list, "FOO"), "bar");
    list = env_list_destroy(list);
    assert_null(list);
}

static void
test_env_list_putenv_empty_value(void **state)
{
    env_list_t *list = env_list_init();

    assert_non_null(list);
    assert_non_null(env_list_putenv(list, "EMPTY=", 1));
    assert_non_null(env_list_getenv(list, "EMPTY"));
    assert_string_equal(env_list_getenv(list, "EMPTY"), "");
    list = env_list_destroy(list);
    assert_null(list);
}

static void
test_env_list_putenv_multiple_vars(void **state)
{
    env_list_t *list = env_list_init();

    assert_non_null(list);
    assert_non_null(env_list_putenv(list, "VAR1=one", 1));
    assert_non_null(env_list_putenv(list, "VAR2=two", 1));
    assert_non_null(env_list_putenv(list, "VAR3=three", 1));
    assert_string_equal(env_list_getenv(list, "VAR1"), "one");
    assert_string_equal(env_list_getenv(list, "VAR2"), "two");
    assert_string_equal(env_list_getenv(list, "VAR3"), "three");
    list = env_list_destroy(list);
    assert_null(list);
}

static void
test_env_list_putenv_overwrite_true(void **state)
{
    env_list_t *list = env_list_init();

    assert_non_null(list);
    assert_non_null(env_list_putenv(list, "FOO=bar", 1));
    assert_non_null(env_list_putenv(list, "OTHER=keep", 1));
    assert_non_null(env_list_putenv(list, "FOO=updated", 1));
    assert_string_equal(env_list_getenv(list, "FOO"), "updated");
    assert_string_equal(env_list_getenv(list, "OTHER"), "keep");
    list = env_list_destroy(list);
    assert_null(list);
}

static void
test_env_list_putenv_overwrite_false(void **state)
{
    env_list_t *list = env_list_init();

    assert_non_null(list);
    assert_non_null(env_list_putenv(list, "FOO=bar", 1));
    assert_non_null(env_list_putenv(list, "OTHER=keep", 1));
    assert_non_null(env_list_putenv(list, "FOO=ignored", 0));
    assert_string_equal(env_list_getenv(list, "FOO"), "bar");
    assert_string_equal(env_list_getenv(list, "OTHER"), "keep");
    list = env_list_destroy(list);
    assert_null(list);
}

static void
test_env_list_setenv_and_getenv(void **state)
{
    env_list_t *list = env_list_init();

    assert_non_null(list);
    assert_non_null(env_list_setenv(list, "BAZ", "qux", 1));
    assert_string_equal(env_list_getenv(list, "BAZ"), "qux");
    list = env_list_destroy(list);
    assert_null(list);
}

static void
test_env_list_setenv_multiple_vars(void **state)
{
    env_list_t *list = env_list_init();

    assert_non_null(list);
    assert_non_null(env_list_setenv(list, "K1", "v1", 1));
    assert_non_null(env_list_setenv(list, "K2", "v2", 1));
    assert_non_null(env_list_setenv(list, "K3", "v3", 1));
    assert_string_equal(env_list_getenv(list, "K1"), "v1");
    assert_string_equal(env_list_getenv(list, "K2"), "v2");
    assert_string_equal(env_list_getenv(list, "K3"), "v3");
    list = env_list_destroy(list);
    assert_null(list);
}

static void
test_env_list_setenv_overwrite_true(void **state)
{
    env_list_t *list = env_list_init();

    assert_non_null(list);
    assert_non_null(env_list_setenv(list, "BAZ", "qux", 1));
    assert_non_null(env_list_setenv(list, "OTHER", "keep", 1));
    assert_non_null(env_list_setenv(list, "BAZ", "updated", 1));
    assert_string_equal(env_list_getenv(list, "BAZ"), "updated");
    assert_string_equal(env_list_getenv(list, "OTHER"), "keep");
    list = env_list_destroy(list);
    assert_null(list);
}

static void
test_env_list_setenv_overwrite_false(void **state)
{
    env_list_t *list = env_list_init();

    assert_non_null(list);
    assert_non_null(env_list_setenv(list, "BAZ", "qux", 1));
    assert_non_null(env_list_setenv(list, "OTHER", "keep", 1));
    assert_non_null(env_list_setenv(list, "BAZ", "ignored", 0));
    assert_string_equal(env_list_getenv(list, "BAZ"), "qux");
    assert_string_equal(env_list_getenv(list, "OTHER"), "keep");
    list = env_list_destroy(list);
    assert_null(list);
}

int
main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_env_list_putenv_and_getenv),
        cmocka_unit_test(test_env_list_putenv_empty_value),
        cmocka_unit_test(test_env_list_putenv_multiple_vars),
        cmocka_unit_test(test_env_list_putenv_overwrite_true),
        cmocka_unit_test(test_env_list_putenv_overwrite_false),
        cmocka_unit_test(test_env_list_setenv_and_getenv),
        cmocka_unit_test(test_env_list_setenv_multiple_vars),
        cmocka_unit_test(test_env_list_setenv_overwrite_true),
        cmocka_unit_test(test_env_list_setenv_overwrite_false),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
