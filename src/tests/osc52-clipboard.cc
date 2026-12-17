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

/* Tests that a host cannot use OSC 52 to read the local selection */

#include <cstdio>
#include <string>

#include "src/terminal/parser.h"
#include "src/terminal/terminal.h"

static void feed( Terminal::Emulator& emu, Parser::UTF8Parser& parser, const char* bytes )
{
  Parser::Actions actions;
  for ( const char* p = bytes; *p; p++ ) {
    parser.input( *p, actions );
    for ( Parser::Actions::iterator it = actions.begin(); it != actions.end(); it++ ) {
      ( *it )->act_on_terminal( &emu );
    }
    actions.clear();
  }
}

static std::string clipboard( const Terminal::Emulator& emu )
{
  const Terminal::Framebuffer::title_type& stored = emu.get_fb().get_clipboard();
  std::string ret;
  for ( Terminal::Framebuffer::title_type::const_iterator i = stored.begin(); i != stored.end(); i++ ) {
    ret.push_back( static_cast<char>( *i ) );
  }
  return ret;
}

static int check( Terminal::Emulator& emu,
                  Parser::UTF8Parser& parser,
                  const char* what,
                  const char* bytes,
                  const char* expected )
{
  feed( emu, parser, bytes );
  const std::string got = clipboard( emu );
  if ( got == expected ) {
    return 0;
  }
  fprintf( stderr, "%s: clipboard is \"%s\", expected \"%s\"\n", what, got.c_str(), expected );
  return 1;
}

int main( void )
{
  Terminal::Emulator emu( 80, 24 );
  Parser::UTF8Parser parser;
  int failures = 0;

  /* A base64 write is the only form the host is allowed to set. */
  failures += check( emu, parser, "write", "\033]52;c;aGVsbG8=\007", "aGVsbG8=" );

  /* "?" asks the local terminal to report the selection on its input stream,
     which mosh-client forwards to the host; it must not be relayed. */
  failures += check( emu, parser, "query", "\033]52;c;?\007", "aGVsbG8=" );

  /* Neither must anything else outside the base64 alphabet. */
  failures += check( emu, parser, "junk", "\033]52;c;hello world\007", "aGVsbG8=" );

  /* An empty write still clears the clipboard. */
  failures += check( emu, parser, "clear", "\033]52;c;\007", "" );

  return failures != 0;
}
