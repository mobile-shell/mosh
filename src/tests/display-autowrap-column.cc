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

/* Tests that a frame which draws through the end of the bottom row can
   still be applied to our own emulator, which keeps the cursor in the
   last real column rather than in the terminal's autowrap column. */

#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "src/terminal/parser.h"
#include "src/terminal/terminal.h"
#include "src/terminal/terminaldisplay.h"

static const int WIDTH = 20;
static const int HEIGHT = 6;

static void feed( Terminal::Emulator& emulator, Parser::UTF8Parser& parser, const std::string& bytes )
{
  Parser::Actions actions;
  for ( size_t i = 0; i < bytes.size(); i++ ) {
    parser.input( bytes[i], actions );
    for ( Parser::Actions::iterator it = actions.begin(); it != actions.end(); it++ ) {
      ( *it )->act_on_terminal( &emulator );
    }
    actions.clear();
  }
}

int main( void )
{
  setlocale( LC_ALL, "" );

  Terminal::Display display( false );
  Terminal::Emulator host( WIDTH, HEIGHT ); /* what mosh-server shows */
  Terminal::Emulator peer( WIDTH, HEIGHT ); /* what mosh-client rebuilds from the diffs */
  Terminal::Framebuffer assumed( host.get_fb() );
  Parser::UTF8Parser host_parser, peer_parser;

  /* Each string is one frame of host output.  The first fills the last
     column of the bottom row and leaves the cursor there; the second
     writes a few columns to its left, which the display encodes as a
     relative move. */
  static const char* const frames[] = { "\033[6;20Hb", "\033[6;18HX" };

  int ret = EXIT_SUCCESS;

  for ( size_t i = 0; i < sizeof( frames ) / sizeof( *frames ); i++ ) {
    feed( host, host_parser, frames[i] );
    feed( peer, peer_parser, display.new_frame( true, assumed, host.get_fb() ) );
    assumed = host.get_fb();

    if ( host.get_fb().ds.get_cursor_col() != peer.get_fb().ds.get_cursor_col()
         || host.get_fb().ds.get_cursor_row() != peer.get_fb().ds.get_cursor_row() ) {
      fprintf( stderr,
               "frame %d: cursor (%d, %d) vs. (%d, %d)\n",
               (int)i,
               host.get_fb().ds.get_cursor_row(),
               host.get_fb().ds.get_cursor_col(),
               peer.get_fb().ds.get_cursor_row(),
               peer.get_fb().ds.get_cursor_col() );
      ret = EXIT_FAILURE;
    }

    for ( int y = 0; y < HEIGHT; y++ ) {
      for ( int x = 0; x < WIDTH; x++ ) {
        if ( host.get_fb().get_cell( y, x )->compare( *peer.get_fb().get_cell( y, x ) ) ) {
          fprintf( stderr, "frame %d: cell (%d, %d) differs\n", (int)i, y, x );
          ret = EXIT_FAILURE;
        }
      }
    }
  }

  return ret;
}
