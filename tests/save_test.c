#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>             /* setjmp.h is needed by cmocka.h */
#include <cmocka.h>

#include "../fcron.h"
#include "../save.h"
#include "../save_priv.h"

static void
test_save_str_valid(void **state)
{
    char tmp_path[] = "/tmp/fcron_test_save_XXXXXX";
    int fd = mkstemp(tmp_path);
    char write_buf[WRITE_BUF_LEN];
    int buf_used = 0;

    assert_true(fd >= 0);
    assert_int_equal(save_str(fd, S_SHELL_T, "echo ok", write_buf, &buf_used),
                     OK);
    assert_int_equal(write_buf_to_disk(fd, write_buf, &buf_used), OK);
    assert_int_equal(buf_used, 0);
    close(fd);
    unlink(tmp_path);
}

int
main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_save_str_valid),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
