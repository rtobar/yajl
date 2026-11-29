/* Finishing a stream must reject a string which started after a complete
 * top-level value but never reached its closing quote. */

#include <yajl/yajl_parse.h>
#include <stdio.h>
#include <string.h>

struct test_case {
    const char *json;
    unsigned int flags;
    yajl_status expected;
};

static const struct test_case cases[] = {
    { "[1] \"", 0, yajl_status_error },
    { "[1] \"ab", 0, yajl_status_error },
    { "1 \"", 0, yajl_status_error },
    { "{\"a\":1} \"", 0, yajl_status_error },
    { "\"first\" \"second", 0, yajl_status_error },
    { "[1] \"ab\\\"cd", 0, yajl_status_error },
    { "[1] \"\\u0061", 0, yajl_status_error },
    { "[1] \"\xe2\x82\xac", 0, yajl_status_error },
    { "[1] \"", yajl_allow_multiple_values, yajl_status_error },
    { "[1] \"ab", yajl_allow_multiple_values, yajl_status_error },
    { "1 \"", yajl_allow_multiple_values, yajl_status_error },
    { "{\"a\":1} \"", yajl_allow_multiple_values, yajl_status_error },
    { "\"first\" \"second", yajl_allow_multiple_values, yajl_status_error },
    { "[1] \"ab\\\"cd", yajl_allow_multiple_values, yajl_status_error },
    { "[1] \"\\u0061", yajl_allow_multiple_values, yajl_status_error },
    { "[1] \"\xe2\x82\xac", yajl_allow_multiple_values, yajl_status_error },
    { "[1] \"ab", yajl_allow_trailing_garbage, yajl_status_ok },
    { "[1] \"ab", yajl_allow_partial_values, yajl_status_ok },
    { "[1] \"ab", yajl_allow_multiple_values | yajl_allow_partial_values,
      yajl_status_ok },
    { "[1] \"ab", yajl_allow_multiple_values | yajl_allow_trailing_garbage,
      yajl_status_error },
    { "[1]", 0, yajl_status_ok },
    { "[1] \r\n\t", 0, yajl_status_ok },
    { "[1] \r\n\t", yajl_allow_multiple_values, yajl_status_ok },
    { "[1] \"ab\"", 0, yajl_status_error },
    { "[1] \"ab\"", yajl_allow_multiple_values, yajl_status_ok },
    { "[1] \"ab\"", yajl_allow_trailing_garbage, yajl_status_ok },
    { "[1] /* done */", yajl_allow_comments, yajl_status_ok },
    { "[1] // done", yajl_allow_comments, yajl_status_ok },
    { "[1] // done", yajl_allow_comments | yajl_allow_multiple_values,
      yajl_status_ok },
    { "[1] /* done */ \"ab", yajl_allow_comments, yajl_status_error },
    { "[1] /* done */ \"ab", yajl_allow_comments | yajl_allow_multiple_values,
      yajl_status_error },
    { "\"ab", 0, yajl_status_error },
    { "[1, \"ab", 0, yajl_status_error },
    { "[1, \"ab", yajl_allow_trailing_garbage, yajl_status_error }
};

static yajl_status parse(const struct test_case *test, size_t chunk_size,
                         int enable_trailing_at_end)
{
    yajl_handle h = yajl_alloc(NULL, NULL, NULL);
    yajl_status status = yajl_status_ok;
    size_t pos, len = strlen(test->json);

    yajl_config(h, yajl_allow_comments, !!(test->flags & yajl_allow_comments));
    yajl_config(h, yajl_allow_multiple_values,
                !!(test->flags & yajl_allow_multiple_values));
    yajl_config(h, yajl_allow_partial_values,
                !!(test->flags & yajl_allow_partial_values));
    yajl_config(h, yajl_allow_trailing_garbage,
                !!(test->flags & yajl_allow_trailing_garbage));
    for (pos = 0; pos < len && status == yajl_status_ok; pos += chunk_size) {
        size_t size = len - pos;
        if (size > chunk_size) size = chunk_size;
        status = yajl_parse(h, (const unsigned char *) test->json + pos, size);
        if (status == yajl_status_ok) {
            status = yajl_parse(h, (const unsigned char *) "", 0);
        }
    }
    if (enable_trailing_at_end) yajl_config(h, yajl_allow_trailing_garbage, 1);
    if (status == yajl_status_ok) status = yajl_complete_parse(h);
    yajl_free(h);
    return status;
}

int main(void)
{
    size_t i, chunk_size;
    int failures = 0;
    const struct test_case changed_option = { "[1] \"ab", 0, yajl_status_ok };

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        for (chunk_size = 1; chunk_size <= strlen(cases[i].json) + 1;
             chunk_size++) {
            yajl_status got = parse(&cases[i], chunk_size, 0);
            if (got != cases[i].expected) {
                if (failures < 10) {
                    printf("case %lu, chunk %lu: expected %d, got %d\n",
                           (unsigned long) i, (unsigned long) chunk_size,
                           cases[i].expected, got);
                }
                failures++;
            }
        }
    }
    /* Parser options may also be changed between parse() and finish(). */
    if (parse(&changed_option, 3, 1) != yajl_status_ok) {
        printf("enabling trailing garbage at finish was ignored\n");
        failures++;
    }
    if (failures) printf("%d incorrect final statuses\n", failures);
    return failures ? 1 : 0;
}
