/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, SerenityJediEngine2027 contributors

This file is part of the SerenityJediEngine2027 source code.

SerenityJediEngine2027 is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, see <http://www.gnu.org/licenses/>.
===========================================================================
*/

#ifdef SP_GAME
#include "qcommon/q_shared.h"
#endif
/*

packet header
-------------
4	outgoing sequence.  high bit will be set if this is a fragmented message
[2	qport (only for client to server)]
[2	fragment start byte]
[2	fragment length. if < FRAGMENT_SIZE, this is the last fragment]

if the sequence number is -1, the packet should be handled as an out-of-band
message instead of as part of a netcon.

All fragments will have the same sequence numbers.

The qport field is a workaround for bad address translating routers that
sometimes remap the client's source port on a packet during gameplay.

If the base part of the net address matches and the qport matches, then the
channel matches even if the IP port differs.  The IP port should be updated
to the new value before sending out any replies.

*/

#include "qcommon/qcommon.h"

#ifdef SP_GAME
/*

packet header
-------------
4	outgoing sequence.  high bit will be set if this is a fragmented message
4	acknowledge sequence
[2	qport (only for client to server)]
[2	fragment start byte]
[2	fragment length. if < FRAGMENT_SIZE, this is the last fragment]

if the sequence number is -1, the packet should be handled as an out-of-band
message instead of as part of a netcon.

All fragments will have the same sequence numbers.

The qport field is a workaround for bad address translating routers that
sometimes remap the client's source port on a packet during gameplay.

If the base part of the net address matches and the qport matches, then the
channel matches even if the IP port differs.  The IP port should be updated
to the new value before sending out any replies.

*/

#define	MAX_PACKETLEN			(MAX_MSGLEN)	//(1400)		// max size of a network packet
#define MAX_LOOPDATA            16 * 1024

#if (MAX_PACKETLEN > MAX_MSGLEN)
#error MAX_PACKETLEN must be <= MAX_MSGLEN
#endif
#if (MAX_LOOPDATA > MAX_MSGLEN)
#error MAX_LOOPDATA must be <= MAX_MSGLEN
#endif
#else
#include <memory>
#include <vector>

#define	MAX_PACKETLEN			1400		// max size of a network packet
#endif

#define	FRAGMENT_SIZE			(MAX_PACKETLEN - 100)
#ifdef SP_GAME
constexpr auto PACKET_HEADER = 10; // two ints and a short;

constexpr auto FRAGMENT_BIT = 1 << 31;
#else
#define	PACKET_HEADER			10			// two ints and a short

#define	FRAGMENT_BIT	(1<<31)
#endif

cvar_t* showpackets;
cvar_t* showdrop;
cvar_t* qport;

#ifdef SP_GAME
static const char* netsrcString[2] = {
	"client",
	"server"
};
constexpr auto MAX_LOOPBACK = 16;

using loopmsg_t = struct loopmsg_s
{
	byte data[MAX_PACKETLEN];
	int datalen;
};

using loopback_t = struct loopback_s
{
	char loopData[MAX_LOOPDATA];
	loopmsg_t msgs[MAX_LOOPBACK];
	int get, send;
};

static loopback_t* loopbacks = nullptr;

/*
===============
Netchan_Init

===============
*/
void Netchan_Init(int port)
{
	if (!loopbacks)
	{
		loopbacks = static_cast<loopback_t*>(Z_Malloc(sizeof(loopback_t) * 2, TAG_NEWDEL, qtrue));
	}
#else
static char* netsrcString[2] = {
	"client",
	"server"
};

/*
===============
Netchan_Init

===============
*/
void Netchan_Init(int port)
{
#endif

	port &= 0xffff;
	showpackets = Cvar_Get("showpackets", "0", CVAR_TEMP);
	showdrop = Cvar_Get("showdrop", "0", CVAR_TEMP);
	qport = Cvar_Get("net_qport", va("%i", port), CVAR_INIT);
}

#ifdef SP_GAME
void Netchan_Shutdown()
{
	if (loopbacks)
	{
		Z_Free(loopbacks);
		loopbacks = nullptr;
	}
}
#endif

/*
==============
Netchan_Setup

called to open a channel to a remote system
==============
*/
void Netchan_Setup(const netsrc_t sock, netchan_t* chan, const netadr_t adr, const int qport)
{
#ifdef SP_GAME
	memset(chan, 0, sizeof * chan);
#else
	Com_Memset(chan, 0, sizeof * chan);
#endif

	chan->sock = sock;
	chan->remoteAddress = adr;
	chan->qport = qport;
	chan->incomingSequence = 0;
	chan->outgoingSequence = 1;
}

#ifndef SP_GAME
/*
=================
Netchan_TransmitNextFragment

Send one fragment of the current message
=================
*/
void Netchan_TransmitNextFragment(netchan_t* chan)
{
	msg_t send;
	byte send_buf[MAX_PACKETLEN];

	// write the packet header
	MSG_InitOOB(&send, send_buf, sizeof send_buf); // <-- only do the oob here

	MSG_WriteLong(&send, chan->outgoingSequence | FRAGMENT_BIT);

	// send the qport if we are a client
	if (chan->sock == NS_CLIENT)
	{
		MSG_WriteShort(&send, qport->integer);
	}

	// copy the reliable message to the packet first
	int fragmentLength = FRAGMENT_SIZE;
	if (chan->unsentFragmentStart + fragmentLength > chan->unsentLength)
	{
		fragmentLength = chan->unsentLength - chan->unsentFragmentStart;
	}

	MSG_WriteShort(&send, chan->unsentFragmentStart);
	MSG_WriteShort(&send, fragmentLength);
	MSG_WriteData(&send, chan->unsentBuffer + chan->unsentFragmentStart, fragmentLength);

	// send the datagram
	NET_SendPacket(chan->sock, send.cursize, send.data, chan->remoteAddress);

	if (showpackets->integer)
	{
		Com_Printf("%s send %4i : s=%i fragment=%i,%i\n"
			, netsrcString[chan->sock]
			, send.cursize
			, chan->outgoingSequence - 1
			, chan->unsentFragmentStart, fragmentLength);
	}

	chan->unsentFragmentStart += fragmentLength;

	// this exit condition is a little tricky, because a packet
	// that is exactly the fragment length still needs to send
	// a second packet of zero length so that the other side
	// can tell there aren't more to follow
	if (chan->unsentFragmentStart == chan->unsentLength && fragmentLength != FRAGMENT_SIZE)
	{
		chan->outgoingSequence++;
		chan->unsentFragments = qfalse;
	}
}
#endif

/*
===============
Netchan_Transmit

Sends a message to a connection, fragmenting if necessary
A 0 length will still generate a packet.
================
*/
/*
===========================
Netchan_Transmit
- Sends a packet or packet fragments over the network.
- Fixed MSVC C6262 by moving large send_buf off the stack.
===========================
*/
void Netchan_Transmit(netchan_t* chan, const int length, const byte* data)
{
#ifdef SP_GAME
	/* Large buffer moved off stack to avoid C6262 */
	static byte* send_buf = nullptr;

	if (send_buf == nullptr)
	{
		send_buf = static_cast<byte*>(Z_Malloc(MAX_PACKETLEN, TAG_TEMP_WORKSPACE, qfalse));
		if (!send_buf)
		{
			Com_Printf("^1Netchan_Transmit: Failed to allocate send_buf\n");
			return;
		}
	}

	msg_t send;

	/* Fragment large reliable messages */
	if (length >= FRAGMENT_SIZE)
	{
		int fragmentLength = 0;
		int fragmentStart = 0;

		do
		{
			MSG_Init(&send, send_buf, MAX_PACKETLEN);

			MSG_WriteLong(&send, chan->outgoingSequence | FRAGMENT_BIT);
			MSG_WriteLong(&send, chan->incomingSequence);

			if (chan->sock == NS_CLIENT)
			{
				MSG_WriteShort(&send, qport->integer);
			}

			fragmentLength = FRAGMENT_SIZE;
			if (fragmentStart + fragmentLength > length)
			{
				fragmentLength = length - fragmentStart;
			}

			MSG_WriteShort(&send, fragmentStart);
			MSG_WriteShort(&send, fragmentLength);
			MSG_WriteData(&send, data + fragmentStart, fragmentLength);

			NET_SendPacket(chan->sock, send.cursize, send.data, chan->remoteAddress);

			if (showpackets->integer)
			{
				Com_Printf("%s send %4i : s=%i ack=%i fragment=%i,%i\n",
					netsrcString[chan->sock],
					send.cursize,
					chan->outgoingSequence - 1,
					chan->incomingSequence,
					fragmentStart,
					fragmentLength);
			}

			fragmentStart += fragmentLength;
		} while (fragmentStart != length || fragmentLength == FRAGMENT_SIZE);

		chan->outgoingSequence++;
		return;
	}

	/* Normal packet */
	MSG_Init(&send, send_buf, MAX_PACKETLEN);
#else
	msg_t send;
	byte send_buf[MAX_PACKETLEN];

	if (length > MAX_MSGLEN)
	{
		Com_Error(ERR_DROP, "Netchan_Transmit: length = %i", length);
	}
	chan->unsentFragmentStart = 0;

	if (chan->unsentFragments)
	{
		Com_Printf("[ISM] Stomping Unsent Fragments %s\n", netsrcString[chan->sock]);
	}
	// fragment large reliable messages
	if (length >= FRAGMENT_SIZE)
	{
		chan->unsentFragments = qtrue;
		chan->unsentLength = length;
		Com_Memcpy(chan->unsentBuffer, data, length);

		// only send the first fragment now
		Netchan_TransmitNextFragment(chan);

		return;
	}

	// write the packet header
	MSG_InitOOB(&send, send_buf, sizeof send_buf);
#endif

	MSG_WriteLong(&send, chan->outgoingSequence);
#ifdef SP_GAME
	MSG_WriteLong(&send, chan->incomingSequence);
#endif
	chan->outgoingSequence++;

	// send the qport if we are a client
	if (chan->sock == NS_CLIENT)
	{
		MSG_WriteShort(&send, qport->integer);
	}

	MSG_WriteData(&send, data, length);

	// send the datagram
	NET_SendPacket(chan->sock, send.cursize, send.data, chan->remoteAddress);

	if (showpackets->integer)
	{
		Com_Printf("%s send %4i : s=%i ack=%i\n",
			netsrcString[chan->sock],
			send.cursize,
			chan->outgoingSequence - 1,
			chan->incomingSequence);
	}
}

/*
=================
Netchan_Process

Returns qfalse if the message should not be processed due to being
out of order or a fragment.

Msg must be large enough to hold MAX_MSGLEN, because if this is the
final fragment of a multi-part message, the entire thing will be
copied out.
=================
*/
qboolean Netchan_Process(netchan_t* chan, msg_t* msg)
{
	//int			qport;
	int fragmentStart = 0, fragmentLength = 0;
	qboolean fragmented;

	// get sequence numbers
#ifdef SP_GAME
	MSG_BeginReading(msg);
	int sequence = MSG_ReadLong(msg);
	const int sequence_ack = MSG_ReadLong(msg);
#else
	MSG_BeginReadingOOB(msg);
	int sequence = MSG_ReadLong(msg);
#endif

	// check for fragment information
	if (sequence & FRAGMENT_BIT)
	{
		sequence &= ~FRAGMENT_BIT;
		fragmented = qtrue;
	}
	else
	{
		fragmented = qfalse;
	}

	// read the qport if we are a server
	if (chan->sock == NS_SERVER)
	{
		/*qport = */
		MSG_ReadShort(msg);
	}

	// read the fragment information
	if (fragmented)
	{
#ifdef SP_GAME
		fragmentStart = MSG_ReadShort(msg);
		fragmentLength = MSG_ReadShort(msg);
#else
		fragmentStart = static_cast<unsigned short>(MSG_ReadShort(msg));
		fragmentLength = static_cast<unsigned short>(MSG_ReadShort(msg));
#endif
	}
	else
	{
		fragmentStart = 0; // stop warning message
		fragmentLength = 0;
	}

	if (showpackets->integer)
	{
		if (fragmented)
		{
#ifdef SP_GAME
			Com_Printf("%s recv %4i : s=%i ack=%i fragment=%i,%i\n"
				, netsrcString[chan->sock]
				, msg->cursize
				, sequence
				, sequence_ack
				, fragmentStart, fragmentLength);
		}
		else
		{
			Com_Printf("%s recv %4i : s=%i ack=%i\n"
				, netsrcString[chan->sock]
				, msg->cursize
				, sequence
				, sequence_ack);
#else
			Com_Printf("%s recv %4i : s=%i fragment=%i,%i\n"
				, netsrcString[chan->sock]
				, msg->cursize
				, sequence
				, fragmentStart, fragmentLength);
		}
		else
		{
			Com_Printf("%s recv %4i : s=%i\n"
				, netsrcString[chan->sock]
				, msg->cursize
				, sequence);
#endif
		}
	}

	//
	// discard out of order or duplicated packets
	//
	if (sequence <= chan->incomingSequence)
	{
		if (showdrop->integer || showpackets->integer)
		{
			Com_Printf("%s:Out of order packet %i at %i\n"
				, NET_AdrToString(chan->remoteAddress)
				, sequence
				, chan->incomingSequence);
		}
		return qfalse;
	}

	//
	// dropped packets don't keep the message from being used
	//
	chan->dropped = sequence - (chan->incomingSequence + 1);
	if (chan->dropped > 0)
	{
		if (showdrop->integer || showpackets->integer)
		{
			Com_Printf("%s:Dropped %i packets at %i\n"
				, NET_AdrToString(chan->remoteAddress)
				, chan->dropped
				, sequence);
		}
	}

	//
	// if this is the final framgent of a reliable message,
	// bump incoming_reliable_sequence
	//
	if (fragmented)
	{
		// make sure we
		if (sequence != chan->fragmentSequence)
		{
			chan->fragmentSequence = sequence;
			chan->fragmentLength = 0;
		}

		// if we missed a fragment, dump the message
		if (fragmentStart != chan->fragmentLength)
		{
			if (showdrop->integer || showpackets->integer)
			{
				Com_Printf("%s:Dropped a message fragment\n"
					, NET_AdrToString(chan->remoteAddress)
					, sequence);
			}
			// we can still keep the part that we have so far,
			// so we don't need to clear chan->fragmentLength
			return qfalse;
		}

		// copy the fragment to the fragment buffer
		if (fragmentLength < 0 || msg->readcount + fragmentLength > msg->cursize ||
			chan->fragmentLength + fragmentLength > static_cast<int>(sizeof chan->fragmentBuffer))
		{
			if (showdrop->integer || showpackets->integer)
			{
				Com_Printf("%s:illegal fragment length\n"
					, NET_AdrToString(chan->remoteAddress));
			}
			return qfalse;
		}

#ifdef SP_GAME
		memcpy(chan->fragmentBuffer + chan->fragmentLength,
			msg->data + msg->readcount, fragmentLength);
#else
		Com_Memcpy(chan->fragmentBuffer + chan->fragmentLength,
			msg->data + msg->readcount, fragmentLength);
#endif

		chan->fragmentLength += fragmentLength;

		// if this wasn't the last fragment, don't process anything
		if (fragmentLength == FRAGMENT_SIZE)
		{
			return qfalse;
		}

#ifdef SP_GAME
		if (chan->fragmentLength > msg->maxsize)
		{
			Com_Printf("%s:fragmentLength %i > msg->maxsize\n"
				, NET_AdrToString(chan->remoteAddress),
				chan->fragmentLength);
			return qfalse;
		}

		// copy the full message over the partial fragment

		// make sure the sequence number is still there
		*(int*)msg->data = LittleLong sequence;

		memcpy(msg->data + 4, chan->fragmentBuffer, chan->fragmentLength);
#else
		if (chan->fragmentLength + 4 > msg->maxsize)
		{
			Com_Printf("%s:fragmentLength %i > msg->maxsize\n"
				, NET_AdrToString(chan->remoteAddress),
				chan->fragmentLength + 4);
			return qfalse;
		}

		// copy the full message over the partial fragment

		// make sure the sequence number is still there
		*reinterpret_cast<int*>(msg->data) = LittleLong sequence;

		Com_Memcpy(msg->data + 4, chan->fragmentBuffer, chan->fragmentLength);
#endif
		msg->cursize = chan->fragmentLength + 4;
		chan->fragmentLength = 0;
		msg->readcount = 4; // past the sequence number
#ifndef SP_GAME
		msg->bit = 32; // past the sequence number
#endif

		// but I am a wuss -mw
		// chan->incomingSequence = sequence;   // lets not accept any more with this sequence number -gil
		return qtrue;
	}

	//
	// the message can now be read from the current message pointer
	//
	chan->incomingSequence = sequence;

#ifdef SP_GAME
	chan->incomingAcknowledged = sequence_ack;

	return qtrue;
}
#else
	return qtrue;
}

//==============================================================================

/*
===================
NET_CompareBaseAdrMask

Compare without port, and up to the bit number given in netmask.
===================
*/
qboolean NET_CompareBaseAdrMask(netadr_t a, netadr_t b, int netmask)
{
	byte* addra = nullptr, * addrb = nullptr;

	if (a.type != b.type)
		return qfalse;

	if (a.type == NA_LOOPBACK)
		return qtrue;

	if (a.type == NA_IP)
	{
		addra = reinterpret_cast<byte*>(&a.ip);
		addrb = reinterpret_cast<byte*>(&b.ip);

		if (netmask < 0 || netmask > 32)
			netmask = 32;
	}
	else
	{
		Com_Printf("NET_CompareBaseAdr: bad address type\n");
		return qfalse;
	}

	const int curbyte = netmask >> 3;

	if (curbyte && memcmp(addra, addrb, curbyte) != 0)
		return qfalse;

	netmask &= 0x07;
	if (netmask)
	{
		byte cmpmask = (1 << netmask) - 1;
		cmpmask <<= 8 - netmask;

		if ((addra[curbyte] & cmpmask) == (addrb[curbyte] & cmpmask))
			return qtrue;
	}
	else
		return qtrue;

	return qfalse;
}
#endif

//==============================================================================

/*
===================
NET_CompareBaseAdr

Compares without the port
===================
*/
qboolean NET_CompareBaseAdr(const netadr_t a, const netadr_t b)
{
#ifdef SP_GAME
	if (a.type != b.type)
		return qfalse;

	if (a.type == NA_LOOPBACK)
		return qtrue;

	Com_Printf("NET_CompareBaseAdr: bad address type\n");
	return qfalse;
#else
	return NET_CompareBaseAdrMask(a, b, -1);
#endif
}

const char* NET_AdrToString(const netadr_t a)
{
	static char s[64];

	if (a.type == NA_LOOPBACK)
	{
		Com_sprintf(s, sizeof s, "loopback");
	}
#ifndef SP_GAME
	else if (a.type == NA_BOT)
	{
		Com_sprintf(s, sizeof s, "bot");
	}
	else if (a.type == NA_IP)
	{
		Com_sprintf(s, sizeof s, "%i.%i.%i.%i:%hu",
			a.ip[0], a.ip[1], a.ip[2], a.ip[3], BigShort(a.port));
	}
	else if (a.type == NA_BAD)
	{
		Com_sprintf(s, sizeof s, "BAD");
	}
#endif

	return s;
}

qboolean NET_CompareAdr(const netadr_t a, const netadr_t b)
{
	if (a.type != b.type)
		return qfalse;

	if (a.type == NA_LOOPBACK)
		return qtrue;

#ifndef SP_GAME
	if (a.type == NA_IP)
	{
		if (memcmp(a.ip, b.ip, 4) == 0 && a.port == b.port)
			return qtrue;
		return qfalse;
	}
#endif

	Com_Printf("NET_CompareAdr: bad address type\n");
	return qfalse;
}

qboolean NET_IsLocalAddress(const netadr_t adr)
{
	return static_cast<qboolean>(adr.type == NA_LOOPBACK);
}

#ifdef SP_GAME
/*
=============================================================================

LOOPBACK BUFFERS FOR LOCAL PLAYER

=============================================================================
*/

qboolean NET_GetLoopPacket(const netsrc_t sock, netadr_t* net_from, msg_t* net_message)
{
	// Plain checks instead of a catch-all (item 355; loopbacks is a pointer to two Z_Malloc'd slots, so no ARRAY_LEN): a memcpy past a buffer is not a C++ exception, so the
	// old catch (...) never helped, and it could swallow a Com_Error on its way to Com_Frame.
	if (!loopbacks || (sock != NS_CLIENT && sock != NS_SERVER) || !net_from || !net_message)
	{
		return qfalse;
	}

	loopback_t* loop = &loopbacks[sock];

	if (loop->send - loop->get > MAX_LOOPBACK)
	{
		loop->get = loop->send - MAX_LOOPBACK;
	}

	if (loop->get >= loop->send)
	{
		return qfalse;
	}

	const int i = loop->get & (MAX_LOOPBACK - 1);
	loop->get++;

	const int length = loop->msgs[i].datalen;
	if (length < 0 || length > net_message->maxsize)
	{
		Com_Printf(S_COLOR_YELLOW "NET_GetLoopPacket: dropped a %i byte packet (buffer %i)\n", length, net_message->maxsize);
		return qfalse;
	}

	Com_Memcpy(net_message->data, loop->msgs[i].data, length);
	net_message->cursize = length;
	Com_Memset(net_from, 0, sizeof(*net_from));
	net_from->type = NA_LOOPBACK;
	return qtrue;
}
#else
/*
=============================================================================

LOOPBACK BUFFERS FOR LOCAL PLAYER

=============================================================================
*/

// there needs to be enough loopback messages to hold a complete
// gamestate of maximum size
#define	MAX_LOOPBACK	16

using loopmsg_t = struct loopmsg_s
{
	byte data[MAX_PACKETLEN];
	int datalen;
};

using loopback_t = struct loopback_s
{
	loopmsg_t msgs[MAX_LOOPBACK];
	int get, send;
};

loopback_t loopbacks[2];

qboolean NET_GetLoopPacket(const netsrc_t sock, netadr_t* net_from, msg_t* net_message)
{
	loopback_t* loop = &loopbacks[sock];

	if (loop->send - loop->get > MAX_LOOPBACK)
		loop->get = loop->send - MAX_LOOPBACK;

	if (loop->get >= loop->send)
		return qfalse;

	const int i = loop->get & MAX_LOOPBACK - 1;
	loop->get++;

	Com_Memcpy(net_message->data, loop->msgs[i].data, loop->msgs[i].datalen);
	net_message->cursize = loop->msgs[i].datalen;
	Com_Memset(net_from, 0, sizeof * net_from);
	net_from->type = NA_LOOPBACK;
	return qtrue;
}
#endif

static void NET_SendLoopPacket(const netsrc_t sock, const int length, const void* data, netadr_t to)
{
#ifdef SP_GAME
	if (!loopbacks || (sock != NS_CLIENT && sock != NS_SERVER) || !data)
	{
		return;
	}
	if (length < 0 || length > static_cast<int>(sizeof(loopbacks[0].msgs[0].data)))
	{
		Com_Printf(S_COLOR_YELLOW "NET_SendLoopPacket: dropped a %i byte packet (max %i)\n", length,
			static_cast<int>(sizeof(loopbacks[0].msgs[0].data)));
		return;
	}

	loopback_t* loop = &loopbacks[sock ^ 1];

	const int i = loop->send & (MAX_LOOPBACK - 1);
#else
	loopback_t* loop = &loopbacks[sock ^ 1];

	const int i = loop->send & MAX_LOOPBACK - 1;
#endif
	loop->send++;

	Com_Memcpy(loop->msgs[i].data, data, length);
	loop->msgs[i].datalen = length;
}

//=============================================================================

void NET_SendPacket(const netsrc_t sock, const int length, const void* data, const netadr_t to)
{
	// sequenced packets are shown in netchan, so just show oob
	if (showpackets->integer && *(int*)data == -1)
	{
		Com_Printf("send packet %4i\n", length);
	}

	if (to.type == NA_LOOPBACK)
	{
		NET_SendLoopPacket(sock, length, data, to);
#ifdef SP_GAME
	}
}

/*
===============
NET_OutOfBandPrint

Sends a text message in an out-of-band datagram
================
*/
/*
===========================
NET_OutOfBandPrint
- Sends an out-of-band text message.
- Fixed MSVC C6262 by moving large string buffer off the stack.
===========================
*/
void QDECL NET_OutOfBandPrint(const netsrc_t sock, const netadr_t adr, const char* format, ...)
{
	/* Large buffer moved off stack to avoid C6262 */
	static char* string = nullptr;

	if (string == nullptr)
	{
		string = static_cast<char*>(Z_Malloc(MAX_MSGLEN, TAG_TEMP_WORKSPACE, qfalse));
		if (!string)
		{
			Com_Printf("^1NET_OutOfBandPrint: Failed to allocate string buffer\n");
			return;
		}
	}

	va_list argptr;

	/* Set the header */
	string[0] = static_cast<char>(0xff);
	string[1] = static_cast<char>(0xff);
	string[2] = static_cast<char>(0xff);
	string[3] = static_cast<char>(0xff);
#else
		return;
	}
	if (to.type == NA_BOT)
	{
		return;
	}
	if (to.type == NA_BAD)
	{
		return;
	}

	Sys_SendPacket(length, data, to);
}

/*
===============
NET_OutOfBandPrint

Sends a text message in an out-of-band datagram
================
*/
void QDECL NET_OutOfBandPrint(netsrc_t sock, netadr_t adr, const char* format, ...)
{
	// ----------------------------------------------------------------------
	// Large buffer on the heap (fixes MSVC C6262), one per call: this can be re-entered (Com_Printf output is
	// sent to an rcon client through here while redirected). Not zeroed, as on the stack.
	// ----------------------------------------------------------------------
	const std::unique_ptr<char[]> stringBuf(new char[MAX_MSGLEN]);
	char* string = stringBuf.get();

	// ----------------------------------------------------------------------
	// Set the header
	// ----------------------------------------------------------------------
	string[0] = static_cast<char>(0xFF);
	string[1] = static_cast<char>(0xFF);
	string[2] = static_cast<char>(0xFF);
	string[3] = static_cast<char>(0xFF);

	// ----------------------------------------------------------------------
	// Format message
	// ----------------------------------------------------------------------
	va_list argptr;
#endif

	/* Format the message */
	va_start(argptr, format);
	Q_vsnprintf(string + 4, MAX_MSGLEN - 4, format, argptr);
	va_end(argptr);

	/* Send the datagram */
	NET_SendPacket(sock, strlen(string), string, adr);
}

#ifndef SP_GAME
/*
===============
NET_OutOfBandPrint

Sends a data message in an out-of-band datagram (only used for "connect")
================
*/
void QDECL NET_OutOfBandData(const netsrc_t sock,
	const netadr_t adr,
	byte* format,
	const int len)
{
	// ----------------------------------------------------------------------
	// Large buffer on the heap (fixes MSVC C6262), one per call (not shared between calls)
	// ----------------------------------------------------------------------
	const size_t bufferSize = MAX_MSGLEN * 2;

	std::vector<byte> stringBuf(bufferSize);
	byte* string = stringBuf.data();

	// ----------------------------------------------------------------------
	// Safety: validate input
	// ----------------------------------------------------------------------
	if (format == nullptr)
	{
		Com_Printf("^1NET_OutOfBandData: format == NULL\n");
		return;
	}

	if (len < 0 || static_cast<size_t>(static_cast<size_t>(len) + 4) > bufferSize)
	{
		Com_Printf("^1NET_OutOfBandData: invalid length %d\n", len);
		return;
	}

	// ----------------------------------------------------------------------
	// Set the header
	// ----------------------------------------------------------------------
	string[0] = 0xFF;
	string[1] = 0xFF;
	string[2] = 0xFF;
	string[3] = 0xFF;

	// ----------------------------------------------------------------------
	// Copy payload
	// ----------------------------------------------------------------------
	for (int i = 0; i < len; i++)
	{
		string[i + 4] = format[i];
	}

	// ----------------------------------------------------------------------
	// Prepare message buffer
	// ----------------------------------------------------------------------
	msg_t mbuf{};
	mbuf.data = string;
	mbuf.cursize = len + 4;

	Huff_Compress(&mbuf, 12);

	// ----------------------------------------------------------------------
	// Send datagram
	// ----------------------------------------------------------------------
	NET_SendPacket(sock, mbuf.cursize, mbuf.data, adr);
}
#endif

/*
=============
NET_StringToAdr

Traps "localhost" for loopback, passes everything else to system
=============
*/
qboolean NET_StringToAdr(const char* s, netadr_t* a)
{
#ifdef SP_GAME
	if (strcmp(s, "localhost") == 0)
	{
		memset(a, 0, sizeof * a);
		a->type = NA_LOOPBACK;
		return qtrue;
	}

	a->type = NA_BAD;
	return qfalse;
}
#else
	char base[MAX_STRING_CHARS];

	if (strcmp(s, "localhost") == 0)
	{
		Com_Memset(a, 0, sizeof * a);
		a->type = NA_LOOPBACK;
		return qtrue;
	}

	// look for a port number
	Q_strncpyz(base, s, sizeof base);
	char* port = strchr(base, ':');
	if (port)
	{
		*port = '\0';
		port++;
	}

	if (!Sys_StringToAdr(base, a))
	{
		a->type = NA_BAD;
		return qfalse;
	}

	// inet_addr returns this if out of range
	if (a->ip[0] == 255 && a->ip[1] == 255 && a->ip[2] == 255 && a->ip[3] == 255)
	{
		a->type = NA_BAD;
		return qfalse;
	}

	if (port)
	{
		a->port = BigShort(static_cast<short>(atoi(port)));
	}
	else
	{
		a->port = BigShort(PORT_SERVER);
	}

	return qtrue;
}
#endif
