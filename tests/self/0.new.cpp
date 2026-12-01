/***************************************************************************
 *
 * 0.new.cpp - test exercising replacement operator new and delete
 *
 * $Id$
 *
 ***************************************************************************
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
 * Copyright 1994-2008 Rogue Wave Software, Inc.
 * 
 **************************************************************************/

#include <new>        // for bad_alloc

#include <cstddef>    // for size_t

#include <rw_allocator.h>
#include <rw_new.h>
#include <rw_driver.h>

/**************************************************************************/

void test_new_delete ()
{
    rw_info (0, __FILE__, __LINE__, 
             "exercising successful allocation and deallocation");

    {
        void *p = operator new (0);
        rw_assert (p != 0, __FILE__, __LINE__, "operator new(0) != 0");
        operator delete (p);
    }

    {
        void *p = operator new (1);
        rw_assert (p != 0, __FILE__, __LINE__, "operator new(1) != 0");
        operator delete (p);
    }

    {
        void *p = operator new (2);
        rw_assert (p != 0, __FILE__, __LINE__, "operator new(2) != 0");
        operator delete (p);
    }

    {
        void *p = operator new (1024);
        rw_assert (p != 0, __FILE__, __LINE__, "operator new(1024) != 0");
        operator delete (p);
    }
}

/**************************************************************************/

#define CATCH(code)                                     \
    try { code; fail = 1; }                             \
    catch (_RWSTD_BAD_ALLOC) { fail = 0; }              \
    catch (...) { fail = 2; }                           \
    rw_assert (!fail, __FILE__, __LINE__,               \
               "%s", 1 == fail ? "failed to throw" :    \
               "threw an unknown exception")

#define NOTHROW(code)                           \
    try { fail = 0; code; }                     \
    catch (...) { fail = 1; }                   \
    rw_assert (!fail, __FILE__, __LINE__,       \
               "unexpected exception")

void test_bad_alloc ()
{
    rw_info (0, __FILE__, __LINE__, 
             "exercising the ability of ordinary "
             "operator new to throw std::bad_alloc");

    rwt_free_store* const pst = rwt_get_free_store (0);

    int fail;

    *pst->throw_at_blocks_ [0] = pst->blocks_ [0];

    CATCH (operator new (0));
    CATCH (operator new (1));
    CATCH (operator new (2));
    CATCH (operator new (1024));

    {
        void *p = 0;
        NOTHROW (p = operator new[](0));
        operator delete[](p);
    }

    {
        void *p = 0;
        NOTHROW (p = operator new[](1));
        operator delete[](p);
    }

    {
        void *p = 0;
        NOTHROW (p = operator new[](2));
        operator delete[](p);
    }

    {
        void *p = 0;
        NOTHROW (p = operator new[](1024));
        operator delete[](p);
    }

    rw_info (0, __FILE__, __LINE__, 
             "exercising the ability of the array form "
             "of operator new to throw std::bad_alloc");

    *pst->throw_at_blocks_ [0] = std::size_t (-1);
    *pst->throw_at_blocks_ [1] = pst->blocks_ [1];

    CATCH (operator new[](0));
    CATCH (operator new[](1));
    CATCH (operator new[](2));
    CATCH (operator new[](1024));

    {
        void *p = 0;
        NOTHROW (p = operator new (0));
        rw_assert (p != 0, __FILE__, __LINE__, "operator new[](0) != 0");
        operator delete (p);
    }

    {
        void *p = 0;
        NOTHROW (p = operator new (1));
        rw_assert (p != 0, __FILE__, __LINE__, "operator new[](1) != 0");
        operator delete (p);
    }

    {
        void *p = 0;
        NOTHROW (p = operator new (32));
        rw_assert (p != 0, __FILE__, __LINE__, "operator new[](32) != 0");
        operator delete (p);
    }

    {
        void *p = 0;
        NOTHROW (p = operator new (4096));
        rw_assert (p != 0, __FILE__, __LINE__, "operator new[](4096) != 0");
        operator delete (p);
    }

    *pst->throw_at_blocks_ [1] = std::size_t (-1);
}

/**************************************************************************/

#define LEAK(code, expected_bytes, blks)                                \
    do {                                                                \
        const rwt_allocations before = rwt_allocated ();                \
                                                                        \
        code;                                                           \
                                                                        \
        const rwt_allocations after = rwt_allocated ();                 \
        const std::size_t nbytes = after.bytes - before.bytes;          \
        const std::size_t nblocks = after.blocks - before.blocks;       \
                                                                        \
        rw_assert (blks == nblocks && expected_bytes == nbytes,         \
                   __FILE__, __LINE__,                                  \
                   "failed to detect a leak of %d bytes in "            \
                   "%d blocks: got %zu bytes in %zu blocks",            \
                   expected_bytes, blks, nbytes, nblocks);              \
    } while (0)


void test_leaks ()
{
    rw_info (0, __FILE__, __LINE__, 
             "exercising the ability to detect memory leaks");

    {
        void *p = 0;
        LEAK (p = operator new (0), 0, 1);
        operator delete (p);
    }

    {
        void *p = 0;
        LEAK (p = operator new (1), 1, 1);
        operator delete (p);
    }

    {
        void *p = 0;
        LEAK (p = operator new (1234), 1234, 1);
        operator delete (p);
    }

    {
        void *p0 = 0;
        void *p1 = 0;
        LEAK (p0 = operator new (32);
              p1 = operator new (64), 96, 2);
        operator delete (p0);
        operator delete (p1);
    }

    {
        void *p = 0;
        LEAK (p = operator new[] (12345), 12345, 1);
        operator delete[] (p);
    }
}

/**************************************************************************/

void test_stress ()
{
    rw_info (0, __FILE__, __LINE__, 
             "stress-testing replacement operators new and delete");

    rwt_free_store* const pst = rwt_get_free_store (0);

    std::size_t nblocks = pst->blocks_ [0] + pst->blocks_ [1];
    std::size_t nbytes  = pst->bytes_ [0] + pst->bytes_ [1];

    void* ptrs [1000];

    const std::size_t N = sizeof ptrs / sizeof *ptrs;

    for (std::size_t i = 0; i != N; ++i) {
        if (i % 2) {
            ptrs [i] = operator new[](i);
        }
        else {
            ptrs [i] = operator new (i);
        }
    }

    for (std::size_t i = 0; i < N; ++i) {

        const std::size_t j = (i * (i + 17)) % N;

        if (j % 2) {
            operator delete[](ptrs [j]);
        }
        else {
            operator delete (ptrs [j]);
        }

        ptrs [j] = 0;
    }

    for (std::size_t i = 0; i < N; ++i) {
        if (i % 2) {
            operator delete[](ptrs [i]);
        }
        else {
            operator delete (ptrs [i]);
        }
    }

    nblocks = pst->blocks_ [0] + pst->blocks_ [1] - nblocks;
    nbytes  = pst->bytes_ [0] + pst->bytes_ [1] - nbytes;

    rw_assert (0 == nblocks && 0 == nbytes, __FILE__, __LINE__,
               "false leaks detected: %zu bytes in %zu blocks", 
               nbytes, nblocks);
}

/**************************************************************************/

static void
expect_bad_alloc (UserAlloc<int> &alloc, std::size_t count, const char *why)
{
    bool threw = false;
    try {
        int* const ptr = alloc.allocate (count);
        alloc.deallocate (ptr, count);
    }
    catch (const std::bad_alloc&) {
        threw = true;
    }

    rw_assert (threw, __FILE__, __LINE__,
               "allocate (%zu) should throw bad_alloc: %s", count, why);
}

static void
check_pool (int line, const SharedAlloc &pool,
            std::size_t blocks, std::size_t bytes)
{
    rw_assert (pool.n_blocks_ == blocks && pool.n_bytes_ == bytes,
               __FILE__, line, "pool holds %zu blocks and %zu bytes, "
               "expected %zu and %zu", pool.n_blocks_, pool.n_bytes_,
               blocks, bytes);
}

static void
test_shared_alloc ()
{
    SharedAlloc pool (3 * sizeof (int), 2);
    UserAlloc<int> alloc (&pool);

    int* const first = alloc.allocate (2);
    expect_bad_alloc (alloc, 2, "one int worth of bytes remains");
    check_pool (__LINE__, pool, 1, 2 * sizeof (int));

    int* const last = alloc.allocate (1);
    expect_bad_alloc (alloc, 0, "both blocks are in use");
    check_pool (__LINE__, pool, 2, 3 * sizeof (int));
    rw_assert (alloc.max_size () == 3, __FILE__, __LINE__,
               "max_size() should give the capacity of an empty pool");

    alloc.deallocate (first, 2);
    check_pool (__LINE__, pool, 1, sizeof (int));
    int* const empty = alloc.allocate (0);
    check_pool (__LINE__, pool, 2, sizeof (int));
    alloc.deallocate (empty, 0);
    alloc.deallocate (last, 1);
    check_pool (__LINE__, pool, 0, 0);

    UserAlloc<char> chars (alloc);
    char *whole = 0;
    int fail;
    NOTHROW (whole = chars.allocate (pool.max_bytes_));
    if (whole)
        chars.deallocate (whole, pool.max_bytes_);

    rwt_free_store* const pst = rwt_get_free_store (0);
    *pst->throw_at_calls_ [0] = pst->new_calls_ [0] + 1;
    expect_bad_alloc (alloc, 1, "operator new failed");
    *pst->throw_at_calls_ [0] = std::size_t (-1);
    check_pool (__LINE__, pool, 0, 0);

    SharedAlloc no_blocks (sizeof (int), 0);
    rw_assert (no_blocks.max_size (sizeof (int)) == 0, __FILE__, __LINE__,
               "a pool with no blocks should have zero capacity");

    SharedAlloc unlimited;
    UserAlloc<int> large (&unlimited);
    expect_bad_alloc (large, _RWSTD_SIZE_MAX / sizeof (int) + 1,
                      "byte count exceeds SIZE_MAX");
}

static int rw_opt_no_new_delete;      // for --no-new-delete
static int rw_opt_no_bad_alloc;       // for --no-bad_alloc
static int rw_opt_no_leaks;           // for --no-leaks
static int rw_opt_no_stress;          // for --no-stress

int run_test (int, char**)
{

#define TEST(name)                                            \
    if (rw_opt_no_ ## name)                                     \
        rw_note (0, 0, __LINE__, "%s test disabled", #name);    \
    else                                                        \
        test_ ## name ()

    test_shared_alloc ();
    TEST (bad_alloc);
    TEST (leaks);
    TEST (stress);

    return 0;
}

/**************************************************************************/

int main (int argc, char** argv)
{
    return rw_test (argc, argv, __FILE__,
                    0 /* no clause */,
                    0 /* no comment */,
                    run_test,
                    "|-no-new-delete# "
                    "|-no-bad_alloc# "
                    "|-no-leaks# "
                    "|-no-stress-test#",
                    &rw_opt_no_new_delete,
                    &rw_opt_no_bad_alloc,
                    &rw_opt_no_leaks,
                    &rw_opt_no_stress);
}
