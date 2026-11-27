/* SPDX-License-Identifier: MIT */
#include <stdio.h>

#include "test.h"

int test_aes(void);
int test_gcm(void);
int test_vectors(void);

int main(void)
{
    int failures = 0;
    RUN_TEST(test_aes);
    RUN_TEST(test_gcm);
    RUN_TEST(test_vectors);
    (void)printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
