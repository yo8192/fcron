#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>             /* setjmp.h is needed by cmocka.h */
#include <cmocka.h>

#include "../fcron.h"
#include "../select.h"

static void
test_select_add_read_tracks_fd_max(void **state)
{
    select_instance si;

    select_init(&si);
    select_add_read(&si, 3);
    select_add_read(&si, 7);
    assert_int_equal(si.__fd_max, 7);
    assert_true(FD_ISSET(3, &si.__readfds_master));
    assert_true(FD_ISSET(7, &si.__readfds_master));
}

int
main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_select_add_read_tracks_fd_max),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
