/*
    Mosh: the mobile shell
    Copyright 2012 Keith Winstein

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.

    In addition, as a special exception, the copyright holders give
    permission to link the code of portions of this program with the
    OpenSSL library under certain conditions as described in each
    individual source file, and distribute linked combinations including
    the two.

    You must obey the GNU General Public License in all respects for all
    of the code used other than OpenSSL. If you modify file(s) with this
    exception, you may extend this exception to your version of the
    file(s), but you are not obligated to do so. If you do not wish to do
    so, delete this exception statement from your version. If you delete
    this exception statement from all source files in the program, then
    also delete it here.
*/

#ifndef SWPRINTF_HPP
#define SWPRINTF_HPP

#include <cwchar>

/* Wrapper around swprintf() that always leaves buf NUL-terminated.

   Unlike snprintf(), swprintf() returns a negative value and is not required
   to terminate its buffer when the output does not fit (C11 7.29.2.3; glibc
   before 2.39 leaves it unterminated). Reading such a buffer back as a string
   over-reads it, so terminate it ourselves on failure. */

int swprintf_terminated( wchar_t* buf, size_t len, const wchar_t* fmt, ... );

#endif
