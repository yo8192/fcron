#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>             /* setjmp.h is needed by cmocka.h */
#include <cmocka.h>

#include "../fcron.h"
#include "../conf.h"
#include "../conf_priv.h"
#include "../database.h"
#include "../env_list.h"
#include "../exe_list.h"
#include "../lavg_list.h"
#include "../save.h"
#include "../save_priv.h"

static void
test_read_strn_valid(void **state)
{
    int pipefd[2];
    char *str = NULL;
    char rest[16];

    assert_int_equal(pipe(pipefd), 0);
    /* Write more bytes than requested to confirm read_strn() only consumes size bytes */
    assert_int_equal(write(pipefd[1], "abcdefghij", 10), 10);
    assert_int_equal(read_strn(pipefd[0], &str, 4), OK);
    assert_non_null(str);
    assert_string_equal(str, "abcd");
    memset(rest, 0, sizeof(rest));
    assert_int_equal(read(pipefd[0], rest, 6), 6);
    assert_string_equal(rest, "efghij");
    Free_safe(str);
    close(pipefd[0]);
    close(pipefd[1]);
}

static void
test_read_strn_zero_size(void **state)
{
    int pipefd[2];
    char *str = NULL;
    char rest[16];

    assert_int_equal(pipe(pipefd), 0);
    assert_int_equal(write(pipefd[1], "abcd", 4), 4);
    assert_int_equal(read_strn(pipefd[0], &str, 0), OK);
    assert_non_null(str);
    assert_string_equal(str, "");
    memset(rest, 0, sizeof(rest));
    assert_int_equal(read(pipefd[0], rest, 4), 4);
    assert_string_equal(rest, "abcd");
    Free_safe(str);
    close(pipefd[0]);
    close(pipefd[1]);
}

static void
test_read_file_valid(void **state)
{
    /* tmpfile() unlinks on creation so the OS reclaims it even if the test crashes */
    FILE *tmp = tmpfile();
    int fd = -1;
    char fd_path[64];
    char write_buf[WRITE_BUF_LEN];
    int buf_used = 0;
    cf_t cf;

    assert_non_null(tmp);
    fd = fileno(tmp);
    assert_true(fd >= 0);

    rootuid = geteuid();
    assert_int_equal(save_lint(fd, S_HEADER_T, S_FILEVERSION,
                               write_buf, &buf_used), OK);
    assert_int_equal(save_str(fd, S_USER_T, "testuser", write_buf, &buf_used),
                     OK);
    assert_int_equal(save_lint(fd, S_TIMEDATE_T, 0, write_buf, &buf_used), OK);
    assert_int_equal(save_str(fd, S_SHELL_T, "echo ok", write_buf, &buf_used),
                     OK);
    assert_int_equal(save_str(fd, S_RUNAS_T, "runuser", write_buf, &buf_used),
                     OK);
    assert_int_equal(save_str(fd, S_MAILTO_T, "mailuser", write_buf, &buf_used),
                     OK);
    assert_int_equal(save_lint(fd, S_TIMEFREQ_T, 60, write_buf, &buf_used), OK);
    assert_int_equal(save_type(fd, S_ENDLINE_T, write_buf, &buf_used), OK);
    assert_int_equal(write_buf_to_disk(fd, write_buf, &buf_used), OK);
    assert_int_equal(lseek(fd, 0, SEEK_SET), 0);

    snprintf(fd_path, sizeof(fd_path), "/dev/fd/%d", fd);
    queue_base = NULL;
    memset(&cf, 0, sizeof(cf));
    assert_int_equal(read_file(fd_path, &cf, 0), OK);
    assert_non_null(cf.cf_user);
    assert_string_equal(cf.cf_user, "testuser");
    assert_non_null(cf.cf_line_base);
    assert_null(cf.cf_line_base->cl_next);
    assert_ptr_equal(cf.cf_line_base->cl_file, &cf);
    assert_non_null(cf.cf_line_base->cl_shell);
    assert_string_equal(cf.cf_line_base->cl_shell, "echo ok");
    assert_non_null(cf.cf_line_base->cl_runas);
    assert_string_equal(cf.cf_line_base->cl_runas, "runuser");
    assert_non_null(cf.cf_line_base->cl_mailto);
    assert_string_equal(cf.cf_line_base->cl_mailto, "mailuser");
    assert_int_equal(cf.cf_line_base->cl_timefreq, 60);

    job_queue_remove(cf.cf_line_base);
    free_line(cf.cf_line_base);
    env_list_destroy(cf.cf_env_list);
    Free_safe(cf.cf_user);
    fclose(tmp);
}

struct temp_dir_state {
    char dir_path[64];
    char file_path[128];
    char tmp_file_path[136];
};

static int
setup_temp_dir(void **state)
{
    struct temp_dir_state *s = calloc(1, sizeof(*s));

    if (s == NULL)
        return -1;
    strcpy(s->dir_path, "/tmp/fcron_test_conf_XXXXXX");
    if (mkdtemp(s->dir_path) == NULL) {
        free(s);
        return -1;
    }
    snprintf(s->file_path, sizeof(s->file_path), "%s/roundtrip_user",
             s->dir_path);
    snprintf(s->tmp_file_path, sizeof(s->tmp_file_path), "%s.tmp",
             s->file_path);
    *state = s;
    return 0;
}

static int
teardown_temp_dir(void **state)
{
    struct temp_dir_state *s = (struct temp_dir_state *)*state;

    if (s != NULL) {
        unlink(s->file_path);
        unlink(s->tmp_file_path);
        rmdir(s->dir_path);
        free(s);
        *state = NULL;
    }
    return 0;
}

static void
assert_optional_string_equal(const char *got, const char *expected)
{
    if (expected == NULL) {
        assert_null(got);
    }
    else {
        assert_non_null(got);
        assert_string_equal(got, expected);
    }
}

static void
assert_cl_equal(const cl_t *got, const cl_t *expected, const cf_t *expected_cf)
{
    assert_non_null(got);
    assert_ptr_equal(got->cl_file, expected_cf);
    assert_string_equal(got->cl_shell, expected->cl_shell);
    assert_string_equal(got->cl_runas, expected->cl_runas);
    assert_string_equal(got->cl_mailto, expected->cl_mailto);
    assert_optional_string_equal(got->cl_mailfrom, expected->cl_mailfrom);
    assert_optional_string_equal(got->cl_tz, expected->cl_tz);
    assert_memory_equal(got->cl_option, expected->cl_option, OPTION_SIZE);
    assert_int_equal(got->cl_nextexe, expected->cl_nextexe);
    assert_int_equal(got->cl_until, expected->cl_until);
    assert_int_equal(got->cl_nice, expected->cl_nice);
    assert_int_equal(got->cl_jitter, expected->cl_jitter);
    assert_int_equal(got->cl_runfreq, expected->cl_runfreq);
    assert_int_equal(got->cl_remain, expected->cl_remain);
    assert_memory_equal(got->cl_lavg, expected->cl_lavg, LAVG_SIZE);

    if (is_freq(expected->cl_option)) {
        assert_int_equal(got->cl_first, expected->cl_first);
        assert_int_equal(got->cl_timefreq, expected->cl_timefreq);
    }
    else {
        assert_memory_equal(got->cl_mins, expected->cl_mins, bitstr_size(60));
        assert_memory_equal(got->cl_hrs, expected->cl_hrs, bitstr_size(24));
        assert_memory_equal(got->cl_days, expected->cl_days, bitstr_size(32));
        assert_memory_equal(got->cl_mons, expected->cl_mons, bitstr_size(12));
        assert_memory_equal(got->cl_dow, expected->cl_dow, bitstr_size(8));
    }
}

static void
test_save_read_delete_file_roundtrip(void **state)
{
    struct temp_dir_state *ts = (struct temp_dir_state *)*state;
    cf_t orig_cf;
    cl_t line_freq;
    cl_t line_td;
    cl_t line_period;
    cf_t *loaded_cf = NULL;
    cl_t *cur = NULL;

    now = 1717337700;
    rootuid = geteuid();
    rootgid = getegid();
    file_base = NULL;
    queue_base = NULL;
    exe_list = exe_list_init();
    lavg_list = lavg_list_init();
    assert_non_null(exe_list);
    assert_non_null(lavg_list);

    memset(&orig_cf, 0, sizeof(orig_cf));
    orig_cf.cf_user = ts->file_path;
    orig_cf.cf_tzdiff = 2;
    orig_cf.cf_env_list = env_list_init();
    assert_non_null(orig_cf.cf_env_list);
    assert_non_null(env_list_putenv(orig_cf.cf_env_list, "FOO=bar", 1));
    assert_non_null(env_list_putenv(orig_cf.cf_env_list, "PATH=/usr/bin:/bin",
                                    1));

    /* Line 1: @-line (frequency job) with serial, mail, nolog, nice, jitter, mailfrom */
    memset(&line_freq, 0, sizeof(line_freq));
    set_default_opt(line_freq.cl_option);
    set_freq(line_freq.cl_option);
    set_serial(line_freq.cl_option);
    set_mail(line_freq.cl_option);
    set_nolog(line_freq.cl_option);
    line_freq.cl_shell = "echo freq job";
    line_freq.cl_runas = "alice";
    line_freq.cl_mailto = "alice@example.com";
    line_freq.cl_mailfrom = "cron-freq";
    line_freq.cl_first = 300;
    line_freq.cl_timefreq = 900;
    line_freq.cl_nextexe = now + 1800;
    line_freq.cl_nice = 5;
    line_freq.cl_jitter = 15;

    /* Line 2: &-line (time & date job) with lavg, until, tz, bootrun, mailzerolength, runfreq */
    memset(&line_td, 0, sizeof(line_td));
    set_default_opt(line_td.cl_option);
    set_td(line_td.cl_option);
    set_lavg(line_td.cl_option);
    set_lor(line_td.cl_option);
    set_bootrun(line_td.cl_option);
    set_mailzerolength(line_td.cl_option);
    line_td.cl_shell = "echo td job";
    line_td.cl_runas = "bob";
    line_td.cl_mailto = "bob@example.com";
    line_td.cl_tz = "Europe/London";
    line_td.cl_lavg[0] = 10;
    line_td.cl_lavg[1] = 20;
    line_td.cl_lavg[2] = 30;
    line_td.cl_until = 600;
    line_td.cl_runfreq = 3;
    line_td.cl_remain = 2;
    line_td.cl_nextexe = now + 3600;
    line_td.cl_nice = -2;
    bit_set(line_td.cl_mins, 0);
    bit_set(line_td.cl_mins, 15);
    bit_set(line_td.cl_mins, 30);
    bit_set(line_td.cl_mins, 45);
    bit_nset(line_td.cl_hrs, 8, 17);
    bit_set(line_td.cl_days, 1);
    bit_set(line_td.cl_days, 15);
    bit_nset(line_td.cl_mons, 0, 11);
    bit_nset(line_td.cl_dow, 1, 5);

    /* Line 3: %-line (periodic job) with freq_mid, notice_notrun, random, erroronlymail */
    memset(&line_period, 0, sizeof(line_period));
    set_default_opt(line_period.cl_option);
    set_td(line_period.cl_option);
    set_freq_mid(line_period.cl_option);
    set_notice_notrun(line_period.cl_option);
    set_random(line_period.cl_option);
    set_erroronlymail(line_period.cl_option);
    line_period.cl_shell = "echo period job";
    line_period.cl_runas = "carol";
    line_period.cl_mailto = "carol@example.com";
    line_period.cl_runfreq = 1;
    line_period.cl_remain = 1;
    line_period.cl_nextexe = now + 7200;
    bit_nset(line_period.cl_mins, 0, 59);
    bit_nset(line_period.cl_hrs, 21, 23);
    bit_nset(line_period.cl_hrs, 0, 5);
    bit_nset(line_period.cl_days, 1, 31);
    bit_nset(line_period.cl_mons, 0, 11);
    bit_nset(line_period.cl_dow, 0, 7);

    /* Link lines into orig_cf: line_freq -> line_td -> line_period */
    line_freq.cl_next = &line_td;
    line_td.cl_next = &line_period;
    line_period.cl_next = NULL;
    orig_cf.cf_line_base = &line_freq;

    /* Save to disk via save_file() */
    save_file(&orig_cf);

    /* Load back via read_file() */
    Alloc(loaded_cf, cf_t);
    assert_int_equal(read_file(orig_cf.cf_user, loaded_cf, 0), OK);
    loaded_cf->cf_next = file_base;
    file_base = loaded_cf;

    /* Verify cf_t fields */
    assert_non_null(loaded_cf->cf_user);
    assert_string_equal(loaded_cf->cf_user, orig_cf.cf_user);
    assert_int_equal(loaded_cf->cf_tzdiff, orig_cf.cf_tzdiff);
    assert_non_null(loaded_cf->cf_env_list);
    assert_string_equal(env_list_getenv(loaded_cf->cf_env_list, "FOO"), "bar");
    assert_string_equal(env_list_getenv(loaded_cf->cf_env_list, "PATH"),
                        "/usr/bin:/bin");

    /* Verify each cl_t line (read_file() prepends lines in reverse order) */
    cur = loaded_cf->cf_line_base;
    assert_cl_equal(cur, &line_period, loaded_cf);
    cur = cur->cl_next;
    assert_cl_equal(cur, &line_td, loaded_cf);
    cur = cur->cl_next;
    assert_cl_equal(cur, &line_freq, loaded_cf);
    assert_null(cur->cl_next);

    /* Delete the loaded file and verify queues/lists are cleaned */
    delete_file(loaded_cf->cf_user);
    assert_null(file_base);
    assert_null(queue_base);

    orig_cf.cf_env_list = env_list_destroy(orig_cf.cf_env_list);
    exe_list = exe_list_destroy(exe_list);
    lavg_list = lavg_list_destroy(lavg_list);
}

int
main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_read_strn_valid),
        cmocka_unit_test(test_read_strn_zero_size),
        cmocka_unit_test(test_read_file_valid),
        cmocka_unit_test_setup_teardown(test_save_read_delete_file_roundtrip,
                                        setup_temp_dir, teardown_temp_dir),
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}
