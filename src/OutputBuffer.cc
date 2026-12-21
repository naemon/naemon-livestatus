// Copyright (c) 2025 Naemon team - license: GPL-2.0
// This file is part of the naemon project: https://www.naemon.io
// See LICENSE file in the project root for details.

#include "OutputBuffer.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <errno.h>
#include <poll.h>

#include "logger.h"
#include "Query.h"
#include "InputBuffer.h"

#define WRITE_TIMEOUT_USEC 100000


OutputBuffer::OutputBuffer(int *termination_flag) :
  _termination_flag(termination_flag),
  _max_size(INITIAL_OUTPUT_BUFFER_SIZE)
{
    _buffer = (char *)malloc(_max_size);
    _end = _buffer + _max_size;
    reset();
}

OutputBuffer::~OutputBuffer()
{
    free(_buffer);
}

void OutputBuffer::reset()
{
    _writepos = _buffer;
    _response_header = RESPONSE_HEADER_OFF;
    _response_code = RESPONSE_CODE_OK;
    _do_keepalive = false;
    _error_message = "";
    // for a buffer that grew well beyond the initial size, resize it.
    // keepalive connection will not retain its peak allocation between queries.
    if (_max_size > OUTPUT_BUFFER_SHRINK_SIZE) {
        _max_size = OUTPUT_BUFFER_SHRINK_SIZE;
        _buffer = (char *)realloc(_buffer, _max_size);
        _end = _buffer + _max_size;
        _writepos = _buffer;
    }
}

// addChar(), addString() and addBuffer() are inline in OutputBuffer.h so callers in other translation units can inline them.

void OutputBuffer::needSpace(size_t len)
{
    if (_writepos + len > _end)
    {
        size_t s = size();
        size_t needed = s + len;
        while (_max_size < needed) {
            // increase until enough space
            // double until 500MB
            if(_max_size < 500 * 1024 * 1024) {
                _max_size *= 2;
            } else {
                // increase by 25% afterwards
                _max_size += (_max_size / 4);
            }
        }

        _buffer = (char *)realloc(_buffer, _max_size);
        _writepos = _buffer + s;
        _end = _buffer + _max_size;
    }
}

void OutputBuffer::flush(int fd)
{
    const char *buffer = _buffer;
    size_t s = size();
    // if response code is not OK, output error
    // message instead of data
    if (_response_code != RESPONSE_CODE_OK)
    {
        buffer = _error_message.c_str();
        s = _error_message.size();
    }
    if (_response_header == RESPONSE_HEADER_FIXED16)
    {
        char header[17];
        snprintf(header, sizeof(header), "%03d %11zu\n", _response_code, s);
        writeData(fd, header, 16);
        writeData(fd, buffer, s);
    }
    else
        writeData(fd, buffer, s);
    reset();
}


void OutputBuffer::writeData(int fd, const char *write_from, size_t to_write)
{
    while (!*_termination_flag && to_write > 0)
    {
        /* poll() instead of select(): select()'s fd_set overflows for fd
         * numbers >= FD_SETSIZE and corrupts the stack. POLLOUT|POLLERR|POLLHUP
         * matches select()'s notion of writability, including errors/hangup. */
        struct pollfd pfd;
        pfd.fd = fd;
        pfd.events = POLLOUT;
        pfd.revents = 0;

        int retval = poll(&pfd, 1, WRITE_TIMEOUT_USEC / 1000);
        if (retval > 0 && (pfd.revents & (POLLOUT | POLLERR | POLLHUP))) {
            ssize_t w = write(fd, write_from, to_write);
            if (w < 0) {
                logger(LG_WARN, "Couldn't write %zu bytes to client socket of %s: %s", to_write, current_peer().c_str(), strerror(errno));
                break;
            }
            else if (w == 0)
                logger(LG_INFO, "Strange: wrote 0 bytes in spite of positive poll()");
            else {
                to_write -= w;
            }
        }
    }
}

bool OutputBuffer::isAlive(int fd)
{
    /* poll() instead of select(): select()'s fd_set overflows for fd
     * numbers >= FD_SETSIZE and corrupts the stack. */
    struct pollfd pfd;
    pfd.fd = fd;
    pfd.events = POLLOUT;
    pfd.revents = 0;

    int retval = poll(&pfd, 1, 0);
    if (retval > 0 && (pfd.revents & (POLLOUT | POLLERR | POLLHUP))) {
        ssize_t w = write(fd, "", 0);
        if (w < 0) {
            // poll reported the socket, but write failed -> client is gone
            return false;
        }
        // poll reported the socket and write succeeded -> client is alive
        return true;
    }

    // poll reported nothing -> client is gone
    return false;
}

void OutputBuffer::setError(unsigned code, const char *format, ...)
{
    // only the first error is being returned
    if (_error_message == "")
    {
        char buffer[8192];
        va_list ap;
        va_start(ap, format);
        vsnprintf(buffer, sizeof(buffer) - 1, format, ap);
        logger(LG_INFO, "error: %s", buffer);
        strcat(buffer, "\n");
        va_end(ap);
        _error_message = buffer;
        _response_code = code;
    }
}

bool OutputBuffer::shouldTerminate()
{
    if(*_termination_flag) {
        return true;
    }
    return false;
}
