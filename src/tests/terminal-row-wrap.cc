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

/* Tests that inserting and deleting characters keeps a row's wrap flag,
   which Row stores in the last cell, on the last cell. */

#include <cstdio>
#include <cstdlib>

#include "src/terminal/parser.h"
#include "src/terminal/terminal.h"

static const int WIDTH = 8;
static const int HEIGHT = 3;

static void feed( Terminal::Emulator& emu, Parser::UTF8Parser& parser, const char* s )
{
  Parser::Actions actions;
  for ( const char* p = s; *p; p++ ) {
    parser.input( *p, actions );
    for ( Parser::Actions::iterator it = actions.begin(); it != actions.end(); it++ ) {
      ( *it )->act_on_terminal( &emu );
    }
    actions.clear();
  }
}

/* The flag belongs to the row, so only the last cell may carry it. */
static bool check_row( const Terminal::Framebuffer& fb, int row, bool expect_wrap, const char* when )
{
  bool ok = true;

  if ( fb.get_row( row )->get_wrap() != expect_wrap ) {
    fprintf(
      stderr, "%s: row %d wrap is %d, expected %d\n", when, row, fb.get_row( row )->get_wrap(), expect_wrap );
    ok = false;
  }

  for ( int col = 0; col < WIDTH - 1; col++ ) {
    if ( fb.get_cell( row, col )->get_wrap() ) {
      fprintf( stderr, "%s: row %d has the wrap flag on cell %d of %d\n", when, row, col, WIDTH );
      ok = false;
    }
  }

  return ok;
}

/* Fill the first row and wrap onto the second, then run one edit on the
   wrapped row. */
static bool trial( const char* edit, const char* when )
{
  Terminal::Emulator emu( WIDTH, HEIGHT );
  Parser::UTF8Parser parser;

  feed( emu, parser, "abcdefghijkl" );
  if ( !check_row( emu.get_fb(), 0, true, "after wrapping" ) ) {
    return false;
  }

  feed( emu, parser, edit );
  return check_row( emu.get_fb(), 0, true, when );
}

int main( void )
{
  bool ok = true;

  /* move to row 1, column 3 and delete a character there */
  if ( !trial( "\033[1;3H\033[1P", "after DCH" ) ) {
    ok = false;
  }
  /* same, inserting one instead */
  if ( !trial( "\033[1;3H\033[1@", "after ICH" ) ) {
    ok = false;
  }

  return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
