/************************************************************************
 *
 * new.cpp - definitions of replacement operator new and delete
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
 * Copyright 2003-2006 Rogue Wave Software.
 * 
 **************************************************************************/

// keep <rw_new.h> from defining the replacement operators in the
// test driver; a test defines them by including the header
#define RW_NO_REPLACEMENT_NEW

#include <stdlib.h>   // for abort(), getenv()
#include <string.h>   // for memset()

#include <rw_driver.h>
#include <rw_printf.h>
#include <rw_new.h>
#include <rw_exception.h>   // for rw_throw()

/************************************************************************/

#ifndef _RWSTD_BAD_ALLOC
   // _RWSTD_BAD_ALLOC is #defined in <new> but some compilers (e.g.,
   // SunPro) insist on #including their own new no matter what the
   // preprocessor path or what command line options are used
#  if    !defined (_RWSTD_NO_STD_BAD_ALLOC) \
      || !defined (_RWSTD_NO_RUNTIME_IN_STD)
#    define _RWSTD_BAD_ALLOC std::bad_alloc
  #else   // if _RWSTD_NO_STD_BAD_ALLOC && _RWSTD_NO_RUNTIME_IN_STD

#    define _RWSTD_BAD_ALLOC std::bad_alloc
#  endif   // _RWSTD_NO_STD_BAD_ALLOC || !_RWSTD_NO_RUNTIME_IN_STD
#endif   // _RWSTD_BAD_ALLOC

#ifndef _RWSTD_BAD_ALLOC
#  ifndef _RWSTD_NO_RUNTIME_IN_STD
#    define _RWSTD_BAD_ALLOC std::bad_alloc
#  else
#    define _RWSTD_BAD_ALLOC bad_alloc
#  endif   // _RWSTD_NO_RUNTIME_IN_STD
#endif   // _RWSTD_BAD_ALLOC

/************************************************************************/

// keeps track of the number of pending calls to global dtors
static size_t static_dtors;

static size_t throw_at_calls [2] = { _RWSTD_SIZE_MAX, _RWSTD_SIZE_MAX };
static size_t throw_at_blocks [2] = { _RWSTD_SIZE_MAX, _RWSTD_SIZE_MAX };
static size_t throw_at_bytes [2] = { _RWSTD_SIZE_MAX, _RWSTD_SIZE_MAX };
static size_t break_at_seqno = _RWSTD_SIZE_MAX;

// enables tracing to stderr between the two sequence numbers
static size_t trace_sequence [2] = { 0, 0 };

static rwt_free_store store = {
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { throw_at_calls, throw_at_calls + 1 },
    { throw_at_blocks, throw_at_blocks + 1 },
    { throw_at_bytes, throw_at_bytes + 1 },
    &break_at_seqno
};

static rwt_free_store* pst = &store;


// Keep the user storage aligned after the accounting information.
union Header {
    struct {
        size_t size_;
        size_t seq_;
    } block_;
    long double align_;
};

static size_t seq_gen;   // sequence number generator


void*
operator_new (size_t nbytes, bool array)
{
    if (0 == trace_sequence [0] && trace_sequence [0] == trace_sequence [1]) {

        // the first time opetato new is called try to get options
        // from the environment by checking the RWSTD_NEW_FLAGS
        // environment variable in the following format:
        //
        // RWSTD_NEW_FLAGS=[<seqrange>][:<break-seqno>]
        // seqrange ::= <start-seqno>[-<end-seqno>]

        static const char* envvar = getenv ("RWSTD_NEW_FLAGS");

        if (envvar) {
            char *end = const_cast< char* >(envvar);

            if ('-' == *end) {
                // begin tracing with the sequence number 0
                trace_sequence [0] = 0;
            }
            else {
                // begin tracing with the given sequence number
                trace_sequence [0] = strtoul (end, &end, 10);
            }

            if ('-' == *end) {
                // end tracing with the given sequence number
                ++end;
                trace_sequence [1] = strtoul (end, &end, 10);
            }
            else {
                // continue tracing indefinitely
                trace_sequence [1] = _RWSTD_SIZE_MAX;
            }

            if (':' == *end) {
                // break at the given seuqence number
                ++end;
                *pst->break_at_seqno_ = strtoul (end, &end, 10);
            }
        }
    }

    static const char* const name[] = {
        "operator new", "operator new[]"
    };

    // increment the call counter regardless of success
    ++pst->new_calls_ [array];

    // prevent warnings about unused variable and/or unreachable statement
    void *ptr = 0;

    const bool reached_call_limit =
        pst->new_calls_ [array] == *pst->throw_at_calls_ [array];
    const bool reached_block_limit =
        pst->blocks_ [array] >= *pst->throw_at_blocks_ [array];
    const bool reached_size_limit =
        pst->bytes_ [array] + nbytes >= *pst->throw_at_bytes_ [array];

    const bool reached_breakpoint = seq_gen == *pst->break_at_seqno_;

    if (reached_breakpoint) {
        char buffer [128];
        rw_snprintfa (buffer, 128, 
                      "%s (%zu): breakpoint at sequence number %zu",
                      name [array], nbytes, *pst->break_at_seqno_);

        // abort() when a breakpoint has been reached
        __rw::__rw_assert_fail (buffer, __FILE__, __LINE__, 0);

        // should not get here except when the program handles
        // SIGABRT and returns from the handler
    }

    if (   reached_call_limit
        || reached_block_limit
        || reached_size_limit) {

        try {
            const char * threw = "threw bad_alloc:";

            if (reached_call_limit)
                rw_throw (ex_bad_alloc,
                __FILE__, __LINE__, name [array], 
                "(%zu) %s reached call limit of %zu", 
                nbytes, threw, pst->new_calls_ [array]);

            else if (reached_block_limit)
                rw_throw (ex_bad_alloc,
                __FILE__, __LINE__, name [array], 
                "(%zu) %s reached block limit of %zu: %zu",
                nbytes, threw, *pst->throw_at_blocks_ [array], 
                pst->blocks_ [array]);

            else if (reached_size_limit)
                rw_throw (ex_bad_alloc,
                __FILE__, __LINE__, name [array], 
                "(%zu) %s reached size limit of %zu: %zu",
                nbytes, threw, *pst->throw_at_bytes_ [array], 
                pst->bytes_ [array]);
        }
        catch (const std::exception & ex) {
            if (trace_sequence [0] <= seq_gen && seq_gen < trace_sequence [1])
                rw_fprintf (rw_stderr, "%s\n", ex.what ());

            throw;
        }

    }

    const size_t block_size = nbytes + sizeof (Header);

    // prevent arithmetic overflow
    if (nbytes < block_size)
        ptr = malloc (block_size);

    if (!ptr) {

        try {
            rw_throw (ex_bad_alloc,
                __FILE__, __LINE__, name [array], 
                "(%zu): malloc() returned 0", nbytes);
        }
        catch (const std::exception & ex) {
            if (trace_sequence [0] <= seq_gen && seq_gen < trace_sequence [1])
                rw_fprintf (rw_stderr, "%s\n", ex.what ());

            throw;
        }

    }

    // invalidate storage
    memset (ptr, -1, block_size);

    // increment counters
    pst->blocks_ [array] += 1;
    pst->bytes_ [array]  += nbytes;

    // adjust the maximum total number of blocks ever allocated
    if (pst->blocks_ [array] > pst->max_blocks_ [array])
        pst->max_blocks_ [array] = pst->blocks_ [array];

    // adjust the maximum total number of bytes ever allocated
    if (pst->bytes_ [array] > pst->max_bytes_ [array])
        pst->max_bytes_ [array] = pst->bytes_ [array];

    // adjust the size of the single largest block ever allocated
    if (nbytes > pst->max_block_size_ [array])
        pst->max_block_size_ [array] = nbytes;

    Header* const hdr = (Header*)ptr;
    hdr->block_.size_ = nbytes;
    hdr->block_.seq_  = seq_gen;

    if (trace_sequence [0] <= seq_gen && seq_gen < trace_sequence [1])
        rw_note (0, 0, __LINE__,
                 "%s:%d: %3zi. %s (%zu) --> %#p", 
                 __FILE__, __LINE__, seq_gen, 
                 name [array], nbytes, (void*)(hdr + 1));

    ++seq_gen;

    return hdr + 1;
}


void
operator_delete (void *ptr, bool array)
{
    static const char* const name[] = {
        "operator delete", "operator delete[]"
    };

    // increment the call counter regardless of success
    ++pst->delete_calls_ [array];

    if (ptr) {

        Header* const hdr = (Header*)ptr - 1;

        const size_t nbytes = hdr->block_.size_;
        const size_t seq    = hdr->block_.seq_;

        if (trace_sequence [0] <= seq && seq < trace_sequence [1])
            rw_note (0, 0, __LINE__, "%s:%d: %3zi. %s (%#p); size = %zu",
                     __FILE__, __LINE__, seq, name [array], ptr, nbytes);

        pst->blocks_ [array] -= 1;
        pst->bytes_ [array]  -= nbytes;

        free (hdr);
    }
    else {
        ++pst->delete_0_calls_ [array];

        if (trace_sequence [0] <= seq_gen && seq_gen < trace_sequence [1])
            rw_note (0, 0, __LINE__, "%s:%d: %s (0)", 
                     __FILE__, __LINE__, name [array]);
    }
}

rwt_free_store*
rwt_get_free_store (rwt_free_store *st)
{
    rwt_free_store* const ret = pst;

    if (st)
        pst = st;

    return ret;
}

rwt_allocations
rwt_allocated ()
{
    const rwt_allocations counts = {
        pst->blocks_ [0] + pst->blocks_ [1],
        pst->bytes_ [0] + pst->bytes_ [1]
    };
    return counts;
}


MyNewInit::MyNewInit ()
{
    ++static_dtors;
}

MyNewInit::~MyNewInit ()
{
    --static_dtors;
}
