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

/* Tests that a terminal size supplied by the counterparty cannot leave the
   framebuffer with rows that have no cells */

#include <cstdlib>
#include <string>

#include "src/protobufs/hostinput.pb.h"
#include "src/statesync/completeterminal.h"
#include "src/terminal/terminaldisplay.h"
#include "src/util/fatal_assert.h"

static std::string resize_instruction( int width, int height )
{
  HostBuffers::HostMessage message;
  HostBuffers::Instruction* inst = message.add_instruction();
  inst->MutableExtension( HostBuffers::resize )->set_width( width );
  inst->MutableExtension( HostBuffers::resize )->set_height( height );
  return message.SerializeAsString();
}

static void apply_resize( int width, int height )
{
  const Terminal::Framebuffer last( 80, 24 );
  Terminal::Complete complete( 80, 24 );

  complete.apply_string( resize_instruction( width, height ) );

  const Terminal::Framebuffer& fb = complete.get_fb();
  fatal_assert( fb.ds.get_width() >= 1 );
  fatal_assert( fb.ds.get_height() >= 1 );
  fatal_assert( fb.ds.get_cursor_col() >= 0 );
  fatal_assert( fb.ds.get_cursor_row() >= 0 );
  fatal_assert( static_cast<int>( fb.get_rows().size() ) == fb.ds.get_height() );
  for ( int y = 0; y < fb.ds.get_height(); y++ ) {
    fatal_assert( static_cast<int>( fb.get_rows().at( y )->cells.size() ) == fb.ds.get_width() );
  }

  /* put_row() reads the last cell of every row through Row::get_wrap() */
  const Terminal::Display display( false );
  display.new_frame( true, last, fb );

  /* and the next resize writes to it through Row::set_wrap() */
  complete.apply_string( resize_instruction( 5, 5 ) );
  fatal_assert( complete.get_fb().ds.get_width() == 5 );
  fatal_assert( complete.get_fb().ds.get_height() == 5 );
}

int main( void )
{
  apply_resize( 0, 24 );
  apply_resize( 80, 0 );
  apply_resize( 0, 0 );
  apply_resize( -1, -1 );
  apply_resize( -24, -80 );

  /* a well-formed resize still goes through */
  apply_resize( 132, 50 );

  return EXIT_SUCCESS;
}
