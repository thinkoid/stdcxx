#!/bin/sh
#
# $Id$
#
##############################################################################
#
# Licensed to the Apache Software  Foundation (ASF) under one or more
# contributor  license agreements.  See  the NOTICE  file distributed
# with  this  work  for  additional information  regarding  copyright
# ownership.   The ASF  licenses this  file to  you under  the Apache
# License, Version  2.0 (the  "License"); you may  not use  this file
# except in  compliance with the License.   You may obtain  a copy of
# the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the  License is distributed on an  "AS IS" BASIS,
# WITHOUT  WARRANTIES OR CONDITIONS  OF ANY  KIND, either  express or
# implied.   See  the License  for  the  specific language  governing
# permissions and limitations under the License.
#
# Copyright 1999-2008 Rogue Wave Software, Inc.
#
##############################################################################
#
# NAME
#     run_locale_utils.sh
#
# SYNOPSIS
#     run_locale_utils.sh
#
# DESCRIPTION
#     Exercise the locale utilities:
#     1. Locale utilities sanity: location, output, etc;
#     2. Functionality:
#         - (re)generation of databases;
#    
# OPTIONS:
#    - "-d" debug
#    - "-n" no cleanup
#    - "-s" tests location, output
#    - "-b <bindir>" selects the locale utilities (default: current directory)
#    - "-f" tests functionality; is followed by:
#        - "-i <nlsdir>"
#        - "-l <locale name>"
#    
##############################################################################



locale="./locale"
localedef="./localedef"

output ()
{
    if test -z "$outfile"; then
        echo "$*" 2>/dev/null
    else
        echo "$*" >> $outfile
    fi;
}


debug_output ()
{
    if test ! -z "$dbgout"; then
        echo "$*" >> $dbgout 2>/dev/null
    fi;
}

##############################################################################
#	Function definitions - checking sanity
##############################################################################

check_locale_help ()
{
    debug_output "Checking \"locale --help\" output..."

    loc_h_out=$("$locale" --help 2>/dev/null)
    loc_h_xout="NAME SYNOPSIS DESCRIPTION"
    loc_h_regexp="locale - get locale-specific information"
    for it in $loc_h_xout; do
        assertions=`expr $assertions + 1`
        if test -z "`echo $loc_h_out | grep $it`"; then
            debug_output " incorrect."
            debug_output "ERROR: \"locale --help\" gives wrong output ($it)."
            debug_output ""
            failedassertions=`expr $failedassertions + 1`
        fi;
    done

    debug_output "...ok"
}


# Require a whole name in a newline-separated list, counting one assertion.
check_listed_name ()
{
    listed_name=$1
    listed_names=$2
    listing_error=$3

    assertions=$((assertions + 1))
    case "
$listed_names
" in
        *"
$listed_name
"*) ;;
        *) debug_output "ERROR: $listing_error: \"$listed_name\"."
           failedassertions=$((failedassertions + 1));;
    esac
}


# Check both membership and completeness. Only known shared files in
# locale -a are ignored; they are directory entries, not locale names.
check_listing ()
{
    listing_option=$1
    listing_expected=$2
    listing_ignored=$3

    debug_output "Checking \"locale $listing_option\" output..."
    listing_actual=$("$locale" "$listing_option" 2>/dev/null)
    listing_status=$?

    assertions=$((assertions + 1))
    if [ "$listing_status" -ne 0 ]; then
        debug_output "ERROR: locale $listing_option exited $listing_status."
        failedassertions=$((failedassertions + 1))
    fi

    if [ -n "$listing_actual" ]; then
        while IFS= read -r listing_name; do
            if [ -n "$listing_ignored" ]; then
                case "
$listing_ignored
" in
                    *"
$listing_name
"*) continue;;
                esac
            fi
            check_listed_name "$listing_name" "$listing_expected" \
                "locale $listing_option unexpected name"
        done <<EOF
$listing_actual
EOF
    fi

    if [ -n "$listing_expected" ]; then
        while IFS= read -r listing_name; do
            check_listed_name "$listing_name" "$listing_actual" \
                "locale $listing_option missing name"
        done <<EOF
$listing_expected
EOF
    fi
}


# A missing root cannot make an empty listing pass vacuously.
check_listing_directory ()
{
    listing_directory=$1

    assertions=$((assertions + 1))
    if [ ! -d "$listing_directory" ] || [ ! -r "$listing_directory" ] \
       || [ ! -x "$listing_directory" ]; then
        debug_output "ERROR: cannot read listing directory \"$listing_directory\"."
        failedassertions=$((failedassertions + 1))
        return 1
    fi
}


check_locale_all ()
{
    loc_a_ignored=
    if [ "${RWSTD_LOCALE_ROOT+x}" = x ]; then
        loc_a_root=${RWSTD_LOCALE_ROOT:-.}
        check_listing_directory "$loc_a_root" || return
        loc_a_expected=$(
            printf '%s\n' C
            for path in "$loc_a_root"/*; do
                [ -d "$path" ] && printf '%s\n' "${path##*/}"
            done
        )
        loc_a_ignored=$(
            for path in "$loc_a_root"/*; do
                [ -f "$path" ] && printf '%s\n' "${path##*/}"
            done
        )
    else
        loc_a_expected=$(printf '%s\n' C; /usr/bin/locale -a)
    fi

    check_listing -a "$loc_a_expected" "$loc_a_ignored"
}


check_locale_m ()
{
    loc_m_expected=
    if [ "${RWSTD_SRC_ROOT+x}" = x ]; then
        loc_m_root=$RWSTD_SRC_ROOT/charmaps
        check_listing_directory "$loc_m_root" || return
        loc_m_expected=$(
            for path in "$loc_m_root"/*; do
                [ -f "$path" ] && printf '%s\n' "${path##*/}"
            done
        )
    fi

    check_listing -m "$loc_m_expected" ""
}


check_locale_k()
{
    debug_output "Checking \"locale -k LC_ALL\" output..."

    loc_k_out=$("$locale" -k LC_ALL 2>/dev/null)
    loc_k_xout="upper lower space print                                     \
                cntrl alpha digit punct                                     \
                graph xdigit toupper tolower                                \
                abday day abmon  mon                                        \
                am_pm d_t_fmt d_fmt t_fmt t_fmt_ampm                        \
                int_curr_symbol currency_symbol mon_decimal_point           \
                mon_thousands_sep mon_grouping positive_sign negative_sign  \
                int_frac_digits frac_digits p_cs_precedes p_sep_by_space    \
                n_cs_precedes n_sep_by_space p_sign_posn n_sign_posn        \
                decimal_point thousands_sep grouping"

    any_failed=0
    for it in $loc_k_xout; do
        assertions=`expr $assertions + 1`;
        if test -z "`echo $loc_k_out | grep $it`"; then
            # output text only for the first failure
            [ $any_failed -eq 0 ] && debug_output " incorrect."
            debug_output "ERROR: \"locale -k\" gives wrong output ($it)."
            debug_output
            failedassertions=`expr $failedassertions + 1`
            any_failed=1
        fi;
    done

    if [ $any_failed -eq 0 ]; then
        debug_output "...ok"
    fi
}

check_localedef_help()
{
    debug_output "Checking \"localedef --help\" output..."

    locdef_h_out=$("$localedef" --help 2>/dev/null)
    locdef_h_xout="NAME SYNOPSIS DESCRIPTION"
    locdef_h_regexp="localedef - generate a locale environment"
    for it in $locdef_h_xout; do
        assertions=`expr $assertions + 1`;
        if test -z "`echo $locdef_h_out | grep $it`"; then
            debug_output " incorrect."
            debug_output "ERROR: \"localedef --help\" gives wrong output ($it)."
            debug_output
            failedassertions=`expr $failedassertions + 1`
        fi;
    done

    debug_output "...ok"
}

# Remove the private grouping fixtures unless -n requested their retention.
cleanup_grouping ()
{
    if [ -z "$no_clean" ]; then
        rm -rf "$grouping_dir"
    fi
}


# Build one numeric/monetary fixture and check both grouping outputs.
check_grouping_case ()
{
    grouping_name=$1
    grouping_value=$2
    grouping_separator=$3
    grouping_want=$4
    grouping_source=$grouping_dir/$grouping_name.src

    assertions=$((assertions + 1))
    if ! {
        printf 'LC_NUMERIC\ndecimal_point "."\nthousands_sep "%s"\n' \
               "$grouping_separator"
        if [ -n "$grouping_value" ]; then
            printf 'grouping %s\n' "$grouping_value"
        fi
        printf 'END LC_NUMERIC\nLC_MONETARY\nmon_decimal_point "."\n'
        printf 'mon_thousands_sep "%s"\n' "$grouping_separator"
        if [ -n "$grouping_value" ]; then
            printf 'mon_grouping %s\n' "$grouping_value"
        fi
        printf 'END LC_MONETARY\n'
    } > "$grouping_source"; then
        debug_output "ERROR: cannot write grouping fixture $grouping_name."
        failedassertions=$((failedassertions + 1))
        return
    fi

    assertions=$((assertions + 1))
    if ! "$localedef" -w -c -f "$grouping_dir/charmap" \
         -i "$grouping_source" "$grouping_dir/$grouping_name" \
         > "$grouping_dir/$grouping_name.build.log" 2>&1; then
        debug_output "ERROR: cannot build grouping fixture $grouping_name."
        failedassertions=$((failedassertions + 1))
        return
    fi

    grouping_actual=$(RWSTD_LOCALE_ROOT="$grouping_dir" \
                      LC_ALL="$grouping_name" \
                      "$locale" -k grouping mon_grouping \
                      2> "$grouping_dir/$grouping_name.dump.log")
    grouping_status=$?
    grouping_expected=$(printf 'grouping=%s\nmon_grouping=%s' \
                               "$grouping_want" "$grouping_want")

    assertions=$((assertions + 1))
    if [ "$grouping_status" -ne 0 ] \
       || [ "$grouping_actual" != "$grouping_expected" ]; then
        debug_output "ERROR: grouping fixture $grouping_name exited $grouping_status."
        debug_output "Expected: $grouping_expected"
        debug_output "Got: $grouping_actual"
        failedassertions=$((failedassertions + 1))
    fi
}


# Exercise terminators, padding and empty separators without installed locales.
check_grouping ()
{
    debug_output "Checking numeric and monetary grouping output..."

    assertions=$((assertions + 1))
    grouping_dir=$(mktemp -d "$TMPDIR/locale-grouping.XXXXXX")
    if [ $? -ne 0 ]; then
        debug_output "ERROR: cannot create grouping fixture directory."
        failedassertions=$((failedassertions + 1))
        return
    fi

    trap cleanup_grouping EXIT
    trap 'exit 1' HUP INT QUIT TERM
    debug_output "Grouping fixtures: $grouping_dir"

    assertions=$((assertions + 1))
    if cat > "$grouping_dir/charmap" <<'EOF'
<code_set_name> ISO-8859-1
<mb_cur_max> 1
<mb_cur_min> 1
CHARMAP
<U0000>..<U00FF> \x00
END CHARMAP
EOF
    then
        check_grouping_case empty-separator 3 '' -1
        check_grouping_case repeated 3 , 3
        check_grouping_case two-sizes '3;2' , '3;2'
        check_grouping_case stopped '3;2;-1' , '3;2;-1'
        check_grouping_case zero 0 , -1
        check_grouping_case unset '' , -1
    else
        debug_output "ERROR: cannot write grouping charmap."
        failedassertions=$((failedassertions + 1))
    fi

    cleanup_grouping
    trap - HUP INT QUIT TERM EXIT

    if [ -n "$no_clean" ]; then
        output "# Grouping fixtures retained in $grouping_dir"
    fi
}


##############################################################################
#	Function definitions - checking functionality
##############################################################################


#
# Generates one specified locale
#
generate_locale()
{
    err="Cannot generate locale database - "

    # 1 - character map file used in generating the locale database
    # 2 - source/locale definition file
    # 3 - locale database name

    if [ "$1" = "" ]; then
        output "$err character maps file not specified."
        exit 1;
    fi

    if [ "$2" = "" ]; then
        output "$err source input file not specified."
        exit 1;
    fi

    if [ "$3" = "" ]; then
        output "$err output locale name not specified."
        exit 1;
    fi

    assertions=`expr $assertions + 1`

    # Generating the database
    debug_output "${localedef} -w -c -f $1 -i $2 $3 >${dbgout:-/dev/null} 2>&1"
    "$localedef" -w -c -f $1 -i $2 $3 >${dbgout:-/dev/null} 2>&1

    retcode=$?
    if [ $retcode -ne 0 ]; then
        # exit with the same status as the tool
        exit $retcode
    fi
}


#
#
#
dump_charmap()
{
    err="Cannot create characater set description file - "

    # $1: LC_ALL value
    # $2: output file name

    assertions=`expr $assertions + 1`

    # dumping charmap
    output "LC_ALL=$1 ${locale} --charmap -l >$2 2>${dbgout:-/dev/null}"
    LC_ALL=$1 "$locale" --charmap -l > $2 2>${dbgout:-/dev/null}

    retcode=$?
    if [ $retcode -ne 0 ]; then 
        # exit with the same status as the tool
        exit $retcode
    fi
}

#
# Dumps one locale database
#
dump_locale ()
{
    err="Cannot dump locale database - "

    # $1: LC_ALL value
    # $2: current locale dump file

    if [ "$2" = "" ]; then
        output "$err - no output file specified."
        exit 1
    fi

    assertions=`expr $assertions + 1`

    # dumping locale database
    output "LC_ALL=$1 ${locale} -ck -h -l LC_ALL >$2 2>${dbgout:-/dev/null}"
    LC_ALL=$1 "$locale" -ck -h -l LC_ALL > $2 2>${dbgout:-/dev/null}
    
    retcode=$?
    if [ $retcode -ne 0 ]; then 
        # exit with the same status as the tool
        exit $retcode
    fi
}

# Dump a stage's databases to the two source files used by later stages.
# Keep the images until the first rebuild's scalar properties are compared.
dump_stage ()
{
    stage=${1:?dump_stage requires a stage directory}

    dump_charmap "$stage/db/$fname" "$stage/charmaps/$charmap"
    dump_locale "$stage/db/$fname" "$stage/$source.src"
}

# Compare one category's observable values before and after rebuilding.
# Narrow and wide strings are checked separately; comments and offsets
# are excluded by leaving -h off. Remaining arguments select output form.
check_roundtrip_category ()
{
    category=$1
    view=$2
    shift 2

    before=$tmpdir/$category.$view.before
    after=$tmpdir/$category.$view.after
    assertions=$((assertions + 1))

    if ! LC_ALL="$stage_1/db/$fname" "$locale" "$@" "$category" >"$before" \
         || ! LC_ALL="$stage_2/db/$fname" "$locale" "$@" "$category" >"$after" \
         || ! cmp "$before" "$after" >/dev/null; then
        failedassertions=$((failedassertions + 1))
        output "## AssertionFailed: $category $view values changed on rebuild."
    fi
}

#
# Test one locale
#
test_locale()
{
    err="Cannot test locale - "

    # $1 - nls subdirectory of the source directory tree
    # $2 - the test (sandbox) directory
    # $3 - name of the locale database
    
    if [ "$1" = "" ]; then 
        output "$err - nls directory not specified."
        exit 1
    fi

    if [ "$2" = "" ]; then 
        output "$err - temporary directory not specified."
        exit 1
    fi

    if [ "$3" = "" ]; then 
        output "$err - locale database name not specified."
        exit 1
    fi

    nlsdir=$1
    tmpdir=$2
    fname=$3

    # get the name of the locale and the character map
    source=`echo $fname | sed "s:\([^.]*\)\.\([^@]*\)\(.*\):\1\3:;y:@:.:"`;
    charmap=`echo $fname | sed "s:\([^.]*\)\.\([^@]*\)\(.*\):\2:"`;

    src_path=$nlsdir/src/$source
    cm_path=$nlsdir/charmaps/$charmap

    stage_1=$tmpdir/stage.1
    stage_2=$tmpdir/stage.2
    stage_3=$tmpdir/stage.3

    # point locale at the original source directory
    debug_output "RWSTD_SRC_ROOT="$nlsdir
    RWSTD_SRC_ROOT=$nlsdir
    debug_output "export RWSTD_SRC_ROOT"
    export RWSTD_SRC_ROOT

    # create a directory for stage 1 charmap source files
    debug_output "mkdir -p $stage_1/charmaps"
    mkdir -p $stage_1/charmaps

    assertions=`expr $assertions + 1`

    ## generate stage 1 locale database from the orignal sources
    generate_locale $cm_path $src_path "$stage_1/db/$fname"
    if [ $? -ne 0 ]; then
        failedassertions=`expr $failedassertions + 1`
        return;
    fi

    # set necessary environment variables
    # debug_output "LC_ALL=$fname"
    # LC_ALL=$fname
    # debug_output "export LC_ALL"
    # export LC_ALL
    # debug_output "LANG=$fname"
    # LANG=$fname
    # debug_output "export LANG"
    # export LANG

    assertions=`expr $assertions + 1`

    dump_stage "$stage_1"

    # create a directory for stage 2 charmap source files
    debug_output "mkdir -p $stage_2/charmaps"
    mkdir -p $stage_2/charmaps

    assertions=`expr $assertions + 1`

    # generate stage 2 locale database from the charmap and locale
    # source files produced by locale from the stage 1 database
    generate_locale $stage_1/charmaps/$charmap \
                    $stage_1/$source.src \
                    "$stage_2/db/$fname"

    if [ $? -ne 0 ]; then
        failedassertions=`expr $failedassertions + 1`
        return;
    fi

    # point locale at the stage 1 directory
    debug_output "RWSTD_SRC_ROOT=$stage_1"
    RWSTD_SRC_ROOT=$stage_1
    debug_output "export RWSTD_SRC_ROOT"
    export RWSTD_SRC_ROOT

    assertions=`expr $assertions + 1`

    dump_stage "$stage_2"

    assertions=`expr $assertions + 1`

    # create a directory for stage 2 charmap source files
    debug_output "mkdir -p $stage_3/charmaps"
    mkdir -p $stage_3/charmaps

    # generate stage 3 locale database from the charmap and locale
    # source files produced by locale from the stage 2 database
    generate_locale $stage_2/charmaps/$charmap \
                    $stage_2/$source.src \
                    "$stage_3/db/$fname"

    if [ $? -ne 0 ]; then
        failedassertions=`expr $failedassertions + 1`
        return;
    fi

    # point locale at the stage 2 directory
    debug_output "RWSTD_SRC_ROOT=$stage_2"
    RWSTD_SRC_ROOT=$stage_2
    debug_output "export RWSTD_SRC_ROOT"
    export RWSTD_SRC_ROOT

    assertions=`expr $assertions + 1`

    dump_stage "$stage_3"

    assertions=`expr $assertions + 1`

    # Preserve properties across the first rebuild, not just a fixed point
    # between the second and third dumps. The narrow form includes the
    # compiler's transliterations and separator fallbacks.
    for category in LC_MONETARY LC_NUMERIC LC_TIME LC_MESSAGES; do
        check_roundtrip_category "$category" narrow -k
        check_roundtrip_category "$category" wide -k -l
    done
    check_roundtrip_category LC_CTYPE wide -k -l
    check_roundtrip_category LC_COLLATE wide -k -l

    # verify that stage 1 and stage 2 charmaps are the same
    debug_output "diff $stage_1/charmaps/$charmap " \
                      "$stage_2/charmaps/$charmap >/dev/null"
    diff $stage_1/charmaps/$charmap $stage_2/charmaps/$charmap >/dev/null
    if [ $? -ne 0 ]; then
        debug_output "## AssertionFailed: $stage_1/charmaps/$charmap " \
                     "and $stage_2/charmaps/$charmap differ."
        failedassertions=`expr $failedassertions + 1`
    fi

    # verify that stage 2 and stage 3 charmaps are the same
    debug_output "diff $stage_2/charmaps/$charmap " \
                      "$stage_3/charmaps/$charmap >/dev/null"
    diff $stage_2/charmaps/$charmap $stage_3/charmaps/$charmap >/dev/null
    if [ $? -ne 0 ]; then
        debug_output "## AssertionFailed: $stage_2/charmaps/$charmap " \
                     "and $stage_3/charmaps/$charmap differ."
        failedassertions=`expr $failedassertions + 1`
    fi

    # verify that stage 2 and stage 3 locale sources are the same
    debug_output "diff $stage_2/$source.src " \
                      "$stage_3/$source.src >/dev/null"
    diff $stage_2/$source.src $stage_3/$source.src >/dev/null
    if [ $? -ne 0 ]; then
        debug_output "## AssertionFailed: $stage_2/$source.src " \
                     "and $stage_3/$source.src differ."
        failedassertions=`expr $failedassertions + 1`
    fi

    if [ -z "$no_clean" ]; then
        # clean up
        debug_output "rm -rf $stage_1 $stage_2 $stage_3"
        rm -rf $stage_1 $stage_2 $stage_3
    fi
}

#
# cleanup/signal handler
#
cleanup ()
{
    if [ -z "$no_clean" ]; then
        # clean up
        debug_output "rm -rf $tmpdir"
        rm -rf $tmpdir
    fi

    exit
}

##############################################################################
#  Main code
##############################################################################


## assertions
assertions=0
failedassertions=0

## main functions
debug=no
chk_sanity=no
chk_func=no

## directories
bindir=""
nlsdir=""
locdir=""

## Get the options from the command line
while getopts ":nsfdb:i:l:O:L:M:C:D:" opt_name; do
    case $opt_name in 
        d) dbgout="/dev/tty";;
        s) chk_sanity=yes;;
        f) chk_func=yes;;
        b) bindir=$OPTARG;;
        i) nlsdir=$OPTARG;;
        l) locale_db=$OPTARG;;
        n) no_clean=yes;;
        O) outfile=$OPTARG;;
        L);; ## ignored
        M);; ## ignored
        C);; ## ignored
        D);; ## ignored
        *) echo "Unimplemented option : -$opt_name" >&2;
           exit 1;;
     esac;
done

if [ -n "$bindir" ]; then
    locale=$bindir/locale
    localedef=$bindir/localedef
fi

## set temporary (working) directory
if [ -z "$TMPDIR" ]; then
    TMPDIR="/tmp"
    export TMPDIR
fi

tmpdir=$TMPDIR/${locale_db:-unnamed-locale}.$$

## Actual test
if [ "$chk_sanity" = "yes" ]; then

    ## checking locale sanity
    check_locale_help
    check_locale_all
    check_locale_m
    check_locale_k
    check_localedef_help
    check_grouping

elif [ "$chk_func" = "yes" ]; then

    ## create the temp dir
    mkdir $tmpdir
    if [ $? -ne 0 ]; then
        echo "$0: Unable to create $tmpdir, aborting" >&2
        exit 1
    fi

    # clean up temporary files on signal or exit
    trap cleanup HUP INT QUIT TERM EXIT

    # test only one locale
    test_locale $nlsdir $tmpdir $locale_db;
else 
    ## Invocation is wrong
    echo "$0: Usage : " >&2
    echo "script -s -b <bindir> ## checking sanity" >&2
    echo "script -f -i <nlsdir> -l <locale name> ## check functionality" >&2
    exit 2
fi

pcnt=`expr 100 \* \( $assertions - $failedassertions \) / $assertions`
output "# +-----------------------+----------+----------+----------+"
output "# | DIAGNOSTIC            |  ACTIVE  |   TOTAL  | INACTIVE |"
output "# +-----------------------+----------+----------+----------+"

if test -z "$outfile"; then
    printf "# | (S7) ASSERTION        | %8d | %8d | %7d%% |\n" \
            $failedassertions $assertions $pcnt
else
    printf "# | (S7) ASSERTION        | %8d | %8d | %7d%% |\n" \
            $failedassertions $assertions $pcnt >> $outfile
fi

output "# +-----------------------+----------+----------+----------+"
output
output "## Warnings = 0"
output "## Assertions = "$assertions
output "## FailedAssertions = "$failedassertions
output
