#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>             /* setjmp.h is needed by cmocka.h */
#include <cmocka.h>

#include "../fcrondyn.h"
#include "../fcrondyn_priv.h"
#include "../mem.h"

static void
test_parse_cmd_unknown(void **state)
{
    char *input = strdup2("unknowncmd");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), CMD_NOT_FOUND);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_quit(void **state)
{
    char *input = strdup2("quit");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), QUIT_CMD);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_quit_alias(void **state)
{
    char *input = strdup2("q");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), QUIT_CMD);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_help(void **state)
{
    char *input = strdup2("help");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), HELP_CMD);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_help_alias(void **state)
{
    char *input = strdup2("h");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), HELP_CMD);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_leading_and_trailing_blanks(void **state)
{
    char *input = strdup2("  \t detail   42  \t ");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 2);
    assert_int_equal(cmd[0], CMD_DETAILS);
    assert_int_equal(cmd[1], 42);

    Free_safe(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_ls_default_root(void **state)
{
    char *input = strdup2("ls");
    long int *cmd = NULL;
    int cmd_len = 0;

    rootuid = 0;
    user_uid = 0;
    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 2);
    assert_int_equal(cmd[0], CMD_LIST_JOBS);
    assert_int_equal(cmd[1], ALL);

    Free_safe(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_ls_default_non_root(void **state)
{
    char *input = strdup2("ls");
    long int *cmd = NULL;
    int cmd_len = 0;

    rootuid = 0;
    user_uid = 1000;
    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 2);
    assert_int_equal(cmd[0], CMD_LIST_JOBS);
    assert_int_equal(cmd[1], 1000);

    Free_safe(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_ls_lavgq(void **state)
{
    char *input = strdup2("ls_lavgq");
    long int *cmd = NULL;
    int cmd_len = 0;

    rootuid = 0;
    user_uid = 0;
    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 2);
    assert_int_equal(cmd[0], CMD_LIST_LAVGQ);
    assert_int_equal(cmd[1], ALL);

    Free_safe(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_ls_serialq(void **state)
{
    char *input = strdup2("ls_serialq");
    long int *cmd = NULL;
    int cmd_len = 0;

    rootuid = 0;
    user_uid = 0;
    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 2);
    assert_int_equal(cmd[0], CMD_LIST_SERIALQ);
    assert_int_equal(cmd[1], ALL);

    Free_safe(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_ls_exeq(void **state)
{
    char *input = strdup2("ls_exeq");
    long int *cmd = NULL;
    int cmd_len = 0;

    rootuid = 0;
    user_uid = 0;
    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 2);
    assert_int_equal(cmd[0], CMD_LIST_EXEQ);
    assert_int_equal(cmd[1], ALL);

    Free_safe(cmd);
    Free_safe(input);
}

#ifdef SYSFCRONTAB
static void
test_parse_cmd_ls_sysfcrontab(void **state)
{
    char *input = strdup2("ls " SYSFCRONTAB);
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 2);
    assert_int_equal(cmd[0], CMD_LIST_JOBS);
    assert_int_equal(cmd[1], SYSFCRONTAB_UID);

    Free_safe(cmd);
    Free_safe(input);
}
#endif

static void
test_parse_cmd_ls_invalid_user(void **state)
{
    char *input = strdup2("ls fcron_no_such_user_xyz");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), INVALID_ARG);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_detail(void **state)
{
    char *input = strdup2("detail 42");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 2);
    assert_int_equal(cmd[0], CMD_DETAILS);
    assert_int_equal(cmd[1], 42);

    Free_safe(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_detail_missing_arg(void **state)
{
    char *input = strdup2("detail");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), INVALID_ARG);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_detail_invalid_jobid(void **state)
{
    char *input = strdup2("detail -5");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), INVALID_ARG);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_detail_non_numeric_jobid(void **state)
{
    char *input = strdup2("detail 42abc");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), INVALID_ARG);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_runnow(void **state)
{
    char *input = strdup2("runnow 7");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 2);
    assert_int_equal(cmd[0], CMD_RUNNOW);
    assert_int_equal(cmd[1], 7);

    Free_safe(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_run(void **state)
{
    char *input = strdup2("run 9");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 2);
    assert_int_equal(cmd[0], CMD_RUN);
    assert_int_equal(cmd[1], 9);

    Free_safe(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_renice_positive(void **state)
{
    char *input = strdup2("renice 10 42");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 3);
    assert_int_equal(cmd[0], CMD_RENICE);
    assert_int_equal(cmd[1], 10);
    assert_int_equal(cmd[2], 42);

    Free_safe(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_renice_out_of_range(void **state)
{
    char *input = strdup2("renice 25 42");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), INVALID_ARG);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_renice_negative_non_root(void **state)
{
    char *input = strdup2("renice -5 42");
    long int *cmd = NULL;
    int cmd_len = 0;

    /* Ensure getuid() != rootuid so negative nice is rejected */
    rootuid = (getuid() == 0) ? 1 : 0;
    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), INVALID_ARG);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_kill_named_signal(void **state)
{
    char *input = strdup2("kill TERM 42");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 3);
    assert_int_equal(cmd[0], CMD_SEND_SIGNAL);
    assert_int_equal(cmd[1], SIGTERM);
    assert_int_equal(cmd[2], 42);

    Free_safe(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_kill_numeric_signal(void **state)
{
    char *input = strdup2("kill 9 42");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 3);
    assert_int_equal(cmd[0], CMD_SEND_SIGNAL);
    assert_int_equal(cmd[1], 9);
    assert_int_equal(cmd[2], 42);

    Free_safe(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_kill_unknown_signal(void **state)
{
    char *input = strdup2("kill BOGUS 42");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), INVALID_ARG);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_kill_invalid_numeric_signal(void **state)
{
    char *input = strdup2("kill 0 42");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), INVALID_ARG);
    assert_null(cmd);
    Free_safe(input);
}

static void
test_parse_cmd_extra_args_ignored(void **state)
{
    char *input = strdup2("detail 42 extra_arg");
    long int *cmd = NULL;
    int cmd_len = 0;

    assert_int_equal(parse_cmd(input, &cmd, &cmd_len), OK);
    assert_non_null(cmd);
    assert_int_equal(cmd_len, 2);
    assert_int_equal(cmd[0], CMD_DETAILS);
    assert_int_equal(cmd[1], 42);

    Free_safe(cmd);
    Free_safe(input);
}

int
main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_parse_cmd_unknown),
        cmocka_unit_test(test_parse_cmd_quit),
        cmocka_unit_test(test_parse_cmd_quit_alias),
        cmocka_unit_test(test_parse_cmd_help),
        cmocka_unit_test(test_parse_cmd_help_alias),
        cmocka_unit_test(test_parse_cmd_leading_and_trailing_blanks),
        cmocka_unit_test(test_parse_cmd_ls_default_root),
        cmocka_unit_test(test_parse_cmd_ls_default_non_root),
        cmocka_unit_test(test_parse_cmd_ls_lavgq),
        cmocka_unit_test(test_parse_cmd_ls_serialq),
        cmocka_unit_test(test_parse_cmd_ls_exeq),
#ifdef SYSFCRONTAB
        cmocka_unit_test(test_parse_cmd_ls_sysfcrontab),
#endif
        cmocka_unit_test(test_parse_cmd_ls_invalid_user),
        cmocka_unit_test(test_parse_cmd_detail),
        cmocka_unit_test(test_parse_cmd_detail_missing_arg),
        cmocka_unit_test(test_parse_cmd_detail_invalid_jobid),
        cmocka_unit_test(test_parse_cmd_detail_non_numeric_jobid),
        cmocka_unit_test(test_parse_cmd_runnow),
        cmocka_unit_test(test_parse_cmd_run),
        cmocka_unit_test(test_parse_cmd_renice_positive),
        cmocka_unit_test(test_parse_cmd_renice_out_of_range),
        cmocka_unit_test(test_parse_cmd_renice_negative_non_root),
        cmocka_unit_test(test_parse_cmd_kill_named_signal),
        cmocka_unit_test(test_parse_cmd_kill_numeric_signal),
        cmocka_unit_test(test_parse_cmd_kill_unknown_signal),
        cmocka_unit_test(test_parse_cmd_kill_invalid_numeric_signal),
        cmocka_unit_test(test_parse_cmd_extra_args_ignored),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
