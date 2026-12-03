#                                               -*- Autoconf -*-
# Process this file with autoconf to produce a configure script.

AC_PREREQ(2.59)
AC_INIT([naemon-livestatus], m4_esyscmd([./version.sh]), [naemon-dev@monitoring-lists.org])
AM_INIT_AUTOMAKE([-Wall foreign])
AC_CONFIG_SRCDIR([config.h.in])
AC_CONFIG_HEADER([config.h])
AC_CONFIG_MACRO_DIR([m4])

AC_CHECK_PROG(has_cucumber, [cucumber], [yes])
AM_CONDITIONAL([HAVE_CUCUMBER], [test "x$has_cucumber" = "xyes"])
# Checks for programs.
AC_PROG_CXX
AC_LANG_PUSH([C++])
AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[thread_local int value;]], [[return value;]])], [], [
  CXXFLAGS="$CXXFLAGS -std=gnu++11"
  AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[thread_local int value;]], [[return value;]])], [],
                    [AC_MSG_ERROR([a C++ compiler with thread_local support is required])])
])
AC_LANG_POP([C++])
AC_PROG_CC
AM_PROG_CC_C_O
m4_ifdef([AM_PROG_AR], [AM_PROG_AR], [true])
m4_ifdef([AM_SILENT_RULES], [AM_SILENT_RULES([yes])])
AC_PROG_LIBTOOL
AM_CONDITIONAL([HAVE_DIET], [which diet >/dev/null 2>&1])

# Checks for libraries.
AC_CHECK_LIB(socket, socket)
AC_CHECK_LIB(socket, connect)
AC_CHECK_LIB(socket, shutdown)
PKG_PROG_PKG_CONFIG([0.23])
PKG_CHECK_MODULES([CPPUNIT], [cppunit >= 1.12],
                  [has_cppunit=yes], [has_cppunit=no])
AM_CONDITIONAL([HAVE_CPPUNIT], [test "x$has_cppunit" = "xyes"])
CPPUNIT_FLAGS=$CPPUNIT_CFLAGS
AC_SUBST([CPPUNIT_FLAGS])
PKG_CHECK_MODULES(ICU,
                  [icu-uc, icu-i18n],
                  [have_icu=yes],
                  [PKG_CHECK_MODULES(ICU,
                   [icu],
                   [have_icu=yes],
                   [AX_CHECK_ICU([4.2], [have_icu=yes], [have_icu=no])])])
AS_IF([test "x$have_icu" = "xyes"],
      AC_DEFINE([HAVE_ICU], [], [Have International Components for Unicode (ICU)])
      )

PKG_CHECK_MODULES(NAEMON, [naemon >= 0.8],
                  [naemon_cfg=`$PKG_CONFIG --variable=mainconf naemon`])

AC_ARG_WITH(naemon-config-dir, AS_HELP_STRING([--with-naemon-config-dir], [Install livestatus' naemon config into this directory (default is your naemon.cfg directory)]), [naemonconfdir=$withval], [naemonconfdir=`AS_DIRNAME([${naemon_cfg}])`])
AC_SUBST(naemonconfdir)

AC_ARG_WITH(broker-module-options, AS_HELP_STRING([--with-broker-module-options], [Additional broker module options for the default configuration in livestatus.cfg]), [brokeroptions="$withval"], [brokeroptions="/var/cache/naemon/live"])
AC_SUBST(brokeroptions)

# Checks for header files.
AC_HEADER_DIRENT
AC_HEADER_STDC
AC_HEADER_SYS_WAIT
AC_CHECK_HEADERS([arpa/inet.h fcntl.h limits.h netdb.h netinet/in.h stdint.h stdlib.h string.h strings.h sys/socket.h sys/time.h sys/timeb.h syslog.h unistd.h])

# Checks for typedefs, structures, and compiler characteristics.
AC_HEADER_STDBOOL
AC_C_CONST
AC_C_INLINE
AC_TYPE_INT32_T
AC_TYPE_INT64_T
AC_TYPE_SIZE_T
AC_TYPE_SSIZE_T
AC_HEADER_TIME
AC_TYPE_UINT32_T
AC_TYPE_UINT64_T

# Checks for library functions.
AC_FUNC_SELECT_ARGTYPES
AC_TYPE_SIGNAL
AC_FUNC_STAT
AC_CHECK_FUNCS([bzero gettimeofday memmove regcomp select socket strcasecmp strdup strerror strtoul])

AC_CONFIG_FILES([Makefile
                 src/Makefile
				 tests/Makefile])
AC_OUTPUT
