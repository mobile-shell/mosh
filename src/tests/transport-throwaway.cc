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

/* Tests that a counterparty cannot make Transport::recv() use a received
   state it has just been asked to throw away */

#include <cstdio>
#include <cstdlib>
#include <string>

#include <poll.h>

#include "src/network/compressor.h"
#include "src/network/networktransport-impl.h"
#include "src/network/transportfragment.h"
#include "src/protobufs/hostinput.pb.h"
#include "src/statesync/completeterminal.h"
#include "src/statesync/user.h"

using namespace Network;

typedef Transport<UserStream, Terminal::Complete> victim_type;

/* One host-bytes instruction, fragmented and sent as the counterparty would */
static void send_instruction( Connection& counterparty,
                              uint64_t id,
                              uint64_t old_num,
                              uint64_t new_num,
                              uint64_t throwaway_num,
                              const char* hostbytes )
{
  HostBuffers::HostMessage message;
  message.add_instruction()->MutableExtension( HostBuffers::hostbytes )->set_hoststring( hostbytes );

  TransportBuffers::Instruction inst;
  inst.set_protocol_version( MOSH_PROTOCOL_VERSION );
  inst.set_old_num( old_num );
  inst.set_new_num( new_num );
  inst.set_ack_num( 0 );
  inst.set_throwaway_num( throwaway_num );
  inst.set_diff( message.SerializeAsString() );
  inst.set_chaff( "" );

  Fragment frag( id, 0, true, get_compressor().compress_str( inst.SerializeAsString() ) );
  counterparty.send( frag.tostring() );
}

static bool receive_instruction( victim_type& victim )
{
  struct pollfd pfd;
  pfd.fd = victim.fds().back();
  pfd.events = POLLIN;

  if ( poll( &pfd, 1, 5000 ) <= 0 ) {
    fprintf( stderr, "no datagram arrived\n" );
    return false;
  }

  victim.recv();
  return true;
}

int main()
{
  UserStream me;
  Terminal::Complete remote( 80, 24 );
  victim_type victim( me, remote, NULL, NULL );

  Connection counterparty( victim.get_key().c_str(), "127.0.0.1", victim.port().c_str() );

  /* state 1 puts an 'A' in the top left corner */
  send_instruction( counterparty, 1, 0, 1, 0, "\033[HA" );
  if ( !receive_instruction( victim ) ) {
    return EXIT_FAILURE;
  }

  /* state 2 diffs from state 0 while asking us to throw state 0 away */
  send_instruction( counterparty, 2, 0, 2, 1, "\033[HB" );
  if ( !receive_instruction( victim ) ) {
    return EXIT_FAILURE;
  }

  std::string grapheme;
  victim.get_latest_remote_state().state.get_fb().get_cell( 0, 0 )->print_grapheme( grapheme );

  if ( victim.get_remote_state_num() != 2 || grapheme != "B" ) {
    fprintf( stderr,
             "expected state 2 with 'B' in the top left corner, got state %d with '%s'\n",
             (int)victim.get_remote_state_num(),
             grapheme.c_str() );
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
