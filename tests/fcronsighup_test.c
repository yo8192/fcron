#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>             /* setjmp.h is needed by cmocka.h */
#include <cmocka.h>

#include "../fcronsighup.h"
#include "../fcronsighup_priv.h"
#include "../fcronconf.h"

static void
check_read_pid(const char *content, pid_t expected)
{
    /* tmpfile() unlinks on creation so the OS reclaims it even if the test crashes */
    FILE *tmp = tmpfile();
    int fd = -1;
    char fd_path[64];

    assert_non_null(tmp);
    assert_true(fputs(content, tmp) >= 0);
    assert_int_equal(fflush(tmp), 0);
    fd = fileno(tmp);
    assert_true(fd >= 0);
    assert_int_equal(lseek(fd, 0, SEEK_SET), 0);

    snprintf(fd_path, sizeof(fd_path), "/dev/fd/%d", fd);
    pidfile = fd_path;
    assert_int_equal(read_pid(), expected);
    pidfile = NULL;
    fclose(tmp);
}

static void
test_read_pid_valid(void **state)
{
    check_read_pid("12345\n", 12345);
}

static void
test_read_pid_nonexistent_file(void **state)
{
    pidfile = "/tmp/fcron_test_nonexistent_pidfile_xyz";
    assert_int_equal(read_pid(), 0);
    pidfile = NULL;
}

static void
test_read_pid_invalid_content(void **state)
{
    check_read_pid("not_a_pid\n", 0);
}

static void
test_read_pid_empty_file(void **state)
{
    check_read_pid("", 0);
}

int
main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_read_pid_valid),
        cmocka_unit_test(test_read_pid_nonexistent_file),
        cmocka_unit_test(test_read_pid_invalid_content),
        cmocka_unit_test(test_read_pid_empty_file),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
