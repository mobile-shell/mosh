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

/* Tests that swprintf_terminated() leaves its buffer NUL-terminated even when
   the output does not fit, so that reading it back as a string stays in
   bounds. */

#include <cstdlib>
#include <cwchar>
#include <iostream>
#include <string>

#include "src/util/swprintf.h"

static const size_t BUF_LEN = 128;
static const size_t CANARY_LEN = 16;
static const wchar_t CANARY = L'#';

static bool failed = false;

static void expect( bool predicate, const char* what )
{
  if ( !predicate ) {
    std::cerr << "FAIL: " << what << std::endl;
    failed = true;
  }
}

int main()
{
  /* The buffer is filled with a non-NUL canary so that an unterminated result
     is detectable without reading out of bounds. */
  wchar_t buf[BUF_LEN + CANARY_LEN];

  /* Output that fits is formatted and terminated as usual. */
  wmemset( buf, CANARY, BUF_LEN + CANARY_LEN );
  int ret = swprintf_terminated( buf, BUF_LEN, L"mosh: %s", "hello" );
  expect( ret == 11, "short format returns the number of wide characters written" );
  expect( std::wstring( buf ) == L"mosh: hello", "short format produces the expected string" );

  /* Output that does not fit leaves an empty, terminated buffer rather than an
     unterminated one. This is the dos_detected() message from network.cc, the
     one that actually reaches these call sites. */
  const std::string too_long = "Illegal counterparty input (possible denial of service) in function "
                               "recv_one at src/network/network.cc:480, failed test: "
                               "p.direction == ( server ? TO_SERVER : TO_CLIENT )\n";
  expect( too_long.size() > BUF_LEN, "the test message is longer than the buffer" );

  wmemset( buf, CANARY, BUF_LEN + CANARY_LEN );
  ret = swprintf_terminated( buf, BUF_LEN, L"Crypto exception: %s", too_long.c_str() );
  expect( ret < 0, "truncated format reports failure" );
  expect( buf[0] == L'\0', "truncated format leaves the buffer terminated" );
  expect( wcslen( buf ) < BUF_LEN, "the truncated buffer reads back as a bounded string" );

  for ( size_t i = BUF_LEN; i < BUF_LEN + CANARY_LEN; i++ ) {
    expect( buf[i] == CANARY, "nothing was written past the buffer length" );
  }

  return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
