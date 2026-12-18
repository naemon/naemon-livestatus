// Copyright (c) 2025 Naemon team - license: GPL-2.0
// This file is part of the naemon project: https://www.naemon.io
// See LICENSE file in the project root for details.

#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <sys/time.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <stdint.h>

#include "InputBuffer.h"
#include "logger.h"

#define READ_TIMEOUT_USEC 200000
extern int g_query_timeout_msec;
extern int g_idle_timeout_msec;

bool timeout_reached(const struct timeval *, int);

std::string peer_description(int fd)
{
    char ip[INET6_ADDRSTRLEN], peer[160];
    struct sockaddr_storage ss;
    socklen_t sl = sizeof(ss);
    struct ucred uc;
    socklen_t ul = sizeof(uc);
    if (getpeername(fd, (struct sockaddr *)&ss, &sl) == 0) {
        if (ss.ss_family == AF_INET) {
            struct sockaddr_in *in = (struct sockaddr_in *)&ss;
            if (inet_ntop(AF_INET, &in->sin_addr, ip, sizeof(ip))) {
                snprintf(peer, sizeof(peer), "%s:%d", ip, ntohs(in->sin_port));
                return peer;
            }
        } else if (ss.ss_family == AF_INET6) {
            struct sockaddr_in6 *in6 = (struct sockaddr_in6 *)&ss;
            if (inet_ntop(AF_INET6, &in6->sin6_addr, ip, sizeof(ip))) {
                snprintf(peer, sizeof(peer), "[%s]:%d", ip, ntohs(in6->sin6_port));
                return peer;
            }
        }
    }
    if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &uc, &ul) == 0) {
        snprintf(peer, sizeof(peer), "unix pid=%d uid=%d", (int)uc.pid, (int)uc.uid);
        return peer;
    }
    return "unknown";
}

static thread_local std::string g_current_peer = "unknown";

const std::string &current_peer() { return g_current_peer; }

InputBuffer::InputBuffer(int *termination_flag)
  : _termination_flag(termination_flag)
{
    _read_pointer = &_readahead_buffer[0];         // points to data not yet processed
    _write_pointer = _read_pointer;                // points to end of data in buffer
    _end_pointer = _read_pointer + IB_BUFFER_SIZE; // points ot end of buffer
}

void InputBuffer::setFd(int fd)
{
    _fd = fd;
    g_current_peer = peer_description(fd);
    _read_pointer = _write_pointer = _readahead_buffer;
    _requestlines.clear();
}

// read in data enough for one complete request
// (and maybe more). If this method returns IB_REQUEST_READ
// then you can subsequently retrieve the lines of the
// request with nextLine().
int InputBuffer::readRequest()
{
    // Remember when we started waiting for a request. This
    // is needed for the idle_timeout. A connection may
    // not be idle longer than that value.
    struct timeval start_of_idle; // Waiting for the first line
    gettimeofday(&start_of_idle, NULL);

    // Remember if we have read some part of the query. During
    // a query the timeout is another (short) than between
    // queries.
    bool query_started = false;

    // _read_pointer points to the place in the buffer, where the
    // next valid data begins. This data ends at _write_pointer.
    // That data might have been read while reading the previous
    // request.

    // r is used to find the end of the line
    char *r = _read_pointer;

    while (true)
    {
        // Try to find end of the current line in buffer
        while (r < _write_pointer && r[0] != '\n')
            r++; // now r is at end of data or at '\n'

        // If we cannot find the end of line in the data
        // already read, then we need to read new data from
        // the client.
        if (r == _write_pointer)
        {
            // Is there still space left in the buffer => read in
            // further data into the buffer.
            if (_write_pointer < _end_pointer)
            {
                int rd = readData(); // tries to read in further data into buffer
                if (rd == IB_TIMEOUT) {
                    if (query_started) {
                        logger(LG_WARN, "Timeout of %d ms exceeded while reading query from %s", g_query_timeout_msec, current_peer().c_str());
                        return IB_TIMEOUT;
                    }
                    // Check if we exceeded the maximum time between two queries
                    else if (timeout_reached(&start_of_idle, g_idle_timeout_msec)) {
                        logger(LG_INFO, "Idle timeout of %d ms exceeded. Going to close connection.", g_idle_timeout_msec);
                        return IB_TIMEOUT;
                    }
                }

                // Are we at end of file? That is only an error, if we've
                // read an incomplete line. If the last thing we read was
                // a linefeed, then we consider the current request to
                // be valid, if it is not empty.
                else if (rd == IB_END_OF_FILE && r == _read_pointer /* currently at beginning of a line */)
                {
                    if (_requestlines.empty()) {
                        return IB_END_OF_FILE; // empty request -> no request
                    }
                    else {
                        // socket has been closed but request is complete
                        return IB_REQUEST_READ;
                        // the current state is now:
                        // _read_pointer == r == _write_pointer => buffer is empty
                        // that way, if the main program tries to read the
                        // next request, it will get an IB_UNEXPECTED_END_OF_FILE
                    }
                }
                // if we are *not* at an end of line while reading
                // a request, we got an invalid request.
                else if (rd == IB_END_OF_FILE)
                    return IB_UNEXPECTED_END_OF_FILE;

                // Other status codes
                else if (rd == IB_SHOULD_TERMINATE)
                    return rd;
            }
            // OK. So no space is left in the buffer. But maybe at the
            // *beginning* of the buffer is space left again. This is
            // very probable if _write_pointer == _end_pointer. Most
            // of the buffer's content is already processed. So we simply
            // shift the yet unprocessed data to the very left of the buffer.
            else if (_read_pointer > _readahead_buffer) {
                int shift_by = _read_pointer - _readahead_buffer; // distance to beginning of buffer
                int size     = _write_pointer - _read_pointer;    // amount of data to shift
                memmove(_readahead_buffer, _read_pointer, size);
                _read_pointer = _readahead_buffer;                // unread data is now at the beginning
                _write_pointer -= shift_by;                       // write pointer shifted to the left
                r -= shift_by;                                    // current scan position also shift left
                // continue -> still no data in buffer, but it will
                // be read, as now is space
            }
            // buffer is full, but still no end of line found => buffer is too small
            else {
                logger(LG_WARN, "Maximum length of request line exceeded, from %s", current_peer().c_str());
                return IB_LINE_TOO_LONG;
            }
        }
        else // end of line found
        {
            if (_read_pointer == r) { // empty line found => end of request
                _read_pointer = r + 1;
                // no valid line read yet
                if (_requestlines.size() == 0) {
                    return IB_EMPTY_REQUEST;
                }
                else
                    return IB_REQUEST_READ;
            }
            else { // non-empty line: belongs to current request
                storeRequestLine(_read_pointer, r - _read_pointer);
                query_started = true;
                _read_pointer = r + 1;
                r = _read_pointer;
            }
        }
    }
}

// read at least *some* data. Return IB_TIMEOUT if that
// lasts more than g_query_timeout_msec msecs.
int InputBuffer::readData()
{
    struct timeval start;
    gettimeofday(&start, NULL);

    while (!*_termination_flag)
    {
        if (timeout_reached(&start, g_query_timeout_msec))
            return IB_TIMEOUT;

        /* poll() instead of select(): select()'s fd_set overflows for fd
         * numbers >= FD_SETSIZE and corrupts the stack. POLLIN|POLLERR|POLLHUP
         * matches select()'s notion of readability, including EOF and errors. */
        struct pollfd pfd;
        pfd.fd = _fd;
        pfd.events = POLLIN;
        pfd.revents = 0;

        int retval = poll(&pfd, 1, READ_TIMEOUT_USEC / 1000);
        if (retval > 0 && (pfd.revents & (POLLIN | POLLERR | POLLHUP))) {
            ssize_t r = read(_fd, _write_pointer, _end_pointer - _write_pointer);
            if (r < 0) {
                return IB_END_OF_FILE;
            }
            else if (r == 0) {
                return IB_END_OF_FILE;
            }
            else {
                _write_pointer += r;
                return IB_DATA_READ;
            }
        }
    }
    return IB_SHOULD_TERMINATE;
}


void InputBuffer::storeRequestLine(char *line, int length)
{
    char *end = line + length;
    while (end > line && isspace(*--end)) length--;
    if (length > 0)
        _requestlines.push_back(string(line, length));
    else
        logger(LG_INFO, "Warning ignoring line containing only whitespace");
}

string InputBuffer::nextLine()
{
    string s = _requestlines.front();
    _requestlines.pop_front();
    return s;
}

bool timeout_reached(const struct timeval *start, int timeout_ms)
{
    if (timeout_ms == 0)
        return false; // timeout disabled

    struct timeval now;
    gettimeofday(&now, NULL);
    int64_t elapsed = (now.tv_sec - start->tv_sec) * 1000000;
    elapsed += now.tv_usec - start->tv_usec;
    return elapsed / 1000 >= timeout_ms;
}
