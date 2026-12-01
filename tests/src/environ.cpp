/************************************************************************
 *
 * environ.cpp - definitions of testsuite helpers
 *
 * $Id$
 *
 ************************************************************************
 *
 * Licensed to the Apache Software  Foundation (ASF) under one or more
 * contributor  license agreements.  See  the NOTICE  file distributed
 * with  this  work  for  additional information  regarding  copyright
 * ownership.   The ASF  licenses this  file to  you under  the Apache
 * License, Version  2.0 (the  "License"); you may  not use  this file
 * except in  compliance with the License.   You may obtain  a copy of
 * the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the  License is distributed on an  "AS IS" BASIS,
 * WITHOUT  WARRANTIES OR CONDITIONS  OF ANY  KIND, either  express or
 * implied.   See  the License  for  the  specific language  governing
 * permissions and limitations under the License.
 *
 * Copyright 2001-2006 Rogue Wave Software.
 * 
 **************************************************************************/

#ifndef _POSIX_C_SOURCE
#  define _POSIX_C_SOURCE 200809L   // for setenv, unsetenv, strdup
#endif

#include <rw_environ.h>

#include <stdlib.h>   // for free, getenv, setenv, unsetenv
#include <string.h>   // for strchr, strdup


int
rw_setenv (const char* str, int sep /* = -1 */)
{
    if (!str) {
        str = getenv ("RW_PUTENV");
        if (!str || !*str)
            return 0;
        sep = (unsigned char)*str++;
    }

    if (!*str)
        return 0;

    if (sep < 0 || int (_RWSTD_UCHAR_MAX) < sep)
        sep = 0;

    // The input may itself be an environment value replaced by this batch.
    char* const buf = strdup (str);
    if (!buf)
        return -1;

    int nset = 0;
    int ret  = 0;

    for (char *entry = buf; entry && *entry; ++nset) {
        char *next = sep ? strchr (entry, sep) : 0;
        if (next)
            *next++ = '\0';

        char* const equals = strchr (entry, '=');
        if (equals) {
            *equals = '\0';
            ret = setenv (entry, equals + 1, 1);
        }
        else if (*entry)
            ret = unsetenv (entry);

        entry = next;
    }

    free (buf);

    return nset == 1 ? ret : nset;
}
