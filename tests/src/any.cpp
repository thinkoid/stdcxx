/************************************************************************
 *
 * any.cpp - definitions of class any members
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
 * Copyright 1994-2006 Rogue Wave Software.
 * 
 **************************************************************************/

#include <rw_any.h>
#include <rw_printf.h>   // for rw_sprintfa()

#include <stdlib.h>      // for free()


rw_any_t::rw_any_t (bool value)
    : val_ (), str_ (0), tid_ (t_bool)
{
    val_.bool_ = value;
}

rw_any_t::rw_any_t (char value)
    : val_ (), str_ (0), tid_ (t_char)
{
    val_.char_ = value;
}


rw_any_t::rw_any_t (signed char value)
    : val_ (), str_ (0), tid_ (t_schar)
{
    val_.schar_ = value;
}


rw_any_t::rw_any_t (unsigned char value)
    : val_ (), str_ (0), tid_ (t_uchar)
{
    val_.uchar_ = value;
}


rw_any_t::rw_any_t (signed short value)
    : val_ (), str_ (0), tid_ (t_sshrt)
{
    val_.sshrt_ = value;
}


rw_any_t::rw_any_t (unsigned short value)
    : val_ (), str_ (0), tid_ (t_ushrt)
{
    val_.ushrt_ = value;
}


rw_any_t::rw_any_t (signed int value)
    : val_ (), str_ (0), tid_ (t_sint)
{
    val_.sint_ = value;
}


rw_any_t::rw_any_t (unsigned int value)
    : val_ (), str_ (0), tid_ (t_uint)
{
    val_.uint_ = value;
}


rw_any_t::rw_any_t (signed long value)
    : val_ (), str_ (0), tid_ (t_slong)
{
    val_.slong_ = value;
}


rw_any_t::rw_any_t (unsigned long value)
    : val_ (), str_ (0), tid_ (t_ulong)
{
    val_.ulong_ = value;
}


#ifdef _RWSTD_LONG_LONG

rw_any_t::rw_any_t (signed _RWSTD_LONG_LONG value)
    : val_ (), str_ (0), tid_ (t_sllong)
{
    val_.sllong_ = value;
}


rw_any_t::rw_any_t (unsigned _RWSTD_LONG_LONG value)
    : val_ (), str_ (0), tid_ (t_ullong)
{
    val_.ullong_ = value;
}

#endif   // _RWSTD_LONG_LONG


rw_any_t::rw_any_t (float value)
    : val_ (), str_ (0), tid_ (t_flt)
{
    val_.flt_ = value;
}


rw_any_t::rw_any_t (double value)
    : val_ (), str_ (0), tid_ (t_dbl)
{
    val_.dbl_ = value;
}


rw_any_t::rw_any_t (long double value)
    : val_ (), str_ (0), tid_ (t_ldbl)
{
    val_.ldbl_ = value;
}


rw_any_t::rw_any_t (void* value)
    : val_ (), str_ (0), tid_ (t_pvoid)
{
    val_.pvoid_ = value;
}

rw_any_t::rw_any_t (const void* value)
    : val_ (), str_ (0), tid_ (t_c_pvoid)
{
    val_.pvoid_ = value;
}

rw_any_t::rw_any_t (volatile void* value)
    : val_ (), str_ (0), tid_ (t_v_pvoid)
{
    val_.pvoid_ = value;
}

rw_any_t::rw_any_t (const volatile void* value)
    : val_ (), str_ (0), tid_ (t_cv_pvoid)
{
    val_.pvoid_ = value;
}


#define DEFINE_STRING_CTOR(T, id)             \
    rw_any_t::rw_any_t (T* value)             \
        : val_ (), str_ (0), tid_ (id)        \
    {                                         \
        val_.pvoid_ = value;                  \
    }

DEFINE_STRING_CTOR (char,                         t_str)
DEFINE_STRING_CTOR (const char,                   t_c_str)
DEFINE_STRING_CTOR (volatile char,                t_v_str)
DEFINE_STRING_CTOR (const volatile char,          t_cv_str)

DEFINE_STRING_CTOR (signed char,                  t_sstr)
DEFINE_STRING_CTOR (const signed char,            t_c_sstr)
DEFINE_STRING_CTOR (volatile signed char,         t_v_sstr)
DEFINE_STRING_CTOR (const volatile signed char,   t_cv_sstr)

DEFINE_STRING_CTOR (unsigned char,                t_ustr)
DEFINE_STRING_CTOR (const unsigned char,          t_c_ustr)
DEFINE_STRING_CTOR (volatile unsigned char,       t_v_ustr)
DEFINE_STRING_CTOR (const volatile unsigned char, t_cv_ustr)

#undef DEFINE_STRING_CTOR


rw_any_t::rw_any_t (wchar_t value)
    : val_ (), str_ (0), tid_ (t_wchar)
{
    val_.wchar_ = value;
}


rw_any_t::rw_any_t (wchar_t* value)
    : val_ (), str_ (0), tid_ (t_wstr)
{
    val_.pvoid_ = value;
}

rw_any_t::rw_any_t (const wchar_t* value)
    : val_ (), str_ (0), tid_ (t_c_wstr)
{
    val_.pvoid_ = value;
}

rw_any_t::rw_any_t (volatile wchar_t* value)
    : val_ (), str_ (0), tid_ (t_v_wstr)
{
    val_.pvoid_ = value;
}

rw_any_t::rw_any_t (const volatile wchar_t* value)
    : val_ (), str_ (0), tid_ (t_cv_wstr)
{
    val_.pvoid_ = value;
}


rw_any_t::rw_any_t (const rw_any_t &rhs)
    : val_ (rhs.val_), str_ (0), tid_ (rhs.tid_)
{
}


rw_any_t& rw_any_t::operator= (const rw_any_t &rhs)
{
    // free string allocated by tostr() (via a call to sprintfa())
    free (str_);

    val_ = rhs.val_;
    str_ = 0;
    tid_ = rhs.tid_;

    return *this;
}


rw_any_t::~rw_any_t ()
{
    // free string allocated by tostr() (via a call to sprintfa())
    free (str_);

    val_ = uval_t ();
    str_ = 0;
    tid_ = type_id_t ();
}


const char*
rw_any_t::type_name () const
{
    static const char* const names[] = {
        "<no type>",
        "bool", "signed char", "unsigned char", "char",
        "short", "unsigned short", "int", "unsigned int",
        "long", "unsigned long",
        "long long", "unsigned long long",
        "float", "double", "long double",
        "wchar_t",
        "void*", "const void*", "volatile void*", "const volatile void*",
        "char*", "const char*", "volatile char*", "const volatile char*",
        "wchar_t*", "const wchar_t*", "volatile wchar_t*",
        "const volatile wchar_t*",
        "signed char*", "const signed char*", "volatile signed char*",
        "const volatile signed char*",
        "unsigned char*", "const unsigned char*", "volatile unsigned char*",
        "const volatile unsigned char*"
    };

    // the liftime of the returned string must extend
    // to the end of the program
    return names [tid_];
}


const char*
rw_any_t::tostr (const char *fmt /* = 0 */)
{
    // free the previously allocated string
    free (str_);
    str_ = 0;

    switch (tid_) {
    case t_none:
        return 0;

    case t_bool:
        return val_.bool_ ? "true" : "false";

    case t_char:
        if (0 == fmt)
            fmt = "%c";
        str_ = rw_sprintfa (fmt, val_.char_);
        break;

    case t_schar:
        if (0 == fmt)
            fmt = "%hhi";
        str_ = rw_sprintfa (fmt, val_.schar_);
        break;

    case t_uchar:
        if (0 == fmt)
            fmt = "%hhu";
        str_ = rw_sprintfa (fmt, val_.uchar_);
        break;

    case t_sshrt:
        if (0 == fmt)
            fmt = "%hi";
        str_ = rw_sprintfa (fmt, val_.sshrt_);
        break;

    case t_ushrt:
        if (0 == fmt)
            fmt = "%hu";
        str_ = rw_sprintfa (fmt, val_.ushrt_);
        break;

    case t_sint:
        if (0 == fmt)
            fmt = "%i";
        str_ = rw_sprintfa (fmt, val_.sint_);
        break;

    case t_uint:
        if (0 == fmt)
            fmt = "%u";
        str_ = rw_sprintfa (fmt, val_.uint_);
        break;

    case t_slong:
        if (0 == fmt)
            fmt = "%li";
        str_ = rw_sprintfa (fmt, val_.slong_);
        break;

    case t_ulong:
        if (0 == fmt)
            fmt = "%lu";
        str_ = rw_sprintfa (fmt, val_.ulong_);
        break;

#ifdef _RWSTD_LONG_LONG

    case t_sllong:
        if (0 == fmt)
            fmt = "%lli";
        str_ = rw_sprintfa (fmt, val_.sllong_);
        break;

    case t_ullong:
        if (0 == fmt)
            fmt = "%llu";
        str_ = rw_sprintfa (fmt, val_.ullong_);
        break;

#endif   // _RWSTD_LONG_LONG

    case t_flt:
        if (0 == fmt)
            fmt = "%g";
        str_ = rw_sprintfa (fmt, val_.flt_);
        break;

    case t_dbl:
        if (0 == fmt)
            fmt = "%g";
        str_ = rw_sprintfa (fmt, val_.dbl_);
        break;

    case t_ldbl:
        if (0 == fmt)
            fmt = "%Lg";
        str_ = rw_sprintfa (fmt, val_.ldbl_);
        break;

    case t_pvoid:
    case t_c_pvoid:
    case t_v_pvoid:
    case t_cv_pvoid:
        if (0 == fmt)
            fmt = "%p";
        str_ = rw_sprintfa (fmt, val_.pvoid_);
        break;

    case t_wchar:
        if (0 == fmt)
            fmt = "%lc";
        str_ = rw_sprintfa (fmt, val_.wchar_);
        break;

    case t_str:
    case t_c_str:
    case t_v_str:
    case t_cv_str:
    case t_sstr:
    case t_c_sstr:
    case t_v_sstr:
    case t_cv_sstr:
    case t_ustr:
    case t_c_ustr:
    case t_v_ustr:
    case t_cv_ustr:
        if (0 == fmt)
            fmt = "%s";
        str_ = rw_sprintfa (fmt, val_.pvoid_);
        break;

    case t_wstr:
    case t_c_wstr:
    case t_v_wstr:
    case t_cv_wstr:
        if (0 == fmt)
            fmt = "%ls";
        str_ = rw_sprintfa (fmt, val_.pvoid_);
        break;

    }

    return str_;
}
